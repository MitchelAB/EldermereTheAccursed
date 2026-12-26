#pragma once

#include "GameFramework/PlayerState.h"
#include "WarlockStoryConduit.h"
#include "WarlockStoryPlayerState.generated.h"

class UWarlockStoryAncientEntity;
class UWarlockStorySpellDefinition;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryPlayerState : public APlayerState
{
    GENERATED_BODY()

public:
    static constexpr int32 MaxCorruption = 100;
    static constexpr int32 ConduitCapacity = 16;
    static const FName PracticeExposureEvent;
    static const FName PracticeResistanceEvent;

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

    UFUNCTION(BlueprintPure, Category = "Character|Corruption")
    int32 GetCorruption() const { return Corruption; }

    UFUNCTION(BlueprintPure, Category = "Character|Corruption")
    float GetCorruptionSpellDamageMultiplier() const;

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Character|Corruption")
    bool ApplyCorruptionEvent(FName EventId);

    void RestoreCampaignCorruption(int32 SavedCorruption);

    const TArray<FWarlockStoryOwnedConduit>& GetConduits() const { return Conduits; }
    FGuid GetEquippedConduitId() const { return EquippedConduitId; }
    const UWarlockStoryConduitDefinition* FindConduitDefinition(FName DefinitionId) const;
    UWarlockStorySpellDefinition* GetEquippedConduitSpell() const;
    bool OwnsConduitDefinition(FName DefinitionId) const;

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Equipment")
    FGuid AddConduit(FName DefinitionId);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Equipment")
    bool EquipConduit(FGuid InstanceId);

    void RestoreCampaignEquipment(const TArray<FWarlockStoryOwnedConduit>& Items, FGuid Equipped);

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

    UPROPERTY(Replicated, Transient)
    int32 Corruption = 0;

    UPROPERTY(EditDefaultsOnly, Category = "Equipment")
    TArray<TSoftObjectPtr<UWarlockStoryConduitDefinition>> ConduitDefinitions;

    UPROPERTY(Replicated, Transient)
    TArray<FWarlockStoryOwnedConduit> Conduits;

    UPROPERTY(Replicated, Transient)
    FGuid EquippedConduitId;
};
