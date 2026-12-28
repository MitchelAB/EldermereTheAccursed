#pragma once
#include "Components/ActorComponent.h"
#include "HighlandMagicComponent.generated.h"

class UAudioComponent;
class UNiagaraComponent;
class UNiagaraSystem;
class UPointLightComponent;

// Local art viewer with an opt-in standalone encounter. Never used for campaign grants or simulation.
UCLASS(Transient)
class UHighlandMagicComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UHighlandMagicComponent();
    static bool Enabled(const UWorld* World);
    virtual void BeginPlay() override;
    virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn) override;
    void Step(int32 Delta);
    void Fire();
    void Hold();
    void Release();
    int32 GetIndex() const { return Index; }
    bool IsShowing() const { return Mode!=EView::Idle && Sprite && Active; }
    bool IsImpact() const { return Mode==EView::Impact; }
    bool HasServant() const { return Servant != nullptr; }
    void Dismiss();
    FString Label() const;
    bool Adventure() const { return bTrail; }
    bool Learned() const { return bLearned; }
    int32 GetStrikes() const { return Strikes; }
    bool Complete() const;
    void ReadBook();
    void Spear();
    FString Objective() const;
    void TookHit(FVector Source);
    void LandedHit(bool bKilled);
    void CastNotice(const FString& Text,float Duration=1.f);
    FString Notice() const;
    float DamageFlash() const;
    float HitFlash() const;
    bool KillingBlow() const { return bKill; }
    FVector DamageSource() const { return HitSource; }
private:
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Wind;
    UPROPERTY(Transient) TObjectPtr<UAudioComponent> Shore;
    float AmbienceDelay = 0.f;
    void UpdateAmbience();
    void CheckLakeDepth();
    TOptional<FVector> LastDryGround;
    bool bLakeDemo = false;
    FString CastHint;
    double NoticeUntil=0., HurtAt=-1., HitAt=-1.;
    FVector HitSource=FVector::ZeroVector;
    bool bKill=false;
    bool bTrail=false, bLearned=false, bRainArch=false;
    int32 Strikes=0;
    double NextAttack=0., NextSpawn=0.;
    TArray<TWeakObjectPtr<class AWarlockStoryTestEnemy>> Patrol;
    AActor* UpdateTrail(APlayerController& PC);
    enum class EView : uint8 { Idle, Held, Flying, Impact };
    EView Mode=EView::Idle;
    UPROPERTY(Transient) TObjectPtr<UNiagaraComponent> Sprite;
    UPROPERTY(Transient) TObjectPtr<UPointLightComponent> Glow;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Servant;
    float ServantAge=0;
    bool SummonGround(FVector& Point) const;
    UPROPERTY(Transient) TArray<TObjectPtr<UNiagaraSystem>> Effects;
    int32 Index=0;
    float Age=0, Flight=0;
    bool Active=false;
    FVector Start=FVector::ZeroVector, End=FVector::ZeroVector;
    void Show(EView Next);
    void Place(FVector Position,float Size);
};
