#pragma once

#include "Components/ActorComponent.h"
#include "WarlockStoryResourcesComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FWarlockStoryHealthDepleted);

UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class WARLOCKSTORY_API UWarlockStoryResourcesComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UWarlockStoryResourcesComponent();

    UFUNCTION(BlueprintPure, Category = "Resources")
    float GetHealth() const { return Health; }

    UFUNCTION(BlueprintPure, Category = "Resources")
    float GetMaxHealth() const { return MaxHealth; }

    UFUNCTION(BlueprintPure, Category = "Resources")
    float GetMana() const { return Mana; }

    UFUNCTION(BlueprintPure, Category = "Resources")
    float GetMaxMana() const { return MaxMana; }

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Resources")
    float RemoveHealth(float Amount);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Resources")
    void RestoreHealth(float Amount);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Resources")
    bool TrySpendMana(float Amount);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Resources")
    void RestoreMana(float Amount);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Resources|Combat")
    void NotifyCombatActivity();

    void ResetCombatManaRecovery();

    FWarlockStoryHealthDepleted OnHealthDepleted;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    void RegenerateCombatMana();

    UPROPERTY(EditDefaultsOnly, Category = "Resources", meta = (ClampMin = "1"))
    float MaxHealth = 100.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Resources", meta = (ClampMin = "1"))
    float MaxMana = 100.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Resources|Combat", meta = (ClampMin = "0"))
    float CombatManaPerSecond = 5.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Resources|Combat", meta = (ClampMin = "0.25", Units = "s"))
    float CombatSecondsAfterHit = 8.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Resources|Combat", meta = (ClampMin = "0", Units = "s"))
    float ManaRecoveryDelay = 2.0f;

    FTimerHandle CombatManaTimer;
    double CombatEndsAt = 0.0;
    double ManaStartsAt = 0.0;
    double LastManaUpdate = 0.0;

    UPROPERTY(Replicated)
    float Health = 0.0f;

    UPROPERTY(Replicated)
    float Mana = 0.0f;
};
