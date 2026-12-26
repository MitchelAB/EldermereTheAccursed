#pragma once

#include "Engine/DataAsset.h"
#include "WarlockStoryConduit.generated.h"

class UWarlockStorySpellDefinition;
class UStaticMesh;

USTRUCT(BlueprintType)
struct FWarlockStoryOwnedConduit
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Conduit")
    FGuid InstanceId;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Conduit")
    FName DefinitionId;
};

UCLASS(BlueprintType)
class WARLOCKSTORY_API UWarlockStoryConduitDefinition : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conduit")
    FName DefinitionId;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conduit")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conduit")
    FText RuneDescription;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conduit")
    TSoftObjectPtr<UWarlockStorySpellDefinition> GrantedSpell;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Conduit")
    TSoftObjectPtr<UStaticMesh> DisplayMesh;
};
