#pragma once

#include "GameFramework/Actor.h"
#include "WarlockStorySpellVisual.generated.h"

class UMaterialInstanceDynamic;
class UPointLightComponent;
class UNiagaraComponent;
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
    void PlayIntro(EWarlockStoryMagicSchool School, const FVector& Start, const FVector& End,
        FLinearColor Accent, bool bHit, AActor* Follow = nullptr);
    virtual void Tick(float DeltaSeconds) override;
    bool HasFlightLayer() const { return SchoolSprite != nullptr; }

private:
    void UpdateEffect();
    void UpdateIntro();
    void Stroke(const FVector& From, const FVector& To, double Diameter, bool bAccent);

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Strokes;
    UPROPERTY(Transient)
    TObjectPtr<UPointLightComponent> Spill;
    UPROPERTY(Transient)
    TObjectPtr<UNiagaraComponent> SchoolSprite;
    UPROPERTY(Transient)
    TObjectPtr<UNiagaraComponent> ContactSprite;
    TWeakObjectPtr<AActor> Anchor;
    int32 StrokeIndex = 0;
    bool bFollowing = false;
    float Duration = 0.0f;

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
