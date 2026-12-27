#include "WarlockStoryCoopAdmission.h"

#include "Engine/LocalPlayer.h"
#include "Kismet/GameplayStatics.h"
#include "WarlockStoryPlayerState.h"

DEFINE_LOG_CATEGORY_STATIC(LogWarlockCoopAdmission, Log, All);

const FName AWarlockStoryCoopAdmissionGameMode::FixtureEscapeGate(TEXT("Fixture.Coop.EscapedDungeon"));

namespace
{
    FName ReadFixtureProfile(const UWarlockStoryCoopAdmissionDefinition* Definition, const FString& Options, const TCHAR* Key)
    {
        const FString Value = UGameplayStatics::ParseOption(Options, Key);
        if (Definition && !Value.IsEmpty())
        {
            for (const auto& Entry : Definition->Profiles)
            {
                if (Value.Equals(Entry.Key.ToString(), ESearchCase::IgnoreCase))
                {
                    return Entry.Key;
                }
            }
        }
        return NAME_None;
    }
}

void AWarlockStoryCoopAdmissionGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);
#if UE_BUILD_SHIPPING || UE_BUILD_TEST
    ErrorMessage = TEXT("FixtureUnavailable");
#else
    Definition = LoadObject<UWarlockStoryCoopAdmissionDefinition>(nullptr,
        TEXT("/Game/WarlockStory/Dev/CoopAdmission/DA_CoopAdmissionFixture.DA_CoopAdmissionFixture"));
    if (!Definition)
    {
        return;
    }
    HostProfile = UGameplayStatics::HasOption(Options, TEXT("HostProfile"))
        ? ReadFixtureProfile(Definition, Options, TEXT("HostProfile")) : Definition->DefaultHostProfile;
#endif
}

FString AWarlockStoryCoopAdmissionGameMode::GetPeerAdmissionError(FName PeerProfile) const
{
    const auto* Host = Definition ? Definition->Profiles.Find(HostProfile) : nullptr;
    if (!Host || !Host->bEscapedDungeon || Host->ChapterId.IsNone())
    {
        return TEXT("FixtureHostHasNotEscaped");
    }
    const auto* Peer = Definition->Profiles.Find(PeerProfile);
    if (!Peer || PeerProfile == HostProfile)
    {
        return TEXT("FixturePeerProfileUnavailable");
    }
    if (!Peer->bEscapedDungeon)
    {
        return TEXT("FixturePeerHasNotEscaped");
    }
    if (Peer->ChapterId != Host->ChapterId)
    {
        return TEXT("FixtureIncompatibleChapter");
    }
    return FString();
}

void AWarlockStoryCoopAdmissionGameMode::PreLogin(const FString& Options, const FString& Address,
    const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
    Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
    if (ErrorMessage.IsEmpty())
    {
        ErrorMessage = GetPeerAdmissionError(ReadFixtureProfile(Definition, Options, TEXT("PeerProfile")));
    }
}

APlayerController* AWarlockStoryCoopAdmissionGameMode::Login(UPlayer* NewPlayer, ENetRole InRemoteRole,
    const FString& Portal, const FString& Options, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
    const bool bLocal = Cast<ULocalPlayer>(NewPlayer) != nullptr;
    const FName ProfileId = bLocal ? HostProfile : ReadFixtureProfile(Definition, Options, TEXT("PeerProfile"));
    if (!bLocal)
    {
        ErrorMessage = GetPeerAdmissionError(ProfileId);
        if (!ErrorMessage.IsEmpty())
        {
            return nullptr;
        }
    }
    const auto* Profile = Definition ? Definition->Profiles.Find(ProfileId) : nullptr;
    if (!Profile)
    {
        ErrorMessage = TEXT("FixtureLocalProfileUnavailable");
        return nullptr;
    }

    auto* Player = Super::Login(NewPlayer, InRemoteRole, Portal, Options, UniqueId, ErrorMessage);
    if (!Player)
    {
        return nullptr;
    }
    auto* State = Player->GetPlayerState<AWarlockStoryPlayerState>();
    if (!State || !State->BindAncientEntity(Profile->EntityId))
    {
        ErrorMessage = TEXT("FixtureEntityUnavailable");
        Player->Destroy();
        return nullptr;
    }
    State->SetPlayerName(ProfileId.ToString());
    State->SetStoryGate(FixtureEscapeGate, Profile->bEscapedDungeon);
    UE_LOG(LogWarlockCoopAdmission, Display, TEXT("Admitted fixture %s as %s"), *ProfileId.ToString(),
        bLocal ? TEXT("local player") : TEXT("peer"));
    return Player;
}
