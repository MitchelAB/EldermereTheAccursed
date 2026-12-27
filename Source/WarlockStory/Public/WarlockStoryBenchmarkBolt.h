#pragma once

#include "GameFramework/Actor.h"
#include "WarlockStoryBenchmarkBolt.generated.h"

class UNiagaraComponent;

// Presentation-only travelling sample. It has no collision or spell gameplay.
UCLASS()
class WARLOCKSTORY_API AWarlockStoryBenchmarkBolt : public AActor
{
    GENERATED_BODY()

public:
    AWarlockStoryBenchmarkBolt();
    virtual void Tick(float DeltaSeconds) override;

    // Review samples are visual only, in the standalone benchmark.
    bool SelectSample(int32 Index);
    static constexpr int32 SampleCount = 19;
    FString SampleName() const;
    bool IsReviewing() const { return SampleIndex != INDEX_NONE; }

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, Category = "Benchmark")
    TObjectPtr<UNiagaraComponent> Presentation;

    UPROPERTY(EditInstanceOnly, Category = "Benchmark")
    FVector Travel = FVector(190, 230, 10);

    int32 SampleIndex = INDEX_NONE;
    FVector Start;
    float Age = 0.0f;
};
