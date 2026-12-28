#pragma once
#include "CoreMinimal.h"

struct FVillageCollapse
{
    explicit FVillageCollapse(AActor& Floor, const FVector& Impact);
    void Tick(float Time);
private:
    struct FShard
    {
        TWeakObjectPtr<USceneComponent> Mesh;
        FVector Origin, Drift;
        FRotator Spin;
        double Delay;
    };
    TArray<FShard> Shards;
};
