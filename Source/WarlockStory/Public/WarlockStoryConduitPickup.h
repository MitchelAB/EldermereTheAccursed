#pragma once

#include "GameFramework/Actor.h"
#include "WarlockStoryInteractable.h"
#include "WarlockStoryConduitPickup.generated.h"

class UWarlockStoryConduitDefinition;
class UStaticMeshComponent;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryConduitPickup : public AActor, public IWarlockStoryInteractable
{
    GENERATED_BODY()

public:
    AWarlockStoryConduitPickup();

    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(APawn* InstigatorPawn) override;

private:
    UPROPERTY(VisibleAnywhere, Category = "Conduit")
    TObjectPtr<UStaticMeshComponent> DisplayMesh;

    UPROPERTY(EditInstanceOnly, Category = "Conduit")
    TObjectPtr<UWarlockStoryConduitDefinition> Definition;
};
