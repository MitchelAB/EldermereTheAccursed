#include "WarlockStoryGateway.h"

#include "Algo/Find.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryNiagaraFx.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryResourcesComponent.h"

namespace
{
    constexpr float GatewayReach = 420.0f;

    struct FGatewayPresentation
    {
        FName Entity;
        const TCHAR* System;
        float Delay;
        float Scale;
    };

    const FGatewayPresentation Presentations[] = {
        { TEXT("UnboundVoid"), TEXT("NS_GatewayVoid"), 0.55f, 2.6f },
        { TEXT("WitheredKing"), TEXT("NS_GatewayMist"), 0.85f, 2.8f },
        { TEXT("CrimsonSovereign"), TEXT("NS_GatewayBlood"), 0.70f, 2.6f },
    };

    const FGatewayPresentation* FindPresentation(FName Id)
    {
        return Algo::FindByPredicate(Presentations, [Id](const FGatewayPresentation& Item) { return Item.Entity == Id; });
    }
}

AWarlockStoryGateway::AWarlockStoryGateway()
{
    bReplicates = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("GatewayRoot")));
    Stonework = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stonework"));
    Stonework->SetupAttachment(GetRootComponent());
    Stonework->SetCollisionProfileName(TEXT("NoCollision"));

    InteractionTarget = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionTarget"));
    InteractionTarget->SetupAttachment(GetRootComponent());
    InteractionTarget->SetRelativeLocation(FVector(0, 0, 125));
    InteractionTarget->SetBoxExtent(FVector(22, 120, 125));
    InteractionTarget->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    InteractionTarget->SetCollisionResponseToAllChannels(ECR_Ignore);
    InteractionTarget->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    InteractionTarget->SetCanEverAffectNavigation(false);
}

void AWarlockStoryGateway::BeginPlay()
{
    Super::BeginPlay();
    for (const auto& Presentation : Presentations)
    {
        WarlockStoryNiagaraFx::Load(*this, Presentation.System);
    }
}

FText AWarlockStoryGateway::GetInteractionPrompt_Implementation() const
{
    return NSLOCTEXT("Gateway", "Inspect", "Inspect stone gateway");
}

FName AWarlockStoryGateway::GetEligibleEntity(const APawn& Pawn) const
{
    const auto* Character = Cast<AWarlockStoryCharacter>(&Pawn);
    const auto* State = Pawn.GetPlayerState<AWarlockStoryPlayerState>();
    if (!Character || !State || Character->GetResources()->GetHealth() <= 0.0f
        || !State->HasStoryGate(RequiredStoryGate)
        || FVector::DistSquared(Pawn.GetActorLocation(), GetActorLocation()) > FMath::Square(GatewayReach))
    {
        return NAME_None;
    }
    const auto* Entity = AWarlockStoryPlayerController::IsGatewayPracticeWorld(this)
        ? State->GetActiveEntity() : State->GetAncientEntity();
    return Entity ? Entity->EntityId : NAME_None;
}

void AWarlockStoryGateway::Interact_Implementation(APawn* InstigatorPawn)
{
    if (!HasAuthority() || !IsValid(InstigatorPawn))
    {
        return;
    }
    const TWeakObjectPtr<APawn> Traveler(InstigatorPawn);
    const FName EntityId = GetEligibleEntity(*InstigatorPawn);
    const auto* Presentation = FindPresentation(EntityId);
    if (!Presentation || PendingTravelers.Contains(Traveler))
    {
        return;
    }

    bool bHasDestination = false;
    for (const auto* Gateway : TActorRange<AWarlockStoryGateway>(GetWorld()))
    {
        bHasDestination |= Gateway != this && !DestinationId.IsNone() && Gateway->GatewayId == DestinationId;
    }
    if (!bHasDestination)
    {
        return;
    }

    PendingTravelers.Add(Traveler);
    MulticastGatewayEffect(EntityId, false, GetActorLocation());
    FTimerHandle Handle;
    GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &ThisClass::CompleteTravel, Traveler, EntityId),
        Presentation->Delay, false);
}

void AWarlockStoryGateway::CompleteTravel(TWeakObjectPtr<APawn> Traveler, FName EntityId)
{
    PendingTravelers.Remove(Traveler);
    auto* Player = Cast<AWarlockStoryCharacter>(Traveler.Get());
    if (!Player || GetEligibleEntity(*Player) != EntityId)
    {
        return;
    }
    AWarlockStoryGateway* Destination = nullptr;
    for (AWarlockStoryGateway* Candidate : TActorRange<AWarlockStoryGateway>(GetWorld()))
    {
        if (Candidate != this && Candidate->GatewayId == DestinationId)
        {
            if (Destination)
            {
                return;
            }
            Destination = Candidate;
        }
    }
    if (!Destination)
    {
        return;
    }

    const FVector Approach = Destination->GetActorLocation() + Destination->GetActorForwardVector() * 230.0;
    FHitResult Ground;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(GatewayLanding), false, Player);
    if (!GetWorld()->LineTraceSingleByChannel(Ground, Approach + FVector(0, 0, 180),
        Approach - FVector(0, 0, 150), ECC_Visibility, Query) || Ground.ImpactNormal.Z < 0.65)
    {
        return;
    }
    const FVector Landing = Ground.ImpactPoint + FVector(0, 0, Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3.0);
    if (Player->TeleportTo(Landing, Player->GetActorRotation()))
    {
        Player->ForceNetUpdate();
        Destination->MulticastGatewayEffect(EntityId, true, Destination->GetActorLocation());
    }
}

void AWarlockStoryGateway::MulticastGatewayEffect_Implementation(FName EntityId, bool bArrival, FVector_NetQuantize Position)
{
    if (const auto* Presentation = FindPresentation(EntityId))
    {
        WarlockStoryNiagaraFx::Play(*this, Presentation->System, FVector(Position) + FVector(0, 0, 120),
            FRotator::ZeroRotator, Presentation->Scale * (bArrival ? 0.85f : 1.0f));
    }
}
