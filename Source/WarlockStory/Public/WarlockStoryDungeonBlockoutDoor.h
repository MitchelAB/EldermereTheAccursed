#pragma once

#include "GameFramework/Actor.h"
#include "WarlockStoryInteractable.h"
#include "WarlockStoryDungeonBlockoutDoor.generated.h"

class UBoxComponent;
class UMaterialInterface;
class UStaticMeshComponent;
class AWarlockStoryArcanePhysicsProp;
class AWarlockStoryPlayerState;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryDungeonBlockoutDoor : public AActor, public IWarlockStoryInteractable
{
    GENERATED_BODY()

public:
    AWarlockStoryDungeonBlockoutDoor();
    bool IsPassageOpen() const;
    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(APawn* InstigatorPawn) override;

protected:
    virtual void BeginPlay() override;

private:
    bool CanResolveLesson(const APawn& Pawn, const AWarlockStoryPlayerState& State, FText& Help) const;

    UPROPERTY(VisibleAnywhere, Category = "Dungeon Blockout")
    TObjectPtr<UBoxComponent> Barrier;

    UPROPERTY(VisibleAnywhere, Category = "Dungeon Blockout")
    TObjectPtr<UStaticMeshComponent> Display;

    UPROPERTY(VisibleAnywhere, Category = "Dungeon Blockout")
    TObjectPtr<UBoxComponent> BridgeSurface;

    UPROPERTY(VisibleAnywhere, Category = "Dungeon Blockout")
    TObjectPtr<UStaticMeshComponent> BridgeDisplay;

    UPROPERTY(EditInstanceOnly, Category = "Dungeon Blockout")
    FName RequiredPracticeGate;

    UPROPERTY(EditInstanceOnly, Category = "Dungeon Blockout")
    bool bUseEntityMechanism = false;

    UPROPERTY(EditInstanceOnly, Category = "Dungeon Blockout")
    TObjectPtr<AWarlockStoryArcanePhysicsProp> LessonStone;

    UPROPERTY(EditInstanceOnly, Category = "Dungeon Blockout")
    TObjectPtr<UMaterialInterface> BloodBridgeMaterial;

    FVector StoneRestPosition = FVector::ZeroVector;
};
