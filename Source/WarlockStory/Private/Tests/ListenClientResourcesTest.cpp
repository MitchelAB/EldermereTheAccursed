#include "WarlockStoryCharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "WarlockStoryResourceStation.h"
#include "WarlockStoryResourcesComponent.h"

namespace
{
    class FListenClientSequence final : public IAutomationLatentCommand
    {
    public:
        FListenClientSequence(FAutomationTestBase& InTest, UWorld& InWorld, APlayerController& InPlayer,
            AWarlockStoryResourceStation& InDrain, AWarlockStoryResourceStation& InRefill)
            : Test(InTest), World(&InWorld), Player(&InPlayer), Station(&InDrain), Refill(&InRefill)
        {
            Deadline = FPlatformTime::Seconds() + 15.0;
        }

        virtual bool Update() override
        {
            if (!World.IsValid() || !Player.IsValid() || !Station.IsValid() || !Refill.IsValid())
            {
                Test.AddError(TEXT("The listen client lost its world, controller, or test stations."));
                return true;
            }

            auto* Pawn = Cast<AWarlockStoryCharacter>(Player->GetPawn());
            const double Now = FPlatformTime::Seconds();
            if (Now > Deadline)
            {
                SendKey(EKeys::W, IE_Released);
                SendKey(EKeys::E, IE_Released);
                Test.AddError(FString::Printf(
                    TEXT("Listen-client step %d timed out. Current health and mana: %.0f, %.0f."),
                    static_cast<int32>(Step), Pawn ? Pawn->GetResources()->GetHealth() : -1.0f,
                    Pawn ? Pawn->GetResources()->GetMana() : -1.0f));
                return true;
            }

            if (!Pawn || Now < Earliest)
            {
                return false;
            }

            UWarlockStoryResourcesComponent* Resources = Pawn->GetResources();
            switch (Step)
            {
            case EStep::WaitForPlayers:
                if (AWarlockStoryCharacter* Other = FindOtherPawn(Pawn);
                    Other && AtResources(Resources, 100.0f, 100.0f))
                {
                    Test.TestFalse(TEXT("The local client does not own gameplay authority"), Pawn->HasAuthority());
                    Test.TestTrue(TEXT("The host pawn appears as a simulated proxy"), Other->GetLocalRole() == ROLE_SimulatedProxy);
                    Test.TestEqual(TEXT("Host health is private"), Other->GetResources()->GetHealth(), 0.0f);
                    Test.TestEqual(TEXT("Host mana is private"), Other->GetResources()->GetMana(), 0.0f);
                    Test.TestFalse(TEXT("Local mutation cannot spend mana"), Resources->TrySpendMana(10.0f));
                    Test.TestEqual(TEXT("Local mutation cannot apply damage"), Resources->RemoveHealth(10.0f), 0.0f);
                    Test.TestNull(TEXT("Drain station is out of range from spawn"), Pawn->FindInteractionTarget());
                    SendKey(EKeys::E, IE_Pressed);
                    Advance(EStep::StartDrainApproach, 0.25);
                }
                break;

            case EStep::StartDrainApproach:
                Test.TestTrue(TEXT("Out-of-range use preserves both resources"), AtResources(Resources, 100.0f, 100.0f));
                SendKey(EKeys::E, IE_Released);
                StartApproach(*Pawn);
                break;

            case EStep::Approach:
                if (FVector::Dist2D(Pawn->GetActorLocation(), Station->GetActorLocation()) <= 170.0)
                {
                    SendKey(EKeys::W, IE_Released);
                    Aim(*Pawn, true);
                    Advance(EStep::PressInteract, 0.3);
                }
                break;

            case EStep::PressInteract:
                Aim(*Pawn, true);
                Test.TestTrue(TEXT("Client focuses the expected station"), Pawn->FindInteractionTarget() == Station.Get());
                SendKey(EKeys::E, IE_Pressed);
                Advance(Station == Refill ? EStep::WaitForRefill : EStep::WaitForDrain, 0.25);
                break;

            case EStep::WaitForDrain:
                if (AtResources(Resources, 75.0f, 80.0f))
                {
                    Test.AddInfo(TEXT("The server applied client use and replicated 75 health and 80 mana to the owner."));
                    SendKey(EKeys::E, IE_Released);
                    Station = Refill;
                    StartApproach(*Pawn);
                }
                break;

            case EStep::WaitForRefill:
                if (AtResources(Resources, 100.0f, 100.0f))
                {
                    SendKey(EKeys::E, IE_Released);
                    Test.AddInfo(TEXT("The server refilled the client and replicated both values at 100."));
                    return true;
                }
                break;
            }

            return false;
        }

    private:
        enum class EStep
        {
            WaitForPlayers,
            StartDrainApproach,
            Approach,
            PressInteract,
            WaitForDrain,
            WaitForRefill
        };

        AWarlockStoryCharacter* FindOtherPawn(const AWarlockStoryCharacter* LocalPawn) const
        {
            for (TActorIterator<AWarlockStoryCharacter> It(World.Get()); It; ++It)
            {
                if (*It != LocalPawn)
                {
                    return *It;
                }
            }
            return nullptr;
        }

        static bool AtResources(const UWarlockStoryResourcesComponent* Resources, float Health, float Mana)
        {
            return Resources->GetHealth() == Health && Resources->GetMana() == Mana;
        }

        void StartApproach(const AWarlockStoryCharacter& Pawn)
        {
            Aim(Pawn, false);
            SendKey(EKeys::W, IE_Pressed);
            Advance(EStep::Approach);
        }

        void Aim(const AWarlockStoryCharacter& Pawn, bool bAimAtCenter) const
        {
            FRotator View = (Station->GetActorLocation() - Pawn.GetPawnViewLocation()).Rotation();
            if (!bAimAtCenter)
            {
                View.Pitch = 0.0;
            }
            Player->SetControlRotation(View);
        }

        void SendKey(const FKey& Key, EInputEvent Event) const
        {
            const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
            const float Amount = Event == IE_Pressed ? 1.0f : 0.0f;
            Player->InputKey(FInputKeyEventArgs(nullptr, Device, Key, Event, Amount, false, FPlatformTime::Cycles64()));
        }

        void Advance(EStep Next, double Delay = 0.0)
        {
            const double Now = FPlatformTime::Seconds();
            Step = Next;
            Earliest = Now + Delay;
            Deadline = Now + 12.0;
        }

        FAutomationTestBase& Test;
        TWeakObjectPtr<UWorld> World;
        TWeakObjectPtr<APlayerController> Player;
        TWeakObjectPtr<AWarlockStoryResourceStation> Station;
        TWeakObjectPtr<AWarlockStoryResourceStation> Refill;
        EStep Step = EStep::WaitForPlayers;
        double Earliest = 0.0;
        double Deadline = 0.0;
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryListenClientTest, "WarlockStory.ListenServer.ClientInteractionAndResources",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryListenClientTest::RunTest(const FString& Parameters)
{
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (!World || World->WorldType != EWorldType::Game || World->GetNetMode() != NM_Client
            || World->GetMapName() != TEXT("L_MovementGym"))
        {
            continue;
        }

        APlayerController* Player = World->GetFirstPlayerController();
        AWarlockStoryResourceStation* Drain = nullptr;
        AWarlockStoryResourceStation* Refill = nullptr;
        for (TActorIterator<AWarlockStoryResourceStation> It(World); It; ++It)
        {
            if (It->ActorHasTag(TEXT("ResourceDrain")))
            {
                Drain = *It;
            }
            else if (It->ActorHasTag(TEXT("ResourceRefill")))
            {
                Refill = *It;
            }
        }

        if (Player && Drain && Refill)
        {
            ADD_LATENT_AUTOMATION_COMMAND(FListenClientSequence(*this, *World, *Player, *Drain, *Refill));
            return true;
        }
    }

    AddError(TEXT("Connect a standalone client to a listen host on L_MovementGym."));
    return false;
}

#endif
