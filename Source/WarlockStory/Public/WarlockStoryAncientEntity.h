#pragma once

#include "Engine/DataAsset.h"
#include "WarlockStoryAncientEntity.generated.h"

class UWarlockStorySpellDefinition;
class UTexture2D;

UENUM(BlueprintType)
enum class EWarlockStoryMagicSchool : uint8
{
    Fixture,
    Void,
    Gravity,
    Soul,
    Necromancy,
    Shadow,
    Blood,
    Infernal,
    Lightning,
    Arcane,
    Illusion,
    Healing,
    Protective,
    Nature
};

UCLASS(BlueprintType)
class WARLOCKSTORY_API UWarlockStoryAncientEntity : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity")
    FName EntityId;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity", meta = (MultiLine = true))
    FText Description;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Presentation")
    TObjectPtr<UTexture2D> PreviewPortrait;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Magic")
    EWarlockStoryMagicSchool PrimarySchool = EWarlockStoryMagicSchool::Fixture;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Magic")
    TArray<EWarlockStoryMagicSchool> SecondarySchools;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Magic")
    FName PassiveId;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Magic|Passives", meta = (ClampMin = "1.0"))
    float UndeadHealthMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Magic|Passives", meta = (ClampMin = "1.0"))
    float UndeadDamageMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Magic|Passives", meta = (ClampMin = "0", ClampMax = "1"))
    float BloodHealthFromDamage = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Magic|Passives", meta = (ClampMin = "0"))
    float ManaOnEnemyDefeat = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Magic")
    TArray<FName> UltimateIds;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Introduction")
    TArray<FName> StartingAbilityRoles;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Introduction")
    TArray<TSoftObjectPtr<UWarlockStorySpellDefinition>> StagingSpells;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Introduction")
    FName TutorialChallengeId;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Corruption")
    FName CorruptionProfileId;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Corruption")
    TMap<FName, int32> CorruptionEventDeltas;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Entity|Corruption", meta = (ClampMin = "1.0", ClampMax = "2.0"))
    float FullCorruptionSpellDamageMultiplier = 1.0f;

    UFUNCTION(BlueprintPure, Category = "Entity|Magic")
    bool AllowsSchool(EWarlockStoryMagicSchool School, bool bPrimaryOnly = false) const;
};
