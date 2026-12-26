#include "WarlockStoryCorruptionTrial.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Pawn.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStoryPlayerState.h"

#define LOCTEXT_NAMESPACE "CorruptionTrial"

AWarlockStoryCorruptionTrial::AWarlockStoryCorruptionTrial()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("PracticeRoot")));
    DisplayMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DisplayMesh"));
    DisplayMesh->SetupAttachment(GetRootComponent());
    DisplayMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DisplayMesh->SetCanEverAffectNavigation(false);

    InteractionTarget = CreateDefaultSubobject<UBoxComponent>(TEXT("FocusTarget"));
    InteractionTarget->SetupAttachment(GetRootComponent());
    InteractionTarget->SetRelativeLocation(FVector(0, 0, 77));
    InteractionTarget->SetBoxExtent(FVector(55, 55, 76));
    InteractionTarget->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    InteractionTarget->SetCollisionResponseToAllChannels(ECR_Ignore);
    InteractionTarget->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    InteractionTarget->SetCanEverAffectNavigation(false);

    Sign = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PracticeSign"));
    Sign->SetupAttachment(GetRootComponent());
    Sign->SetRelativeLocation(FVector(0, 0, 165));
    Sign->SetRelativeRotation(FRotator(0, 180, 0));
    Sign->SetHorizontalAlignment(EHTA_Center);
    Sign->SetWorldSize(21.0f);
}

void AWarlockStoryCorruptionTrial::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Sign->SetText(bResistance ? LOCTEXT("ResistLabel", "Resist") : LOCTEXT("ExposeLabel", "Exposure"));
    Sign->SetTextRenderColor(bResistance ? FColor(128, 201, 196) : FColor(219, 151, 246));
}

FText AWarlockStoryCorruptionTrial::GetInteractionPrompt_Implementation() const
{
    return bResistance ? LOCTEXT("Resist", "Practice resisting corruption")
        : LOCTEXT("Exposure", "Practice accepting corruption");
}

void AWarlockStoryCorruptionTrial::Interact_Implementation(APawn* InstigatorPawn)
{
    if (!HasAuthority() || !IsValid(InstigatorPawn) || !AWarlockStoryPlayerController::IsCorruptionPracticeWorld(this))
    {
        return;
    }
    if (auto* State = InstigatorPawn->GetPlayerState<AWarlockStoryPlayerState>())
    {
        State->ApplyCorruptionEvent(bResistance ? AWarlockStoryPlayerState::PracticeResistanceEvent
            : AWarlockStoryPlayerState::PracticeExposureEvent);
    }
}

#undef LOCTEXT_NAMESPACE
