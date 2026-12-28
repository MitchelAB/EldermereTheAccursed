#pragma once
#include "CoreMinimal.h"

// Local presentation only. Sequencer owns the actors and the encounter clock.
struct FVillagePerformance
{
    bool Bind(AActor& Actor, bool bAttacker);
    void Pose(AActor& Actor, double Dt, double SceneTime = -1.);
private:
    TArray<TWeakObjectPtr<class UStaticMeshComponent>> Parts;
    TWeakObjectPtr<class UStaticMeshComponent> Dagger;
    TWeakObjectPtr<class UStaticMeshComponent> RainHood;
    FVector Previous = FVector::ZeroVector;
    FRotator Gaze = FRotator::ZeroRotator;
    double Phase = 0., Weight = 0., Clock = 0., SideA = 1.;
    bool bThreat = false;
};
