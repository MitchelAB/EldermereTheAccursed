#pragma once

#include "GameFramework/Actor.h"
#include "WarlockStoryInteractable.h"
#include "WarlockStoryResourceStation.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

UENUM(BlueprintType)
enum class EWarlockStoryResourceStationMode : uint8
{
    Drain,
    Refill
};

UCLASS()
class WARLOCKSTORY_API AWarlockStoryResourceStation : public AActor, public IWarlockStoryInteractable
{
    GENERATED_BODY()

public:
    AWarlockStoryResourceStation();

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(APawn* InstigatorPawn) override;

private:
    UPROPERTY(VisibleAnywhere, Category = "Station")
    TObjectPtr<UStaticMeshComponent> Mesh;

    UPROPERTY(VisibleAnywhere, Category = "Station")
    TObjectPtr<UTextRenderComponent> Sign;

    UPROPERTY(EditAnywhere, Category = "Station")
    EWarlockStoryResourceStationMode Mode = EWarlockStoryResourceStationMode::Drain;

    UPROPERTY(EditAnywhere, Category = "Station", meta = (ClampMin = "0", EditCondition = "Mode == EWarlockStoryResourceStationMode::Drain"))
    float HealthDamage = 25.0f;

    UPROPERTY(EditAnywhere, Category = "Station", meta = (ClampMin = "0", EditCondition = "Mode == EWarlockStoryResourceStationMode::Drain"))
    float ManaCost = 20.0f;
};
