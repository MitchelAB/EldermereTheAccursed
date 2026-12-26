#include "WarlockStorySpellVisual.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "WarlockStoryNiagaraFx.h"

namespace
{
    constexpr float TravelTime = 0.12f;
    constexpr float ImpactTime = 0.30f;

    void SetEffect(UStaticMeshComponent& Mesh, UMaterialInstanceDynamic& Material, float Opacity)
    {
        Mesh.SetVisibility(Opacity > 0.0f);
        Material.SetScalarParameterValue(TEXT("Opacity"), Opacity);
    }
}

AWarlockStorySpellVisual::AWarlockStorySpellVisual()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("EffectOrigin"));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    const auto CreateEffect = [this](const TCHAR* Name)
    {
        auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Mesh->SetupAttachment(RootComponent);
        Mesh->SetStaticMesh(Shape.Object);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        Mesh->SetVisibility(false);
        return Mesh;
    };
    Flash = CreateEffect(TEXT("CastFlash"));
    Trail = CreateEffect(TEXT("FlightTrail"));
    Impact = CreateEffect(TEXT("ImpactPulse"));
}

void AWarlockStorySpellVisual::Play(const FVector& Start, const FVector& End, FColor Color, bool bHit, float InAreaRadius,
    EWarlockStoryMagicSchool InEffectSchool, FName InImpactSystem)
{
    static const TSoftObjectPtr<UMaterialInterface> MaterialAsset(
        FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/Effects/M_FixtureSpellEffect.M_FixtureSpellEffect")));
    UMaterialInterface* Material = MaterialAsset.LoadSynchronous();
    if (!Material)
    {
        Destroy();
        return;
    }

    const FLinearColor Tint = FLinearColor(Color) * 3.0f;
    const auto CreateMaterial = [Material, Tint](UStaticMeshComponent& Mesh)
    {
        UMaterialInstanceDynamic* Instance = Mesh.CreateDynamicMaterialInstance(0, Material);
        Instance->SetVectorParameterValue(TEXT("EffectColor"), Tint);
        return Instance;
    };
    FlashMaterial = CreateMaterial(*Flash);
    TrailMaterial = CreateMaterial(*Trail);
    ImpactMaterial = CreateMaterial(*Impact);
    SetActorLocation(Start);
    Destination = End;
    bShowImpact = bHit;
    AreaRadius = InAreaRadius;
    EffectSchool = InEffectSchool;
    ImpactSystem = InImpactSystem;
    Impact->SetWorldLocation(End);
    SetLifeSpan(bHit ? TravelTime + ImpactTime : TravelTime);
    SetActorTickEnabled(true);
    UpdateEffect();
}

void AWarlockStorySpellVisual::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Elapsed += DeltaSeconds;
    UpdateEffect();
}

void AWarlockStorySpellVisual::UpdateEffect()
{
    const float Flight = FMath::Clamp(Elapsed / TravelTime, 0.0f, 1.0f);
    Flash->SetRelativeScale3D(FVector(FMath::Lerp(0.12f, 0.30f, Flight)));
    SetEffect(*Flash, *FlashMaterial, 0.8f * (1.0f - Flight));

    const FVector Start = GetActorLocation();
    if (bShowImpact && Flight >= 1.0f && !bPlayedImpact)
    {
        bPlayedImpact = true;
        if (!ImpactSystem.IsNone())
        {
            WarlockStoryNiagaraFx::Play(*this, *ImpactSystem.ToString(), Destination, FRotator::ZeroRotator,
                AreaRadius > 0.0f ? FMath::Clamp(AreaRadius / 170.0f, 1.0f, 2.6f) : 1.0f);
        }
        else
        {
            WarlockStoryNiagaraFx::PlaySpellImpact(*this, EffectSchool, Destination,
                (Destination - Start).GetSafeNormal(), AreaRadius);
        }
    }
    const FVector Head = FMath::Lerp(Start, Destination, Flight);
    const FVector Tail = FMath::Lerp(Start, Destination, FMath::Max(Flight - 0.18f, 0.0f));
    Trail->SetWorldLocationAndRotation((Head + Tail) * 0.5, (Destination - Start).Rotation());
    Trail->SetRelativeScale3D(FVector(FVector::Distance(Head, Tail) / 100.0, 0.075, 0.075));
    SetEffect(*Trail, *TrailMaterial, Flight < 1.0f ? 0.85f : 0.0f);

    const float Pulse = FMath::Clamp((Elapsed - TravelTime) / ImpactTime, 0.0f, 1.0f);
    const bool bArea = AreaRadius > 0.0f;
    const float ImpactScale = bArea ? FMath::Lerp(0.15f, AreaRadius / 50.0f, Pulse) : FMath::Lerp(0.15f, 0.55f, Pulse);
    Impact->SetRelativeScale3D(FVector(ImpactScale));
    const float ImpactOpacity = bArea ? 0.28f : 0.85f;
    SetEffect(*Impact, *ImpactMaterial, bShowImpact && Flight >= 1.0f ? ImpactOpacity * (1.0f - Pulse) : 0.0f);
}
