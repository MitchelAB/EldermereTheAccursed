#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "GameFramework/GameStateBase.h"
#include "Misc/AutomationTest.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryCoopAdmission.h"
#include "WarlockStoryPlayerState.h"

namespace
{
    UWorld* FindAdmissionFixtureWorld(ENetMode Mode)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (Context.WorldType == EWorldType::Game && World && World->GetNetMode() == Mode
                && World->GetMapName() == TEXT("L_CoopAdmissionFixture"))
            {
                return World;
            }
        }
        return nullptr;
    }

    bool VerifyStandaloneAdmission(FAutomationTestBase& Test, bool bEscaped)
    {
        UWorld* World = FindAdmissionFixtureWorld(NM_Standalone);
        auto* Mode = World ? World->GetAuthGameMode<AWarlockStoryCoopAdmissionGameMode>() : nullptr;
        auto* Player = World ? World->GetFirstPlayerController() : nullptr;
        auto* State = Player ? Player->GetPlayerState<AWarlockStoryPlayerState>() : nullptr;
        if (!Test.TestTrue(TEXT("The standalone admission map has a bound local pawn"),
            Mode && State && State->GetAncientEntity() && Cast<AWarlockStoryCharacter>(Player->GetPawn())))
        {
            return false;
        }
        Test.TestEqual(TEXT("Local escape progress follows the server-owned profile"),
            State->HasStoryGate(AWarlockStoryCoopAdmissionGameMode::FixtureEscapeGate), bEscaped);
        if (!bEscaped)
        {
            Test.TestEqual(TEXT("The early character can play solo but cannot admit a peer"),
                Mode->GetPeerAdmissionError(TEXT("ReadyPeer")), FString(TEXT("FixtureHostHasNotEscaped")));
            return true;
        }
        Test.TestTrue(TEXT("A compatible escaped peer is eligible"), Mode->GetPeerAdmissionError(TEXT("ReadyPeer")).IsEmpty());
        Test.TestEqual(TEXT("A pre-escape peer is ineligible"), Mode->GetPeerAdmissionError(TEXT("EarlyPeer")),
            FString(TEXT("FixturePeerHasNotEscaped")));
        Test.TestEqual(TEXT("An incompatible escaped peer is ineligible"), Mode->GetPeerAdmissionError(TEXT("OtherChapter")),
            FString(TEXT("FixtureIncompatibleChapter")));
        Test.TestEqual(TEXT("An unknown profile cannot join"), Mode->GetPeerAdmissionError(TEXT("MissingPeer")),
            FString(TEXT("FixturePeerProfileUnavailable")));
        Test.TestFalse(TEXT("The host profile cannot join itself"), Mode->GetPeerAdmissionError(TEXT("ReadyHost")).IsEmpty());
        return true;
    }

    class FVerifyAdmissionPlayers final : public IAutomationLatentCommand
    {
    public:
        FVerifyAdmissionPlayers(FAutomationTestBase& InTest, ENetMode InMode)
            : Test(InTest), Mode(InMode), Deadline(FPlatformTime::Seconds() + (InMode == NM_ListenServer ? 210.0 : 25.0)) {}

        bool Update() override
        {
            UWorld* World = FindAdmissionFixtureWorld(Mode);
            const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
            const auto* Player = World ? World->GetFirstPlayerController() : nullptr;
            const auto* Local = Player ? Player->GetPlayerState<AWarlockStoryPlayerState>() : nullptr;
            const AWarlockStoryPlayerState* Host = nullptr;
            const AWarlockStoryPlayerState* Peer = nullptr;
            if (GameState)
            {
                for (const APlayerState* Entry : GameState->PlayerArray)
                {
                    if (Entry->GetPlayerName() == TEXT("ReadyHost"))
                    {
                        Host = Cast<AWarlockStoryPlayerState>(Entry);
                    }
                    else if (Entry->GetPlayerName() == TEXT("ReadyPeer"))
                    {
                        Peer = Cast<AWarlockStoryPlayerState>(Entry);
                    }
                }
            }

            if (Local && Cast<AWarlockStoryCharacter>(Player->GetPawn()) && Host && Host->GetAncientEntity()
                && Peer && Peer->GetAncientEntity() && Peer->HasStoryGate(AWarlockStoryCoopAdmissionGameMode::FixtureEscapeGate))
            {
                Test.TestEqual(TEXT("Only the host and compatible peer have player states"), GameState->PlayerArray.Num(), 2);
                Test.TestTrue(TEXT("The local player is the expected admitted profile"), Local == (Mode == NM_Client ? Peer : Host));
                Test.TestEqual(TEXT("Host retains Void binding"), Host->GetAncientEntity()->EntityId, FName(TEXT("UnboundVoid")));
                Test.TestEqual(TEXT("Peer retains Withered binding"), Peer->GetAncientEntity()->EntityId, FName(TEXT("WitheredKing")));
                Test.TestEqual(TEXT("Host story progress is visible only on the authority and to its owner"),
                    Host->HasStoryGate(AWarlockStoryCoopAdmissionGameMode::FixtureEscapeGate), Mode == NM_ListenServer);
                return true;
            }
            if (FPlatformTime::Seconds() > Deadline)
            {
                Test.AddError(TEXT("Timed out waiting for the two admitted profiles, entity bindings and local pawn."));
                return true;
            }
            return false;
        }

    private:
        FAutomationTestBase& Test;
        ENetMode Mode;
        double Deadline;
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryAdmissionStandaloneEarly, "WarlockStory.CoopAdmission.StandaloneEarly",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryAdmissionStandaloneEarly::RunTest(const FString& Parameters)
{
    return VerifyStandaloneAdmission(*this, false);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryAdmissionStandaloneReady, "WarlockStory.CoopAdmission.StandaloneReady",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryAdmissionStandaloneReady::RunTest(const FString& Parameters)
{
    return VerifyStandaloneAdmission(*this, true);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryAdmissionHost, "WarlockStory.CoopAdmission.Host",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryAdmissionHost::RunTest(const FString& Parameters)
{
    ADD_LATENT_AUTOMATION_COMMAND(FVerifyAdmissionPlayers(*this, NM_ListenServer));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryAdmissionPeer, "WarlockStory.CoopAdmission.Peer",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryAdmissionPeer::RunTest(const FString& Parameters)
{
    ADD_LATENT_AUTOMATION_COMMAND(FVerifyAdmissionPlayers(*this, NM_Client));
    return true;
}

#endif
