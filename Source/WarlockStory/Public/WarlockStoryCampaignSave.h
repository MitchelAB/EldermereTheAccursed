#pragma once

#include "GameFramework/SaveGame.h"
#include "WarlockStoryCampaignSave.generated.h"

UCLASS()
class WARLOCKSTORY_API UWarlockStoryCampaignSave : public USaveGame
{
    GENERATED_BODY()

public:
    static constexpr int32 CurrentVersion = 1;
    static constexpr int32 SlotCount = 3;

    UPROPERTY(SaveGame)
    int32 Version = 0;

    UPROPERTY(SaveGame)
    FGuid CampaignId;

    UPROPERTY(SaveGame)
    FString CharacterName;

    UPROPERTY(SaveGame)
    FName EntityId;

    UPROPERTY(SaveGame)
    TArray<FName> StoryGates;

    bool IsValidRecord() const;
    static bool IsValidName(const FString& Name);
};
