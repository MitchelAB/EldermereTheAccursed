#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Motion02.generated.h"

class UPoseableMeshComponent;
class USkeletalMeshComponent;
class UDemoJourney;

// One transient layer per dressed actor. The underlying single-node locomotion and
// Arcana pose remain the base, including during blend-out and interrupted gestures.
UCLASS(Transient)
class UMotion02 : public UActorComponent
{
    GENERATED_BODY()
public:
    UMotion02();
    void SetUp(USkeletalMeshComponent* Source, UDemoJourney* Journey, FName Design);
    virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTick) override;
    UPROPERTY() TObjectPtr<UPoseableMeshComponent> Rig;
    TWeakObjectPtr<UPoseableMeshComponent> Gesture;
private:
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Driver;
    TWeakObjectPtr<UDemoJourney> Story;
    FName Role;
    TWeakObjectPtr<UObject> Clip;
    TArray<FTransform> Previous,Transition;
    float BlendTime=0;
    bool WasCasting=false;
};
