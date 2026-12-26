#pragma once

#include "GameFramework/Actor.h"
#include "WarlockStoryInteractable.h"
#include "WarlockStoryTargetDummy.generated.h"

class UTextRenderComponent;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryTargetDummy : public AActor, public IWarlockStoryInteractable
{
    GENERATED_BODY()

public:
    AWarlockStoryTargetDummy();

    UFUNCTION(BlueprintPure, Category = "Target Fixture")
    float GetHealth() const { return Health; }

    UFUNCTION(BlueprintPure, Category = "Target Fixture")
    float GetMaxHealth() const { return MaxHealth; }

    virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual FText GetInteractionPrompt_Implementation() const override;
    virtual void Interact_Implementation(APawn* InstigatorPawn) override;

protected:
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    UFUNCTION()
    void UpdateSign();

    UPROPERTY(VisibleAnywhere, Category = "Target Fixture")
    TObjectPtr<UTextRenderComponent> Sign;

    UPROPERTY(EditInstanceOnly, Category = "Target Fixture", meta = (ClampMin = "1"))
    float MaxHealth = 200.0f;

    UPROPERTY(EditInstanceOnly, Category = "Target Fixture")
    FVector PatrolOffset = FVector::ZeroVector;

    UPROPERTY(EditInstanceOnly, Category = "Target Fixture", meta = (ClampMin = "0.1", Units = "s"))
    float PatrolPeriod = 4.0f;

    FVector PatrolOrigin = FVector::ZeroVector;

    UPROPERTY(ReplicatedUsing = UpdateSign)
    float Health = 200.0f;
};
