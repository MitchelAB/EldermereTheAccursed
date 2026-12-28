#pragma once

#include "CoreMinimal.h"
#include "Components/MeshComponent.h"
#include "BloodFlow.generated.h"

class UDemoJourney;
class UMotion02;
struct FBloodBuffer;

namespace BloodFlow
{
    void Tick(UDemoJourney& J,float Dt);
    void Reset(UDemoJourney& J);
}

// A single transient renderer per active world, attached to the Farmer only for bounds.
UCLASS(Transient)
class UBloodFlowComponent final : public UMeshComponent
{
    GENERATED_BODY()
public:
    UBloodFlowComponent();
    virtual int32 GetNumMaterials() const override {return 4;}
    virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
    virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;
    virtual void TickComponent(float Dt,ELevelTick TickType,FActorComponentTickFunction* ThisTick) override;
    void Prepare(UDemoJourney& Journey,UMaterialInterface* Material);
    void Relax();
private:
    TSharedPtr<FBloodBuffer,ESPMode::ThreadSafe> Buffer;
    TWeakObjectPtr<UDemoJourney> Story;
    TWeakObjectPtr<UMotion02> Motion;
    TWeakObjectPtr<AActor> LastTarget;
    TWeakObjectPtr<USkeletalMeshComponent> Flinching;
    FRotator RestPose=FRotator::ZeroRotator;
    FVector Origin=FVector::ZeroVector;
    float Age=0,Strength=0,Radius=1600;
    bool Reduced=false;
};
