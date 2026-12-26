#if WITH_DEV_AUTOMATION_TESTS

#include "Components/WorldPartitionStreamingSourceComponent.h"
#include "Engine/Engine.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMemory.h"
#include "Misc/AutomationTest.h"

namespace
{
    // Test the middle of a paving stone. The modular floor has seams at its origin.
    const FVector ProbeDestination(250025, 25, 120);

    class FRegionStreamingProbe final : public IAutomationLatentCommand
    {
    public:
        FRegionStreamingProbe(FAutomationTestBase& InTest, UWorld& InWorld, APawn& InPawn)
            : Test(InTest), World(&InWorld), Pawn(&InPawn), Deadline(FPlatformTime::Seconds() + 30.0)
        {
        }

        bool Update() override
        {
            const double Now = FPlatformTime::Seconds();
            if (!World.IsValid() || !Pawn.IsValid() || Now >= Deadline)
            {
                Test.AddError(FString::Printf(TEXT("Streaming probe timed out in step %d."), Step));
                return true;
            }

            switch (Step)
            {
            case 0:
                if (HasMarker(TEXT("RegionProbe0")))
                {
                    Test.TestFalse(TEXT("The remote cells start unloaded"), HasMarker(TEXT("RegionProbe1")));
                    StageAt = Now;
                    LastSampleAt = Now;
                    ++Step;
                }
                break;
            case 1:
                FramesMs.Add((Now - LastSampleAt) * 1000.0);
                LastSampleAt = Now;
                if (Now >= StageAt + 3.0)
                {
                    StreamActor = World->SpawnActor<AActor>(ProbeDestination, FRotator::ZeroRotator);
                    if (!Test.TestTrue(TEXT("The test's temporary source actor exists"), StreamActor.IsValid()))
                    {
                        return true;
                    }
                    auto* Anchor = NewObject<USceneComponent>(StreamActor.Get());
                    StreamActor->SetRootComponent(Anchor);
                    Anchor->RegisterComponent();
                    Anchor->SetWorldLocation(ProbeDestination);
                    auto* Component = NewObject<UWorldPartitionStreamingSourceComponent>(StreamActor.Get());
                    StreamActor->AddInstanceComponent(Component);
                    Component->TargetState = EStreamingSourceTargetState::Activated;
                    Component->RegisterComponent();
                    Component->EnableStreamingSource();
                    Source = Component;
                    StageAt = Now;
                    ++Step;
                }
                break;
            case 2:
                if (Source.IsValid() && Source->IsStreamingCompleted() && HasMarker(TEXT("RegionProbe1")))
                {
                    Test.TestTrue(TEXT("Source region remains active during preload"), HasMarker(TEXT("RegionProbe0")));
                    Test.AddInfo(FString::Printf(TEXT("Destination preload: %.1f ms."), 1000.0 * (Now - StageAt)));
                    FHitResult Ground;
                    const bool bHasGround = World->LineTraceSingleByChannel(Ground, ProbeDestination,
                        ProbeDestination - FVector(0, 0, 400), ECC_Visibility);
                    if (!Test.TestTrue(TEXT("Destination collision is ready before teleport"), bHasGround))
                    {
                        StreamActor->Destroy();
                        return true;
                    }
                    Pawn->SetActorLocation(ProbeDestination, false, nullptr, ETeleportType::TeleportPhysics);
                    StageAt = Now;
                    ++Step;
                }
                break;
            case 3:
                if (OldCellsReleasedAt == 0.0 && !HasMarker(TEXT("RegionProbe0")))
                {
                    OldCellsReleasedAt = Now;
                }
                if (Now >= StageAt + 0.5)
                {
                    StreamActor->Destroy();
                    ++Step;
                }
                break;
            default:
                if (!HasMarker(TEXT("RegionProbe0")) && HasMarker(TEXT("RegionProbe1")))
                {
                    Test.TestTrue(TEXT("The player source keeps the arrived cells active"),
                        FVector::DistSquared2D(Pawn->GetActorLocation(), ProbeDestination) < FMath::Square(100.0));
                    FramesMs.Sort();
                    double Sum = 0.0;
                    for (const double Value : FramesMs)
                    {
                        Sum += Value;
                    }
                    const auto P95 = FramesMs[FMath::CeilToInt(FramesMs.Num() * 0.95) - 1];
                    const double WorkingSetMiB = FPlatformMemory::GetStats().UsedPhysical / (1024.0 * 1024.0);
                    const double UnloadedAt = OldCellsReleasedAt == 0.0 ? Now : OldCellsReleasedAt;
                    Test.AddInfo(FString::Printf(TEXT("Old cells released: %.1f ms after relocating the player."),
                        1000.0 * (UnloadedAt - StageAt)));
                    Test.AddInfo(FString::Printf(TEXT("Startup location: %d frames, mean %.2f ms, p95 %.2f ms, process working set %.1f MiB at completion."),
                        FramesMs.Num(), Sum / FramesMs.Num(), P95, WorkingSetMiB));
                    return true;
                }
                break;
            }
            return false;
        }

    private:
        bool HasMarker(FName Tag) const
        {
            for (TActorIterator<ATargetPoint> It(World.Get()); It; ++It)
            {
                if (It->ActorHasTag(Tag))
                {
                    return true;
                }
            }
            return false;
        }

        FAutomationTestBase& Test;
        TWeakObjectPtr<UWorld> World;
        TWeakObjectPtr<APawn> Pawn;
        TWeakObjectPtr<AActor> StreamActor;
        TWeakObjectPtr<UWorldPartitionStreamingSourceComponent> Source;
        TArray<double> FramesMs;
        double Deadline;
        double StageAt = 0.0;
        double LastSampleAt = 0.0;
        double OldCellsReleasedAt = 0.0;
        int32 Step = 0;
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryRegionStreaming, "WarlockStory.RegionStreaming.Standalone",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryRegionStreaming::RunTest(const FString& Parameters)
{
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (!World || World->WorldType != EWorldType::Game || World->GetNetMode() != NM_Standalone
            || World->GetMapName() != TEXT("L_RegionStreamingProbe_WP"))
        {
            continue;
        }
        const auto* Controller = World->GetFirstPlayerController();
        APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
        if (Pawn && TestNotNull(TEXT("World Partition is active"), World->GetWorldPartition()))
        {
            ADD_LATENT_AUTOMATION_COMMAND(FRegionStreamingProbe(*this, *World, *Pawn));
            return true;
        }
    }
    AddError(TEXT("Launch the partitioned region probe standalone."));
    return false;
}

#endif
