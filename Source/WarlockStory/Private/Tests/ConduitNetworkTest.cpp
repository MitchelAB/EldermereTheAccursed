#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"

namespace
{
    const FName NetworkConduitId(TEXT("PracticeVoidConduit"));
    constexpr auto NetworkConduitSlot = EWarlockStorySpellSlot::RightHand;

    class FConduitNetworkFixture final : public IAutomationLatentCommand
    {
    public:
        FConduitNetworkFixture(FAutomationTestBase& InTest, UWorld& InWorld)
            : Test(InTest), World(&InWorld), Deadline(FPlatformTime::Seconds() + 65.0)
        {
        }

        bool Update() override
        {
            if (!World.IsValid() || FPlatformTime::Seconds() >= Deadline)
            {
                Test.AddError(FString::Printf(TEXT("Timed out in conduit network test at step %d."), Step));
                return true;
            }
            auto* Controller = Cast<AWarlockStoryPlayerController>(World->GetFirstPlayerController());
            auto* State = Controller ? Controller->GetPlayerState<AWarlockStoryPlayerState>() : nullptr;
            if (!Controller || !State || !State->GetActiveEntity())
            {
                return false;
            }
            return World->GetNetMode() == NM_ListenServer ? UpdateHost(*Controller, *State)
                : UpdateClient(*Controller, *State);
        }

    private:
        bool UpdateHost(AWarlockStoryPlayerController& Host, AWarlockStoryPlayerState& HostState)
        {
            for (TActorIterator<AWarlockStoryPlayerController> It(World.Get()); It; ++It)
            {
                auto* RemoteState = It->GetPlayerState<AWarlockStoryPlayerState>();
                auto* RemotePawn = Cast<AWarlockStoryCharacter>(It->GetPawn());
                if (*It == &Host || !RemoteState || !RemotePawn || !RemoteState->GetActiveEntity())
                {
                    continue;
                }
                if (Step == 0)
                {
                    const FGuid HostItem = HostState.AddConduit(NetworkConduitId);
                    Test.TestTrue(TEXT("The server grants the host's own conduit"), HostItem.IsValid());
                    ClientItem = RemoteState->AddConduit(NetworkConduitId);
                    Test.TestTrue(TEXT("The server grants a distinct client-owned conduit"), ClientItem.IsValid()
                        && ClientItem != HostItem);
                    ++Step;
                }
                const auto* Spells = RemotePawn->GetSpellcasting();
                const auto* Rune = RemoteState->GetEquippedConduitSpell();
                if (Step == 1 && RemoteState->GetEquippedConduitId() == ClientItem && Rune && Spells->GetSlotSpell(NetworkConduitSlot) == Rune)
                {
                    Test.TestFalse(TEXT("The client equip does not affect host equipment"), HostState.GetEquippedConduitId().IsValid());
                    ++Step;
                }
                if (Step == 2 && !RemoteState->GetEquippedConduitId().IsValid())
                {
                    Test.TestNull(TEXT("Authority clears the revoked rune slot"), Spells->GetSlotSpell(NetworkConduitSlot));
                    return true;
                }
            }
            return false;
        }

        bool UpdateClient(AWarlockStoryPlayerController& Local, AWarlockStoryPlayerState& State)
        {
            auto* Pawn = Cast<AWarlockStoryCharacter>(Local.GetPawn());
            if (!Pawn || State.GetConduits().IsEmpty())
            {
                return false;
            }
            auto* Spells = Pawn->GetSpellcasting();
            const auto* Definition = State.FindConduitDefinition(NetworkConduitId);
            const auto* Rune = Definition ? Definition->GrantedSpell.LoadSynchronous() : nullptr;
            if (!Test.TestNotNull(TEXT("The client can resolve the conduit rune"), Rune))
            {
                return true;
            }
            if (Step == 0)
            {
                Test.TestFalse(TEXT("The client cannot grant its own item"), State.AddConduit(NetworkConduitId).IsValid());
                Test.TestFalse(TEXT("Owning the conduit alone does not unlock its rune"), Spells->CanUseSpell(Rune));
                for (TActorIterator<AWarlockStoryPlayerState> It(World.Get()); It; ++It)
                {
                    if (*It != &State)
                    {
                        Test.TestTrue(TEXT("The host inventory is private"), It->GetConduits().IsEmpty());
                    }
                }
                Local.RequestConduitEquip(State.GetConduits()[0].InstanceId);
                ++Step;
            }
            if (Step == 1 && State.GetEquippedConduitSpell() == Rune && Spells->GetAvailableSpells().Contains(Rune))
            {
                Spells->RequestEquipSpell(NetworkConduitSlot, Spells->GetAvailableSpells().IndexOfByKey(Rune));
                ++Step;
            }
            if (Step == 2 && Spells->GetSlotSpell(NetworkConduitSlot) == Rune)
            {
                Local.RequestConduitEquip(FGuid());
                ++Step;
            }
            return Step == 3 && !State.GetEquippedConduitId().IsValid() && !Spells->GetAvailableSpells().Contains(Rune)
                && Spells->GetSlotSpell(NetworkConduitSlot) == nullptr;
        }

        FAutomationTestBase& Test;
        TWeakObjectPtr<UWorld> World;
        double Deadline;
        FGuid ClientItem;
        int32 Step = 0;
    };

    bool QueueConduitNetworkFixture(FAutomationTestBase& Test, ENetMode Mode)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            auto* World = Context.World();
            if (World && World->WorldType == EWorldType::Game && World->GetNetMode() == Mode
                && AWarlockStoryPlayerController::IsArcanePracticeWorld(World))
            {
                ADD_LATENT_AUTOMATION_COMMAND(FConduitNetworkFixture(Test, *World));
                return true;
            }
        }
        Test.AddError(TEXT("Launch Arcane Testing Grounds in the expected network mode."));
        return false;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryConduitHost, "WarlockStory.ConduitNetwork.Host",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryConduitHost::RunTest(const FString& Parameters)
{
    return QueueConduitNetworkFixture(*this, NM_ListenServer);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryConduitClient, "WarlockStory.ConduitNetwork.Client",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryConduitClient::RunTest(const FString& Parameters)
{
    return QueueConduitNetworkFixture(*this, NM_Client);
}

#endif
