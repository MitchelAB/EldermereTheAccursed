#pragma once

#include "Engine/StaticMeshActor.h"
#include "Engine/NetSerialization.h"
#include "WarlockStoryArcanePhysicsProp.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryArcanePhysicsProp : public AStaticMeshActor
{
    GENERATED_BODY()

public:
    AWarlockStoryArcanePhysicsProp();
    virtual void Reset() override;
    void ApplyPracticePush(const FVector& VelocityChange);
    bool BeginPracticeHold(AActor& Caster);
    void ConfirmPracticeHold(const AActor& Caster);
    bool IsHeldBy(const AActor& Caster) const;
    void MovePracticeHold(const AActor& Caster, const FVector& Destination);
    void EndPracticeHold(const AActor& Caster, const FVector& LaunchVelocity);

protected:
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    void SetPracticeHoldVisual(bool bActive);

    UFUNCTION()
    void OnRep_PracticeHoldVisual();

    UFUNCTION(NetMulticast, Unreliable)
    void MulticastPracticeBurst(bool bThrow, FVector_NetQuantizeNormal Direction);

    UPROPERTY(ReplicatedUsing = OnRep_PracticeHoldVisual)
    bool bPracticeHoldVisual = false;

    UPROPERTY(Transient)
    TObjectPtr<UNiagaraComponent> HoldEffect;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UNiagaraSystem>> PreloadedEffects;

    FTransform StartTransform;
    TWeakObjectPtr<AActor> Holder;
};
