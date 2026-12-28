#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "HighlandServant.generated.h"

class AActor;

// The cosmetic torso owns its limbs and stance. Nothing is replicated or saved.
UCLASS(Transient)
class UHighlandWalkerBody final : public UStaticMeshComponent
{
    GENERATED_BODY()
public:
    UHighlandWalkerBody();
    virtual void TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* Fn) override;
    virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Parts;
    FVector Ground = FVector::ZeroVector;
    FVector Soles[2] = {};
    FVector LiftOff = FVector::ZeroVector;
    FVector Landing = FVector::ZeroVector;
    bool bGuard = false;
    double GroundDepth = 72.;
    double HitAge = 1., HitSide = 0., FallAge = 0.;
    double SideA = -1.;
    double Facing = 0.;
    double Swing = 0.;
    double Period = .3;
    int32 Leg = 0;
    FVector StrikePoint = FVector::ZeroVector;
    double StrikeAge = 2.;
    int32 StrikeArm = 0;
};

namespace HighlandServant
{
    bool BindDungeonBody(AActor& Owner, bool bGuard=false);
    // Cosmetic only. The viewer tracks the component and dismisses it with DestroyComponent().
    UStaticMeshComponent* Raise(AActor& Owner, FVector Ground);
    // World-space contact cue for a confirmed hit. Never resolves damage or chooses targets.
    void Strike(UStaticMeshComponent& Body, FVector Target);
    void Animate(UStaticMeshComponent& Body, AActor& Owner, float Age, float Dt, AActor* Enemy = nullptr);
}
