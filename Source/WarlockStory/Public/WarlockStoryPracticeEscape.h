#pragma once

#include "GameFramework/Actor.h"
#include "WarlockStoryPracticeEscape.generated.h"

class APawn;
class UBoxComponent;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryPracticeEscape : public AActor
{
    GENERATED_BODY()

public:
    AWarlockStoryPracticeEscape();

protected:
    virtual void BeginPlay() override;

private:
    UFUNCTION()
    void OnThresholdEntered(UPrimitiveComponent* Threshold, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
        int32 OtherBodyIndex, bool bFromSweep, const FHitResult& Hit);

    UPROPERTY(VisibleAnywhere, Category = "Practice Escape")
    TObjectPtr<UBoxComponent> Entrance;

    UPROPERTY(VisibleAnywhere, Category = "Practice Escape")
    TObjectPtr<UBoxComponent> Passage;

    UPROPERTY(VisibleAnywhere, Category = "Practice Escape")
    TObjectPtr<UBoxComponent> Exit;

    TWeakObjectPtr<APawn> EnteredPawn;
    bool bPassedMiddle = false;
};
