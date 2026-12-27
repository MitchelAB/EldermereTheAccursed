#pragma once

#include "GameFramework/Actor.h"
#include "WarlockStoryInteractable.h"
#include "WarlockStoryTutorialCheckpoint.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UWarlockStoryEnemyDefinition;
class AWarlockStoryCampaignController;
class AWarlockStoryCharacter;
class AWarlockStoryTestEnemy;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryTutorialCheckpoint : public AActor, public IWarlockStoryInteractable
{
    GENERATED_BODY()

public:
    AWarlockStoryTutorialCheckpoint();

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(APawn* InstigatorPawn) override;

private:
    void UseEncounter(AWarlockStoryCampaignController& Campaign, AWarlockStoryCharacter& Player);

    UPROPERTY(VisibleAnywhere, Category = "Tutorial")
    TObjectPtr<UBoxComponent> FocusTarget;

    UPROPERTY(VisibleAnywhere, Category = "Tutorial")
    TObjectPtr<UStaticMeshComponent> DisplayMesh;

    UPROPERTY(VisibleAnywhere, Category = "Tutorial")
    TObjectPtr<UTextRenderComponent> Sign;

    UPROPERTY(EditInstanceOnly, Category = "Tutorial")
    bool bExitCheckpoint = false;

    UPROPERTY(EditInstanceOnly, Category = "Practice Encounter")
    TObjectPtr<UWarlockStoryEnemyDefinition> EncounterDefinition;

    UPROPERTY(EditInstanceOnly, Category = "Practice Encounter", meta = (MakeEditWidget = true))
    FVector EncounterSpawnOffset = FVector(320, 130, 94);

    TWeakObjectPtr<AWarlockStoryTestEnemy> ActiveEnemy;
};
