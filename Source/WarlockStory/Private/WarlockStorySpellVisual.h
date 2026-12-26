#pragma once

#include "GameFramework/Actor.h"
#include "WarlockStorySpellVisual.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
enum class EWarlockStoryMagicSchool : uint8;

UCLASS(NotPlaceable, Transient)
class AWarlockStorySpellVisual : public AActor
{
    GENERATED_BODY()

public:
    AWarlockStorySpellVisual();
    void Play(const FVector& Start, const FVector& End, FColor Color, bool bHit, float InAreaRadius,
        EWarlockStoryMagicSchool InEffectSchool, FName InImpactSystem);
    virtual void Tick(float DeltaSeconds) override;

private:
    void UpdateEffect();

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Flash;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Trail;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Impact;
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> FlashMaterial;
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> TrailMaterial;
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> ImpactMaterial;

    FVector Destination = FVector::ZeroVector;
    float Elapsed = 0.0f;
    float AreaRadius = 0.0f;
    bool bShowImpact = false;
    bool bPlayedImpact = false;
    EWarlockStoryMagicSchool EffectSchool{};
    FName ImpactSystem;
};
