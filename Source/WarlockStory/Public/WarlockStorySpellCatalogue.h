#pragma once

#include "Engine/DataAsset.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStorySpellCatalogue.generated.h"

UENUM(BlueprintType)
enum class EWarlockStorySpellCastMode : uint8
{
    Instant,
    Charged,
    Sustained
};

UENUM(BlueprintType)
enum class EWarlockStorySpellResourcePolicy : uint8
{
    AccursedMana,
    AccursedManaAndCorruptHealth,
    ConventionalCooldownOnly
};

USTRUCT(BlueprintType)
struct FWarlockStorySpellEntityVariation
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic")
    FName EntityId;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic", meta = (MultiLine = true))
    FText Behavior;
};

USTRUCT(BlueprintType)
struct FWarlockStorySpellCatalogueEntry
{
    GENERATED_BODY()

    // Catalogue IDs remain stable when presentation texts and asset paths change.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic")
    FName SpellId;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic")
    EWarlockStoryMagicSchool School = EWarlockStoryMagicSchool::Fixture;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic")
    EWarlockStorySpellCastMode CastMode = EWarlockStorySpellCastMode::Instant;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic")
    EWarlockStorySpellResourcePolicy ResourcePolicy = EWarlockStorySpellResourcePolicy::AccursedMana;

    // Introductory acquisition is a subset of the permanent school affinities.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic")
    TArray<FName> IntroductoryEntities;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic", meta = (MultiLine = true))
    FText CoreBehavior;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic", meta = (MultiLine = true))
    FText CorruptionBehavior;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic")
    TArray<FWarlockStorySpellEntityVariation> Variations;
};

// Approved design identities. The casting component consumes separate runtime definitions.
UCLASS(BlueprintType)
class WARLOCKSTORY_API UWarlockStorySpellCatalogue : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Magic")
    TArray<FWarlockStorySpellCatalogueEntry> Entries;
};
