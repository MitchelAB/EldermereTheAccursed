#include "WarlockStoryTargetDummy.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "WarlockStoryTargetDummy"

AWarlockStoryTargetDummy::AWarlockStoryTargetDummy()
{
    bReplicates = true;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

    auto* Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FixtureBody"));
    Body->SetupAttachment(GetRootComponent());
    Body->SetRelativeScale3D(FVector(0.7, 0.7, 1.7));
    Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Body->SetCollisionObjectType(ECC_WorldDynamic);
    Body->SetCollisionResponseToAllChannels(ECR_Ignore);
    Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    Body->SetGenerateOverlapEvents(false);
    Body->SetCanEverAffectNavigation(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Body->SetStaticMesh(Shape.Object);

    Sign = CreateDefaultSubobject<UTextRenderComponent>(TEXT("FixtureHealth"));
    Sign->SetupAttachment(GetRootComponent());
    Sign->SetRelativeLocation(FVector(0.0, 0.0, 119.0));
    Sign->SetHorizontalAlignment(EHTA_Center);
    Sign->SetWorldSize(25.0f);
}

void AWarlockStoryTargetDummy::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (const UWorld* World = GetWorld(); World && !World->IsGameWorld())
    {
        Health = MaxHealth;
        UpdateSign();
    }
}

void AWarlockStoryTargetDummy::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority())
    {
        Health = MaxHealth;
        PatrolOrigin = GetActorLocation();
        const bool bPatrol = !PatrolOffset.IsNearlyZero() && PatrolPeriod > 0.0f;
        SetReplicateMovement(bPatrol);
        SetActorTickEnabled(bPatrol);
    }
    UpdateSign();
}

void AWarlockStoryTargetDummy::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const double Phase = GetGameTimeSinceCreation() * UE_TWO_PI / PatrolPeriod;
    SetActorLocation(PatrolOrigin + PatrolOffset * FMath::Sin(Phase));
}

void AWarlockStoryTargetDummy::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AWarlockStoryTargetDummy, Health);
}

float AWarlockStoryTargetDummy::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    if (!HasAuthority() || !FMath::IsFinite(DamageAmount) || DamageAmount <= 0.0f)
    {
        return 0.0f;
    }

    const float Damage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
    const float Applied = FMath::Clamp(Damage, 0.0f, Health);
    Health -= Applied;
    UpdateSign();
    return Applied;
}

FText AWarlockStoryTargetDummy::GetInteractionPrompt_Implementation() const
{
    return LOCTEXT("ResetFixture", "Reset target fixture");
}

void AWarlockStoryTargetDummy::Interact_Implementation(APawn* InstigatorPawn)
{
    if (HasAuthority())
    {
        Health = MaxHealth;
        UpdateSign();
    }
}

void AWarlockStoryTargetDummy::UpdateSign()
{
    Sign->SetText(FText::Format(LOCTEXT("Label", "Target fixture\n{0} / {1}"),
        FMath::RoundToInt(Health), FMath::RoundToInt(MaxHealth)));
}

#undef LOCTEXT_NAMESPACE
