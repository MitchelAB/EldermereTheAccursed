#if WITH_DEV_AUTOMATION_TESTS
#include "TarnCasting.h"
#include "HighlandMagicComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStoryTargetDummy.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTarnCastingTest,"WarlockStory.Terrain.TarnCasting",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTarnCastingTest::RunTest(const FString&)
{
    using EMagic=EWarlockStoryMagicSchool;
    for (const auto& Context:GEngine->GetWorldContexts())
    {
        UWorld* World=Context.World();
        if (Context.WorldType!=EWorldType::Game || !World || World->GetMapName()!=TEXT("L_TarnTrail_WP")) continue;
        auto* PC=World->GetFirstPlayerController();
        APawn* Pawn=PC ? PC->GetPawn() : nullptr;
        auto* Pool=Pawn ? Pawn->FindComponentByClass<UWarlockStoryResourcesComponent>() : nullptr;
        if (!TestNotNull(TEXT("Outdoor player resources"),Pool)) return false;
        FVector Eye;
        FRotator Aim;
        PC->GetPlayerViewPoint(Eye,Aim);
        const FVector Point=Eye+Aim.Vector()*340.;
        auto* Target=World->SpawnActor<AWarlockStoryTargetDummy>(Point,FRotator::ZeroRotator);
        if (!TestNotNull(TEXT("Private spell target"),Target)) return false;
        const auto Fire=[=](EMagic School){ return TarnCasting::Cast(*Pawn,School,Eye,Point,Target,false); };
        Pool->RestoreMana(Pool->GetMaxMana());
        auto* View=Pawn->FindComponentByClass<UHighlandMagicComponent>();
        if (!TestNotNull(TEXT("Player feedback"),View)) return false;
        const float Mana=Pool->GetMana();
        TestFalse(TEXT("Unlearned Bone Spear rejected"),TarnCasting::CastBoneSpear(*Pawn,false));
        TestFalse(TEXT("NPC school rejected"),Fire(EMagic::Infernal));
        TestEqual(TEXT("Rejected casts spend nothing"),Pool->GetMana(),Mana);
        TestTrue(TEXT("Soul Strike accepted"),Fire(EMagic::Soul));
        TestEqual(TEXT("Untagged target unharmed"),Target->GetHealth(),Target->GetMaxHealth());
        const float AfterMana=Pool->GetMana();
        TestTrue(TEXT("Cast spent mana"),AfterMana<Mana);
        TestFalse(TEXT("Cooldown prevents immediate repeat"),Fire(EMagic::Soul));
        TestTrue(TEXT("Cooldown hint"),View->Notice().Contains(TEXT("cooling")));
        TestEqual(TEXT("Cooldown rejection spends nothing"),Pool->GetMana(),AfterMana);
        Target->Tags.Add(TEXT("TarnHostile"));
        TestTrue(TEXT("Shadow Lash accepted"),Fire(EMagic::Shadow));
        const float AfterLash=Target->GetHealth();
        TestTrue(TEXT("Shadow Lash damage"),AfterLash<Target->GetMaxHealth());
        TestTrue(TEXT("Void Bolt accepted"),Fire(EMagic::Void));
        TestTrue(TEXT("Blood Lance accepted"),Fire(EMagic::Blood));
        TestTrue(TEXT("Learned Bone Spear accepted"),TarnCasting::CastBoneSpear(*Pawn,true));
        TestFalse(TEXT("Bone Spear cooldown"),TarnCasting::CastBoneSpear(*Pawn,true));
        TestEqual(TEXT("Projectiles are not instant hits"),Target->GetHealth(),AfterLash);
        const FVector Side=FRotationMatrix(Aim).GetUnitAxis(EAxis::Y);
        const FVector Position=Pawn->GetActorLocation()+Side*245.+FVector(0,0,45);
        auto* Pull=World->SpawnActor<ACharacter>(Position,FRotator::ZeroRotator);
        if (!TestNotNull(TEXT("Pull test character"),Pull)) return false;
        Pull->Tags.Add(TEXT("TarnHostile"));
        Pull->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Pull->GetCharacterMovement()->bRunPhysicsWithNoController=true;
        Pull->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
        TestTrue(TEXT("Gravity accepted"),TarnCasting::Cast(*Pawn,EMagic::Gravity,Eye,Position,Pull,false));
        Pool->TrySpendMana(Pool->GetMana());
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=,this,End=World->GetTimeSeconds()+1.15]() mutable
        {
            if (World->GetTimeSeconds()<End) return false;
            if (!IsValid(Pawn) || !IsValid(Target) || !IsValid(Pull)) { AddError(TEXT("Lost test actors")); return true; }
            TestTrue(TEXT("All three travelling spells connected"),AfterLash-Target->GetHealth()>70.f);
            TestTrue(TEXT("Gravity moved the character towards the player"),
                FVector::DotProduct(Position-Pull->GetActorLocation(),Side)>15.);
            TestFalse(TEXT("Empty mana rejects a cast even after cooldown"),Fire(EMagic::Soul));
            TestTrue(TEXT("Mana hint"),View->Notice().Contains(TEXT("mana")));
            Pool->RestoreMana(Mana);
            const float BeforeSoul=Target->GetHealth();
            TestTrue(TEXT("Recovered Soul Strike"),Fire(EMagic::Soul));
            TestTrue(TEXT("Success clears hint"),View->Notice().IsEmpty());
            TestTrue(TEXT("Soul Strike damages a valid hostile"),Target->GetHealth()<BeforeSoul);
            Pool->RestoreMana(Mana);
            Target->Destroy();
            Pull->Destroy();
            return true;
        }));
        return true;
    }
    AddError(TEXT("Run L_TarnTrail_WP -game -HighlandMagic -TarnAdventure"));
    return false;
}
#endif
