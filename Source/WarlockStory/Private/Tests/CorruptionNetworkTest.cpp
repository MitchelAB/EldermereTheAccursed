#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStoryPlayerState.h"

namespace
{
    class FCorruptionNetworkCheck final : public IAutomationLatentCommand
    {
    public:
        FCorruptionNetworkCheck(FAutomationTestBase& InTest, UWorld& InWorld)
            : Test(InTest), World(&InWorld), Deadline(FPlatformTime::Seconds() + 65.0)
        {
        }

        bool Update() override
        {
            if (!World.IsValid() || FPlatformTime::Seconds() >= Deadline)
            {
                Test.AddError(TEXT("Timed out waiting for replication of the corruption exercise."));
                return true;
            }
            auto* Local = Cast<AWarlockStoryPlayerController>(World->GetFirstPlayerController());
            if (!Local || !Local->GetPlayerState<AWarlockStoryPlayerState>())
            {
                return false;
            }
            auto* OwnState = Local->GetPlayerState<AWarlockStoryPlayerState>();
            if (World->GetNetMode() == NM_ListenServer)
            {
                for (TActorIterator<AWarlockStoryPlayerController> It(World.Get()); It; ++It)
                {
                    const auto* Remote = It->GetPlayerState<AWarlockStoryPlayerState>();
                    if (*It != Local && Remote)
                    {
                        if (Step == 0 && Remote->GetCorruption() == 20)
                        {
                            Test.TestTrue(TEXT("Authority accepted the client's exposure"), Remote->HasAuthority());
                            ++Step;
                        }
                        if (Step == 1 && Remote->GetCorruption() == 0)
                        {
                            Test.TestEqual(TEXT("The remote trial leaves the host's corruption alone"), OwnState->GetCorruption(), 0);
                            return true;
                        }
                    }
                }
                return false;
            }

            if (Step == 0 && OwnState->GetActiveEntity())
            {
                Test.TestFalse(TEXT("Clients cannot directly change corruption"),
                    OwnState->ApplyCorruptionEvent(AWarlockStoryPlayerState::PracticeExposureEvent));
                Test.TestEqual(TEXT("The owner's value remains server-owned"), OwnState->GetCorruption(), 0);
                Local->CorruptionPractice(TEXT("Expose"));
                ++Step;
            }
            if (Step == 1 && OwnState->GetCorruption() == 20)
            {
                Test.TestTrue(TEXT("The owning client receives its spell scaling"),
                    FMath::IsNearlyEqual(OwnState->GetCorruptionSpellDamageMultiplier(), 1.05f));
                Local->CorruptionPractice(TEXT("Resist"));
                ++Step;
            }
            return Step == 2 && OwnState->GetCorruption() == 0;
        }

    private:
        FAutomationTestBase& Test;
        TWeakObjectPtr<UWorld> World;
        double Deadline;
        int32 Step = 0;
    };

    bool QueueCorruptionNetworkCheck(FAutomationTestBase& Test, ENetMode Mode)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (World && World->WorldType == EWorldType::Game && World->GetNetMode() == Mode
                && AWarlockStoryPlayerController::IsArcanePracticeWorld(World))
            {
                ADD_LATENT_AUTOMATION_COMMAND(FCorruptionNetworkCheck(Test, *World));
                return true;
            }
        }
        Test.AddError(TEXT("Launch Arcane Testing Grounds in the expected network mode."));
        return false;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryCorruptionHost, "WarlockStory.Corruption.Host",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryCorruptionHost::RunTest(const FString& Parameters)
{
    return QueueCorruptionNetworkCheck(*this, NM_ListenServer);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryCorruptionClient, "WarlockStory.Corruption.Client",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryCorruptionClient::RunTest(const FString& Parameters)
{
    return QueueCorruptionNetworkCheck(*this, NM_Client);
}

#endif
