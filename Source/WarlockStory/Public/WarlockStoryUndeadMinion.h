#pragma once

#include "GameFramework/Character.h"
#include "WarlockStoryUndeadMinion.generated.h"

class AWarlockStoryTestEnemy;
class AWarlockStoryCharacter;
class UTextRenderComponent;
class UWarlockStorySpellDefinition;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryUndeadMinion : public ACharacter
{
    GENERATED_BODY()

public:
    AWarlockStoryUndeadMinion();
    void InitializeSummon(AWarlockStoryCharacter& Caster, const UWarlockStorySpellDefinition& Spell);
    const AWarlockStoryCharacter* GetSummoner() const { return Summoner; }
    float GetHealth() const { return Health; }
    float GetMaxHealth() const { return MaxHealth; }
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;

protected:
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    AWarlockStoryTestEnemy* FindEnemy(const FVector& CasterPosition) const;

    UFUNCTION()
    void RefreshHealthLabel();

    UFUNCTION()
    void RefreshAppearance();

    UPROPERTY(ReplicatedUsing = RefreshAppearance)
    bool bBloodAppearance = false;

    UPROPERTY(VisibleAnywhere, Category = "Summon")
    TObjectPtr<UStaticMeshComponent> AuthoredBody;

    UPROPERTY(VisibleAnywhere, Category = "Summon")
    TObjectPtr<UTextRenderComponent> Sign;

    UPROPERTY(ReplicatedUsing = RefreshHealthLabel)
    float Health = 0.0f;

    UPROPERTY(ReplicatedUsing = RefreshHealthLabel)
    float MaxHealth = 0.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Summon", meta = (ClampMin = "1.0"))
    float BaseHealth = 72.0f;

    UPROPERTY(Transient)
    TObjectPtr<const UWarlockStorySpellDefinition> SummoningSpell;

    // AI possession owns the pawn at the engine level. The summoner is separate gameplay state.
    UPROPERTY(Replicated)
    TObjectPtr<AWarlockStoryCharacter> Summoner;

    UPROPERTY(EditDefaultsOnly, Category = "Summon")
    float FollowDistance = 180.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Summon")
    float OwnerLeash = 650.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Summon")
    float DetectionRange = 520.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Summon")
    float AttackRange = 122.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Summon")
    float AttackDamage = 14.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Summon")
    float AttackInterval = 0.8f;

    TArray<FVector> Trail;
    TWeakObjectPtr<AActor> PreviousGoal;
    double NextAttack = 0.0;
    float AttackDamageMultiplier = 1.0f;
};
