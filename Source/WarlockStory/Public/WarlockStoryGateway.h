#pragma once

#include "GameFramework/Actor.h"
#include "WarlockStoryInteractable.h"
#include "WarlockStoryGateway.generated.h"

class APawn;
class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryGateway : public AActor, public IWarlockStoryInteractable
{
    GENERATED_BODY()

public:
    AWarlockStoryGateway();

    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(APawn* InstigatorPawn) override;

    FName GetGatewayId() const { return GatewayId; }

protected:
    virtual void BeginPlay() override;

private:
    FName GetEligibleEntity(const APawn& Pawn) const;
    void CompleteTravel(TWeakObjectPtr<APawn> Traveler, FName EntityId);

    UFUNCTION(NetMulticast, Unreliable)
    void MulticastGatewayEffect(FName EntityId, bool bArrival, FVector_NetQuantize Position);

    UPROPERTY(VisibleAnywhere, Category = "Gateway")
    TObjectPtr<UStaticMeshComponent> Stonework;

    UPROPERTY(VisibleAnywhere, Category = "Gateway")
    TObjectPtr<UBoxComponent> InteractionTarget;

    UPROPERTY(EditInstanceOnly, Category = "Gateway")
    FName GatewayId;

    UPROPERTY(EditInstanceOnly, Category = "Gateway")
    FName DestinationId;

    UPROPERTY(EditInstanceOnly, Category = "Gateway")
    FName RequiredStoryGate;

    TSet<TWeakObjectPtr<APawn>> PendingTravelers;
};
