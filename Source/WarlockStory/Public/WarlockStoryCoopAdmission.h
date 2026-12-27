#pragma once

#include "Engine/DataAsset.h"
#include "WarlockStoryGameMode.h"
#include "WarlockStoryCoopAdmission.generated.h"

USTRUCT(BlueprintType)
struct FWarlockStoryAdmissionFixtureCharacter
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fixture Character")
    FName EntityId;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fixture Character")
    FName ChapterId;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fixture Character")
    bool bEscapedDungeon = false;
};

// Synthetic server-owned character records for the admission development map.
UCLASS(BlueprintType)
class WARLOCKSTORY_API UWarlockStoryCoopAdmissionDefinition : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fixture Admission")
    FName DefaultHostProfile;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fixture Admission")
    TMap<FName, FWarlockStoryAdmissionFixtureCharacter> Profiles;
};

UCLASS()
class WARLOCKSTORY_API AWarlockStoryCoopAdmissionGameMode : public AWarlockStoryGameMode
{
    GENERATED_BODY()

public:
    virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId,
        FString& ErrorMessage) override;
    virtual APlayerController* Login(UPlayer* NewPlayer, ENetRole InRemoteRole, const FString& Portal,
        const FString& Options, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;

    FString GetPeerAdmissionError(FName PeerProfile) const;
    static const FName FixtureEscapeGate;

private:
    UPROPERTY(Transient)
    TObjectPtr<UWarlockStoryCoopAdmissionDefinition> Definition;

    FName HostProfile;
};
