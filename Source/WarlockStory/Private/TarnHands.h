#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TarnHands.generated.h"

class UCameraComponent;
class UStaticMeshComponent;

// First-person, local cosmetic rig. Never drives aim, collision, mana, or spell timing.
UCLASS(Transient)
class UTarnHandRig final : public UActorComponent
{
    GENERATED_BODY()
public:
    UTarnHandRig();
    bool Mount(UCameraComponent& Camera);
    virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void Gather(bool bHeld) { bGathering = bHeld; }
    void CastGesture();
    void AdvancePreview(bool ChangeEntity);
    FString PreviewLabel() const;
    float MarkAmount() const { return Amount; }
    int32 Profile() const { return Bond; }
    bool HasMarkedLeather() const { return Marks!=nullptr; }

private:
    void Pose(double Side, int32 Offset, double Pull, double Push);
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Parts;
    void UpdateMarks();
    UPROPERTY(Transient)
    TObjectPtr<class UMaterialInstanceDynamic> Marks;
    int32 PreviewBond=0, PreviewLevel=0, Bond=0;
    float Amount=0.f;
    bool bSandbox=false;
    double Clock = 0.;
    double StepPhase = 0.;
    double Speed = 0.;
    double GatherAmount = 0.;
    double CastAge = 1.;
    double Windup = .12;
    bool bGathering = false;
};

namespace TarnHands
{
    void Install(AActor& Owner);
    void SetGathering(AActor& Owner, bool bHeld);
    void CastGesture(AActor& Owner);
}
