#if WITH_DEV_AUTOMATION_TESTS
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HighlandMagicComponent.h"
#include "HighlandSpellStudies.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "WarlockStoryTargetDummy.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHighlandSpellStudiesTest,"WarlockStory.Terrain.SpellStudies",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FHighlandSpellStudiesTest::RunTest(const FString&)
{
    for (const auto& Context:GEngine->GetWorldContexts())
    {
        UWorld* World=Context.World();
        if (Context.WorldType!=EWorldType::Game || !UHighlandMagicComponent::Enabled(World)) continue;
        auto* PC=World->GetFirstPlayerController();
        APawn* Pawn=PC ? PC->GetPawn() : nullptr;
        if (!TestNotNull(TEXT("Outdoor player"),Pawn)) return false;
        const auto Original=PC->GetControlRotation();
        const FRotator Aim(0.,Original.Yaw,0.);
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=,this,Stage=0,Next=World->GetTimeSeconds()+1.,
            Dummy=TWeakObjectPtr<AWarlockStoryTargetDummy>(),Stones=TArray<TWeakObjectPtr<AStaticMeshActor>>(),
            Before=TArray<FVector>()]() mutable
        {
            if (!IsValid(PC) || !IsValid(Pawn)) { AddError(TEXT("Lost player")); return true; }
            const double Now=World->GetTimeSeconds();
            if (Now<Next) return false;
            if (Stage==0)
            {
                PC->SetControlRotation(Aim);
                HighlandSpellStudies::SpawnTargets(*Pawn);
                HighlandSpellStudies::SpawnTargets(*Pawn);
                TArray<AActor*> Targets;
                UGameplayStatics::GetAllActorsWithTag(World,TEXT("HighlandSpellTarget"),Targets);
                TestEqual(TEXT("Reset replaces only current fixtures"),Targets.Num(),3);
                for (auto* Target:Targets)
                {
                    if (auto* Prop=Cast<AStaticMeshActor>(Target)) Stones.Add(Prop);
                    if (auto* Straw=Cast<AWarlockStoryTargetDummy>(Target)) Dummy=Straw;
                }
                if (!TestTrue(TEXT("One dummy and two stones"),Dummy.IsValid() && Stones.Num()==2)) return true;
                HighlandSpellStudies::CastPulse(*Pawn);
                TestEqual(TEXT("Wave has not reached the target yet"),Dummy->GetHealth(),Dummy->GetMaxHealth());
                Next=Now+.85;
                ++Stage;
                return false;
            }
            if (!Dummy.IsValid() || !Stones[0].IsValid() || !Stones[1].IsValid())
            {
                AddError(TEXT("Lost study targets"));
                return true;
            }
            if (Stage==1)
            {
                TestTrue(TEXT("Pulse damaged the dummy"),Dummy->GetHealth()<Dummy->GetMaxHealth());
                PC->SetControlRotation(FRotator(0.,Aim.Yaw+180.,0.));
                for (auto Stone:Stones) Before.Add(Stone->GetActorLocation());
                HighlandSpellStudies::CastRepulsion(*Pawn);
                Next=Now+.23;
                ++Stage;
                return false;
            }
            const bool Pushing=Stage==3;
            for (int32 I=0;I<Stones.Num();++I)
            {
                const FVector Here=Stones[I]->GetActorLocation();
                const double Along=FVector::DotProduct(Here-Before[I],Aim.Vector());
                AddInfo(FString::Printf(TEXT("Stage %d stone %d forward displacement %.2f cm"),Stage,I,Along));
                TestTrue(Pushing ? TEXT("Repelled stone moves forward") : TEXT("Rear stone receives no impulse"),
                    Pushing ? Along>25. : Along<18.);
                Before[I]=Here;
            }
            PC->SetControlRotation(Pushing ? Original : Aim);
            if (Pushing)
            {
                Dummy->Destroy();
                for (auto Stone:Stones) Stone->Destroy();
                return true;
            }
            HighlandSpellStudies::CastRepulsion(*Pawn);
            Next=Now+.32;
            ++Stage;
            return false;
        }));
        return true;
    }
    AddError(TEXT("Run on an outdoor viewer map with -HighlandMagic in standalone."));
    return false;
}
#endif
