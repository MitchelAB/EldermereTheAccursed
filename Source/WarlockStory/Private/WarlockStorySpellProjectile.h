#pragma once

#include "GameFramework/Actor.h"
#include "WarlockStorySpellProjectile.generated.h"

class UStaticMeshComponent;
class UWarlockStorySpellDefinition;

UCLASS()
class AWarlockStorySpellProjectile : public AActor
{
    GENERATED_BODY()

public:
    AWarlockStorySpellProjectile();
    void Launch(const UWarlockStorySpellDefinition& Definition);
    virtual void Tick(float DeltaSeconds) override;

protected:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    UFUNCTION()
    void RefreshAppearance();

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Body;

    UPROPERTY(ReplicatedUsing = RefreshAppearance)
    TObjectPtr<const UWarlockStorySpellDefinition> Spell;

    double RangeRemaining = 0.0;
};
