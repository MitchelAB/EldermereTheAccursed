#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WarlockStoryAncientEntity.h"
#include "TarnCasting.generated.h"

class APawn;
class UStaticMeshComponent;
class UWarlockStorySpellDefinition;

namespace TarnCasting
{
    bool Cast(AActor& Caster, EWarlockStoryMagicSchool School, FVector AimStart, FVector AimEnd, AActor* Hit, bool bLearned);
    bool CastBoneSpear(AActor& Caster, bool bLearned);
    bool CastVoidPulse(AActor& Caster);
    bool CastForceRepulsion(AActor& Caster);
}

// A pawn-local sandbox ledger. Never serialized into character or campaign state.
UCLASS(Transient)
class UTarnCastState : public UActorComponent
{
    GENERATED_BODY()
public:
    UTarnCastState();
    bool Pay(FName Id, float Mana, float Cooldown);
    bool CastArea(bool bPulse);
    void Launch(FVector Origin, FVector Direction, float Range, float Damage, float Speed, float Radius, bool bBone);
    virtual void TickComponent(float DeltaSeconds, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;
private:
    struct FShot
    {
        FVector Position;
        FVector Direction;
        float Remaining;
        float Damage;
        float Speed;
        float Radius;
        bool bBone;
        TWeakObjectPtr<UStaticMeshComponent> Shaft;
    };
    TMap<FName,double> Ready;
    TArray<FShot> Shots;
    UPROPERTY(Transient)
    TObjectPtr<UWarlockStorySpellDefinition> Pulse;
    UPROPERTY(Transient)
    TObjectPtr<UWarlockStorySpellDefinition> Repulsion;
    FVector PulseCenter = FVector::ZeroVector;
    float PulseAge = 0.f;
    TArray<TWeakObjectPtr<AActor>> PulseTargets;
    void AdvancePulse(APawn* Player, float Dt);
};
