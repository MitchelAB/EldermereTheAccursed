#pragma once

#include "GameFramework/SaveGame.h"
#include "WarlockStoryConduit.h"
#include "WarlockStoryCampaignSave.generated.h"

UCLASS()
class WARLOCKSTORY_API UWarlockStoryCampaignSave : public USaveGame
{
    GENERATED_BODY()

public:
    static constexpr int32 CurrentVersion = 3;
    static constexpr int32 SlotCount = 3;

    UPROPERTY(SaveGame)
    int32 Version = 0;

    UPROPERTY(SaveGame)
    FGuid CampaignId;

    UPROPERTY(SaveGame)
    FString CharacterName;

    UPROPERTY(SaveGame)
    FName EntityId;

    UPROPERTY()
    FName SelectedSpellId;

    UPROPERTY(SaveGame)
    TArray<FName> StoryGates;

    UPROPERTY(SaveGame)
    int32 Corruption = 0;

    UPROPERTY(SaveGame)
    TArray<FWarlockStoryOwnedConduit> Conduits;

    UPROPERTY(SaveGame)
    FGuid EquippedConduitId;

    bool IsValidRecord() const;
    static bool IsValidName(const FString& Name);
};
