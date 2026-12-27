#pragma once

#include "Components/ActorComponent.h"
#include "Engine/NetSerialization.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStorySpellcastingComponent.generated.h"

class UWarlockStorySpellDefinition;
class UNiagaraSystem;
class UNiagaraComponent;
class AWarlockStoryArcanePhysicsProp;
class AWarlockStoryCharacter;
class AWarlockStorySpellProjectile;
class AWarlockStoryUndeadMinion;

UENUM(BlueprintType)
enum class EWarlockStorySpellHand : uint8
{
    Left,
    Right
};

UENUM(BlueprintType)
enum class EWarlockStorySpellSlot : uint8
{
    LeftHand,
    RightHand,
    AbilityOne,
    AbilityTwo,
    Count UMETA(Hidden)
};

UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class WARLOCKSTORY_API UWarlockStorySpellcastingComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UWarlockStorySpellcastingComponent();

    UFUNCTION(BlueprintPure, Category = "Spells")
    const UWarlockStorySpellDefinition* GetPrimarySpell() const { return GetSlotSpell(EWarlockStorySpellSlot::LeftHand); }

    UFUNCTION(BlueprintPure, Category = "Spells")
    float GetPrimaryCooldownRemaining() const;

    UFUNCTION(BlueprintCallable, Category = "Spells")
    void CastPrimary();

    UFUNCTION(BlueprintPure, Category = "Spells")
    bool IsCharging() const { return ChargeTimer.IsValid(); }

    UFUNCTION(BlueprintCallable, Category = "Spells")
    void CancelChargedCast();

    UFUNCTION(BlueprintPure, Category = "Spells")
    const UWarlockStorySpellDefinition* GetHandSpell(EWarlockStorySpellHand Hand) const;

    UFUNCTION(BlueprintPure, Category = "Spells")
    float GetHandCooldownRemaining(EWarlockStorySpellHand Hand) const;

    UFUNCTION(BlueprintCallable, Category = "Spells")
    void CastHand(EWarlockStorySpellHand Hand);

    void CastRightHand();

    UFUNCTION(BlueprintPure, Category = "Spells")
    const UWarlockStorySpellDefinition* GetSlotSpell(EWarlockStorySpellSlot Slot) const;

    UFUNCTION(BlueprintPure, Category = "Spells")
    float GetSlotCooldownRemaining(EWarlockStorySpellSlot Slot) const;

    UFUNCTION(BlueprintCallable, Category = "Spells")
    void CastSlot(EWarlockStorySpellSlot Slot);

    const TArray<TObjectPtr<UWarlockStorySpellDefinition>>& GetAvailableSpells() const { return AvailableSpells; }
    bool CanUseSpell(const UWarlockStorySpellDefinition* Spell) const;
    void GrantStagingSpells();
    bool CanReplaceEquipmentSpell() const;
    void SetEquipmentSpell(UWarlockStorySpellDefinition* Spell);
    void ResetPracticeCooldowns();
    void RequestEquipSpell(EWarlockStorySpellSlot Slot, int32 SpellIndex);
    float GetEmpowermentRemaining() const;
    const UWarlockStorySpellDefinition* GetEmpowerment() const { return Empowerment; }
    const AWarlockStoryArcanePhysicsProp* GetHeldProp() const { return HeldProp; }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    friend class AWarlockStorySpellProjectile;

    UFUNCTION(Server, Reliable)
    void ServerCastSlot(EWarlockStorySpellSlot Slot, FVector_NetQuantizeNormal Aim);

    UFUNCTION(Server, Reliable)
    void ServerEquipSpell(EWarlockStorySpellSlot Slot, UWarlockStorySpellDefinition* Spell);

    UFUNCTION(Server, Unreliable)
    void ServerUpdateHoldAim(FVector_NetQuantizeNormal Aim);

    UFUNCTION()
    void OnRep_HeldProp();

    UFUNCTION(NetMulticast, Unreliable)
    void MulticastCastEffect(FVector_NetQuantize Start, FVector_NetQuantize End, FColor Color, bool bHit,
        float AreaRadius, EWarlockStoryMagicSchool EffectSchool, FName ImpactSystem = NAME_None);

    UFUNCTION(NetMulticast, Unreliable)
    void MulticastProjectileImpact(FVector_NetQuantize Position, FVector_NetQuantizeNormal Direction,
        EWarlockStoryMagicSchool EffectSchool);

    bool TryLaunchProjectile(AWarlockStoryCharacter& Caster, const UWarlockStorySpellDefinition& Spell,
        const FVector& Start, const FVector& Direction);

    FTimerHandle ChargeTimer;
    void CompleteCharge();
    void TryCastOnAuthority(EWarlockStorySpellSlot Slot, FVector Aim, bool bChargeComplete = false);
    bool TryPull(AWarlockStoryCharacter& Caster, const UWarlockStorySpellDefinition& Spell, const FHitResult& Hit);
    void EquipOnAuthority(EWarlockStorySpellSlot Slot, UWarlockStorySpellDefinition* Spell);
    double GetServerTime() const;
    void ClearPracticeHold(const FVector& LaunchVelocity);
    bool TrySummon(AWarlockStoryCharacter& Caster, const UWarlockStorySpellDefinition& Spell, const FVector& Aim,
        FVector& SpawnPosition);

    TArray<TWeakObjectPtr<AWarlockStoryUndeadMinion>> ActiveSummons;
    void ApplySpellEffect(AWarlockStoryCharacter& Caster, const UWarlockStorySpellDefinition& Spell,
        AActor* Target, const FVector& Origin, const FHitResult* PointHit = nullptr);
    void ApplyAreaEffect(AWarlockStoryCharacter& Caster, const UWarlockStorySpellDefinition& Spell, const FVector& Origin);
    void ClearEmpowerment();

    UFUNCTION()
    void OnRep_Empowerment();

    UPROPERTY(ReplicatedUsing = OnRep_Empowerment)
    TObjectPtr<const UWarlockStorySpellDefinition> Empowerment;

    UPROPERTY(Replicated)
    double EmpowermentEndsAt = 0.0;

    UPROPERTY(Transient)
    TObjectPtr<UNiagaraComponent> EmpowermentEffect;

    FTimerHandle EmpowermentTimer;

    void BeginEmpowerment(const UWarlockStorySpellDefinition& Spell);
    void PreloadSpellPresentation(const UWarlockStorySpellDefinition& Spell);

    UPROPERTY(ReplicatedUsing = OnRep_HeldProp)
    TObjectPtr<AWarlockStoryArcanePhysicsProp> HeldProp;

    EWarlockStorySpellSlot HeldSlot = EWarlockStorySpellSlot::Count;
    FVector HoldAim = FVector::ForwardVector;
    double NextHoldAimUpdate = 0.0;

    UPROPERTY(EditDefaultsOnly, Category = "Spells", meta = (DisplayName = "Left Hand Spell"))
    TSoftObjectPtr<UWarlockStorySpellDefinition> PrimarySpellDefinition;

    UPROPERTY(EditDefaultsOnly, Category = "Spells", meta = (DisplayName = "Right Hand Spell"))
    TSoftObjectPtr<UWarlockStorySpellDefinition> RightHandSpellDefinition;

    UPROPERTY(EditDefaultsOnly, Category = "Spells")
    TSoftObjectPtr<UWarlockStorySpellDefinition> AbilityOneDefinition;

    UPROPERTY(EditDefaultsOnly, Category = "Spells")
    TSoftObjectPtr<UWarlockStorySpellDefinition> AbilityTwoDefinition;

    UPROPERTY(EditDefaultsOnly, Category = "Spells")
    TSoftObjectPtr<UWarlockStorySpellDefinition> PracticeAbilityTwoDefinition;

    UPROPERTY(EditDefaultsOnly, Category = "Spells")
    TArray<TSoftObjectPtr<UWarlockStorySpellDefinition>> AdditionalSpellDefinitions;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UWarlockStorySpellDefinition>> AvailableSpells;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UNiagaraSystem>> PreloadedImpacts;

    UPROPERTY(Replicated, Transient)
    TArray<TObjectPtr<UWarlockStorySpellDefinition>> SlotSpells;

    UFUNCTION()
    void OnRep_EquipmentSpell(UWarlockStorySpellDefinition* Previous);

    UPROPERTY(ReplicatedUsing = OnRep_EquipmentSpell, Transient)
    TObjectPtr<UWarlockStorySpellDefinition> EquipmentSpell;

    UPROPERTY(Replicated)
    TArray<double> SlotCooldownEndsAt;
};
