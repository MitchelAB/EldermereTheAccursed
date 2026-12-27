#if WITH_DEV_AUTOMATION_TESTS
#include "TarnCasting.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStoryTargetDummy.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTarnAreaCastingTest,"WarlockStory.Terrain.TarnAreaCasting",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTarnAreaCastingTest::RunTest(const FString&)
{
    for (const auto& Context:GEngine->GetWorldContexts())
    {
        UWorld* World=Context.World();
        if (Context.WorldType!=EWorldType::Game || !World || World->GetMapName()!=TEXT("L_TarnTrail_WP")) continue;
        auto* PC=World->GetFirstPlayerController();
        APawn* Pawn=PC ? PC->GetPawn() : nullptr;
        auto* Pool=Pawn ? Pawn->FindComponentByClass<UWarlockStoryResourcesComponent>() : nullptr;
        if (!TestNotNull(TEXT("Adventure resources"),Pool)) return false;
        const FVector Origin=Pawn->GetActorLocation();
        const FVector Forward=FRotator(0.,PC->GetControlRotation().Yaw,0.).Vector();
        const FVector Side=FVector::CrossProduct(FVector::UpVector,Forward);
        const FVector Front=Origin+Forward*260.+FVector(0,0,65);
        const FVector Rear=Origin-Forward*260.+FVector(0,0,65);
        auto* Near=World->SpawnActor<AWarlockStoryTargetDummy>(Origin+Side*215.,FRotator::ZeroRotator);
        auto* Hidden=World->SpawnActor<AWarlockStoryTargetDummy>(Origin+Side*395.,FRotator::ZeroRotator);
        auto* Friendly=World->SpawnActor<AWarlockStoryTargetDummy>(Origin-Side*215.,FRotator::ZeroRotator);
        auto* Far=World->SpawnActor<AWarlockStoryTargetDummy>(Origin-Side*550.+Forward*235.,FRotator::ZeroRotator);
        auto* Pushed=World->SpawnActor<ACharacter>(Front,FRotator::ZeroRotator);
        auto* Behind=World->SpawnActor<ACharacter>(Rear,FRotator::ZeroRotator);
        const TArray<AActor*> Fixtures={Near,Hidden,Friendly,Far,Pushed,Behind};
        const auto Cleanup=[Fixtures]()
        {
            for (auto* Actor:Fixtures) if (IsValid(Actor)) Actor->Destroy();
        };
        for (auto* Actor:Fixtures)
        {
            if (!TestNotNull(TEXT("Outdoor area test actor"),Actor)) { Cleanup(); return false; }
            if (Actor!=Friendly) Actor->Tags.Add(TEXT("TarnHostile"));
        }
        for (auto* Character:{Pushed,Behind})
        {
            Character->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Character->GetCharacterMovement()->bRunPhysicsWithNoController=true;
            Character->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
        }
        const float StartingMana=Pool->GetMana();
        Pool->TrySpendMana(StartingMana);
        TestFalse(TEXT("Empty mana prevents pulse"),TarnCasting::CastVoidPulse(*Pawn));
        TestFalse(TEXT("Empty mana prevents repulsion"),TarnCasting::CastForceRepulsion(*Pawn));
        Pool->RestoreMana(Pool->GetMaxMana());
        TestTrue(TEXT("Void Pulse accepted"),TarnCasting::CastVoidPulse(*Pawn));
        const float AfterPulse=Pool->GetMana();
        TestTrue(TEXT("Pulse spent mana"),AfterPulse<Pool->GetMaxMana());
        TestFalse(TEXT("Pulse cooldown"),TarnCasting::CastVoidPulse(*Pawn));
        TestEqual(TEXT("Rejected pulse free"),Pool->GetMana(),AfterPulse);
        TestEqual(TEXT("Wave travels before damage"),Near->GetHealth(),Near->GetMaxHealth());
        TestTrue(TEXT("Independent repulsion cast"),TarnCasting::CastForceRepulsion(*Pawn));
        const float AfterPush=Pool->GetMana();
        TestTrue(TEXT("Repulsion includes affected mass"),AfterPulse-AfterPush>10.f);
        TestFalse(TEXT("Repulsion cooldown"),TarnCasting::CastForceRepulsion(*Pawn));
        TestEqual(TEXT("Rejected push free"),Pool->GetMana(),AfterPush);
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=,this,End=World->GetTimeSeconds()+.65]()
        {
            if (World->GetTimeSeconds()<End) return false;
            if (IsValid(Pool))
            {
                Pool->TrySpendMana(Pool->GetMana());
                Pool->RestoreMana(StartingMana);
            }
            for (auto* Actor:Fixtures)
                if (!IsValid(Actor)) { AddError(TEXT("Lost area fixture")); Cleanup(); return true; }
            TestEqual(TEXT("One provisional damage application"),Near->GetMaxHealth()-Near->GetHealth(),32.f);
            TestEqual(TEXT("Occluding body blocks pulse"),Hidden->GetHealth(),Hidden->GetMaxHealth());
            TestEqual(TEXT("Untagged actor unharmed"),Friendly->GetHealth(),Friendly->GetMaxHealth());
            TestEqual(TEXT("Outside radius unharmed"),Far->GetHealth(),Far->GetMaxHealth());
            TestTrue(TEXT("Forward enemy launched"),FVector::DotProduct(Pushed->GetActorLocation()-Front,Forward)>15.);
            TestTrue(TEXT("Behind caster excluded"),FVector::Dist2D(Behind->GetActorLocation(),Rear)<15.);
            Cleanup();
            return true;
        }));
        return true;
    }
    AddError(TEXT("Run L_TarnTrail_WP -game -HighlandMagic -TarnAdventure"));
    return false;
}
#endif
