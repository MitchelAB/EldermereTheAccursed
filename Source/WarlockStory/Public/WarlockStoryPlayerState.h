#pragma once

#include "GameFramework/PlayerState.h"
#include "WarlockStoryPlayerState.generated.h"

class UWarlockStoryAncientEntity;
class UWarlockStorySpellDefinition;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryPlayerState : public APlayerState
{
    GENERATED_BODY()

public:
    AWarlockStoryPlayerState();

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Character|Entity")
    bool BindAncientEntity(FName EntityId);

    UFUNCTION(BlueprintPure, Category = "Character|Entity")
    const UWarlockStoryAncientEntity* GetAncientEntity() const { return AncientEntity; }

    UFUNCTION(BlueprintPure, Category = "Character|Entity")
    const UWarlockStoryAncientEntity* GetActiveEntity() const;

    UFUNCTION(BlueprintPure, Category = "Character|Entity")
    bool CanUseSpell(const UWarlockStorySpellDefinition* Spell) const;
    bool SetPracticeEntity(FName EntityId);
    UWarlockStoryAncientEntity* FindEntity(FName EntityId) const;
    TArray<const UWarlockStoryAncientEntity*> GetAvailableEntities() const;
    const TArray<FName>& GetStoryGates() const { return StoryGates; }

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Story")
    void SetStoryGate(FName Gate, bool bUnlocked);

    UFUNCTION(BlueprintPure, Category = "Story")
    bool HasStoryGate(FName Gate) const { return !Gate.IsNone() && StoryGates.Contains(Gate); }

    virtual void CopyProperties(APlayerState* PlayerState) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    UPROPERTY(EditDefaultsOnly, Category = "Character|Entity")
    TArray<TSoftObjectPtr<UWarlockStoryAncientEntity>> EntityDefinitions;

    UPROPERTY(Replicated)
    TObjectPtr<UWarlockStoryAncientEntity> AncientEntity;

    UPROPERTY(Replicated, Transient)
    TObjectPtr<UWarlockStoryAncientEntity> PracticeEntity;

    UPROPERTY(Replicated, Transient)
    TArray<FName> StoryGates;
};
