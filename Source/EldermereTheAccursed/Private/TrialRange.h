#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Arcana.h"
#include "TrialRange.generated.h"

class UNiagaraSystem;
class AStaticMeshActor;

UCLASS()
class APracticeUnit : public AActor
{
    GENERATED_BODY()
public:
    APracticeUnit();
    void Dress(bool Pet,bool Dummy);
    void Motion(float Dt,float Speed);
    UPROPERTY() TObjectPtr<class UCapsuleComponent> Hull;
    UPROPERTY() TObjectPtr<class USkeletalMeshComponent> Beast;
    UPROPERTY() TArray<TObjectPtr<class UAnimSequence>> Clips;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Pieces;
    float Life=0,MaxLife=0,Power=0,Recovery=0,Tell=0,Phase=0,Decay=0,Disrupted=0,Age=0;
    int32 Load=0,Clip=-1;
    bool bDummy=false,bRebel=false;
    float Repath=0;
    FVector Step=FVector::ZeroVector,Pull=FVector::ZeroVector;
    TWeakObjectPtr<AActor> Victim;
};

struct FShot
{
    int Id;
    FVector P,Dir;
    float Left;
    TWeakObjectPtr<AActor> Light;
};

UCLASS(Config=Game)
class ATrialRange : public AActor
{
    GENERATED_BODY()
public:
    ATrialRange();
    virtual void Tick(float Dt) override;
    void Open(AWalker& Player);
    UPROPERTY() TObjectPtr<class UDemoJourney> Story;
    void Select(int Bond);
    void ResetCourt();
    void Wave();
    void Dismiss();
    APracticeUnit* Unit(FVector Feet,int Load=0,bool Dummy=false);
    int Used() const;
    void CastSpell(int Id,FMark Target);
    void Strike(int Id,APracticeUnit& Target,float Amount);
    void Think(APracticeUnit& Unit,float Dt);
    void Burst(int Id,FVector At,FVector Direction=FVector::UpVector,bool Impact=true);
    void Volley(float Dt);
    void Verify(float Dt);
    void Profile(float Dt);
    int Proof=0;
    float Wait=0,Sample=0;
    TWeakObjectPtr<APracticeUnit> Subject,Pet;
    TArray<double> Frames;
    double LastFrame=0;
    bool bVerify=false,bMeasure=false;
    void PullObject(AActor& Target);
    void SetCorruption(float Level);
    bool CanRaise(FMark Mark) const;
    UPROPERTY(Config) TArray<FString> Tuning;
    UPROPERTY(Config) float High=70,BloodToll=6,Leech=.22f,Hunger=18,ServantBonus=1.25f,BeastLife=112,BeastPower=11,BoltSpeed=1380;
    UPROPERTY(Config) int32 Capacity=2;
    UPROPERTY() TObjectPtr<AWalker> Hero;
    UPROPERTY() TObjectPtr<UArcana> C;
    UPROPERTY() TArray<TObjectPtr<APracticeUnit>> Units;
    UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Stones;
    UPROPERTY() TArray<TObjectPtr<UNiagaraSystem>> Fx;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Cloth;
    TArray<FShot> Shots;
    int BondId=0,Deaths=0;
    bool bVale=false;
    FVector TrailStart;
    bool God=false,ShowBars=true,Numbers=false,Freeze=false;
    float Down=0;
    struct FNumber {FVector Point;float Damage;float Time;};
    TArray<FNumber> Hits;
};

namespace Starter
{
    enum { Bolt,Gravity,Soul,Raise,Lash,Lance,Drain,Pulse };
}
