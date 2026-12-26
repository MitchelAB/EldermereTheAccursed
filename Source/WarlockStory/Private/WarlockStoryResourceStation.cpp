#include "WarlockStoryResourceStation.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "WarlockStoryResourcesComponent.h"

#define LOCTEXT_NAMESPACE "WarlockStoryResourceStation"

AWarlockStoryResourceStation::AWarlockStoryResourceStation()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StationMesh"));
    Mesh->SetupAttachment(GetRootComponent());
    Mesh->SetRelativeScale3D(FVector(0.85, 0.85, 1.4));
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded())
    {
        Mesh->SetStaticMesh(Cube.Object);
    }

    Sign = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StationSign"));
    Sign->SetupAttachment(GetRootComponent());
    Sign->SetRelativeLocation(FVector(0.0, 0.0, 100.0));
    Sign->SetRelativeRotation(FRotator(0.0, 180.0, 0.0));
    Sign->SetHorizontalAlignment(EHTA_Center);
    Sign->SetWorldSize(27.0f);
    Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AWarlockStoryResourceStation::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    const bool bRefill = Mode == EWarlockStoryResourceStationMode::Refill;
    Sign->SetText(bRefill ? LOCTEXT("RefillSign", "Refill") : LOCTEXT("DrainSign", "Drain"));
    Sign->SetTextRenderColor(bRefill ? FColor(140, 215, 250) : FColor(251, 133, 119));
}

FText AWarlockStoryResourceStation::GetInteractionPrompt_Implementation() const
{
    return Mode == EWarlockStoryResourceStationMode::Refill
        ? LOCTEXT("RefillPrompt", "Refill health and mana")
        : LOCTEXT("DrainPrompt", "Test health damage and mana spend");
}

void AWarlockStoryResourceStation::Interact_Implementation(APawn* InstigatorPawn)
{
    if (!HasAuthority() || !IsValid(InstigatorPawn))
    {
        return;
    }

    UWarlockStoryResourcesComponent* Resources = InstigatorPawn->FindComponentByClass<UWarlockStoryResourcesComponent>();
    if (!Resources)
    {
        return;
    }

    if (Mode == EWarlockStoryResourceStationMode::Refill)
    {
        Resources->RestoreHealth(Resources->GetMaxHealth());
        Resources->RestoreMana(Resources->GetMaxMana());
    }
    else
    {
        UGameplayStatics::ApplyDamage(InstigatorPawn, HealthDamage, InstigatorPawn->GetController(), this, nullptr);
        Resources->TrySpendMana(ManaCost);
    }
}

#undef LOCTEXT_NAMESPACE
