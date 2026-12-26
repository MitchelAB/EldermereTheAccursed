#pragma once

#include "GameFramework/Actor.h"
#include "WarlockStoryInteractable.h"
#include "WarlockStoryCorruptionTrial.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryCorruptionTrial : public AActor, public IWarlockStoryInteractable
{
    GENERATED_BODY()

public:
    AWarlockStoryCorruptionTrial();

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(APawn* InstigatorPawn) override;

private:
    UPROPERTY(VisibleAnywhere, Category = "Practice")
    TObjectPtr<UStaticMeshComponent> DisplayMesh;

    UPROPERTY(VisibleAnywhere, Category = "Practice")
    TObjectPtr<UBoxComponent> InteractionTarget;

    UPROPERTY(VisibleAnywhere, Category = "Practice")
    TObjectPtr<UTextRenderComponent> Sign;

    UPROPERTY(EditInstanceOnly, Category = "Practice")
    bool bResistance = false;
};
