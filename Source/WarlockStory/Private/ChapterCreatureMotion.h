#pragma once
#include "Components/PoseableMeshComponent.h"
#include "ChapterCreatureMotion.generated.h"

// All animation is cosmetic. Damage and pursuit remain on the enemy.
UCLASS(Transient)
class UChapterCreatureMotion final : public UPoseableMeshComponent
{
    GENERATED_BODY()
public:
    static bool Install(class AWarlockStoryTestEnemy& Owner, UStaticMeshComponent& Proxy);
    virtual void TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Tick) override;
    void Recoil(double Side) { HitAge=0.; HitSide=Side; }
    void Strike(bool bDelayed) { StrikeAge=0.; bWindup=bDelayed; }
private:
    double GroundOffset(int32 Index,const FVector& Foot,double Dt,bool Sample);
    double FloorTarget[8]{},FloorOffset[8]{};
    double FloorTimer=0.;
    bool bSpider=false,bRam=false,bWindup=false;
    TMap<FName,FTransform> Rest;
    FVector Last=FVector::ZeroVector;
    double HitAge=1.,HitSide=0.;
    double Phase=0.,Stride=0.,Age=0.,StrikeAge=10.,Fall=0.;
};
