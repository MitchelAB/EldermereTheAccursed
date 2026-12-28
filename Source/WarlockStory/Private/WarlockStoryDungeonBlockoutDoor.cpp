#include "WarlockStoryDungeonBlockoutDoor.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryArcanePhysicsProp.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryUndeadMinion.h"

#define LOCTEXT_NAMESPACE "DungeonBlockout"

AWarlockStoryDungeonBlockoutDoor::AWarlockStoryDungeonBlockoutDoor()
{
    Barrier = CreateDefaultSubobject<UBoxComponent>(TEXT("Barrier"));
    SetRootComponent(Barrier);
    Barrier->SetBoxExtent(FVector(15, 116, 122));
    Barrier->SetCollisionProfileName(TEXT("BlockAll"));
    Barrier->SetCanEverAffectNavigation(false);

    Display = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Display"));
    Display->SetupAttachment(Barrier);
    Display->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Display->SetCanEverAffectNavigation(false);

    BridgeSurface = CreateDefaultSubobject<UBoxComponent>(TEXT("BridgeSurface"));
    BridgeSurface->SetupAttachment(Barrier);
    BridgeSurface->SetRelativeLocation(FVector(180, 0, -134));
    BridgeSurface->SetBoxExtent(FVector(116, 100, 12));
    BridgeSurface->SetCollisionProfileName(TEXT("BlockAll"));
    BridgeSurface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BridgeSurface->SetCanEverAffectNavigation(false);

    BridgeDisplay = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BridgeDisplay"));
    BridgeDisplay->SetupAttachment(BridgeSurface);
    BridgeDisplay->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BridgeDisplay->SetCanEverAffectNavigation(false);
    BridgeDisplay->SetVisibility(false);
}

void AWarlockStoryDungeonBlockoutDoor::BeginPlay()
{
    Super::BeginPlay();
    if (IsValid(LessonStone))
    {
        StoneRestPosition = LessonStone->GetActorLocation();
    }
}

FText AWarlockStoryDungeonBlockoutDoor::GetInteractionPrompt_Implementation() const
{
    return bUseEntityMechanism ? LOCTEXT("Mechanism", "Activate the seal")
        : LOCTEXT("Inspect", "Open gate");
}

bool AWarlockStoryDungeonBlockoutDoor::IsPassageOpen() const
{
    return !GetActorEnableCollision() || Barrier->GetCollisionEnabled() == ECollisionEnabled::NoCollision;
}

void AWarlockStoryDungeonBlockoutDoor::Interact_Implementation(APawn* InstigatorPawn)
{
    auto* Campaign = InstigatorPawn ? Cast<AWarlockStoryCampaignController>(InstigatorPawn->GetController()) : nullptr;
    if (!HasAuthority() || IsPassageOpen() || !Campaign || !Campaign->HasCampaign()
        || !AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
    {
        return;
    }
    const auto* State = Campaign->GetPlayerState<AWarlockStoryPlayerState>();
    if (!State || !State->HasStoryGate(RequiredPracticeGate))
    {
        Campaign->ClientMessage(LOCTEXT("Locked", "Complete your current objective before opening this passage.").ToString());
        return;
    }
    if (!bUseEntityMechanism)
    {
        SetActorEnableCollision(false);
        SetActorHiddenInGame(true);
        return;
    }

    FText Help;
    if (!CanResolveLesson(*InstigatorPawn, *State, Help))
    {
        Campaign->ClientMessage(Help.ToString());
        return;
    }
    Barrier->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Display->SetVisibility(false);
    if (State->GetAncientEntity()->TutorialChallengeId == TEXT("BloodBridgesAndObstacles") && BloodBridgeMaterial)
    {
        BridgeDisplay->SetMaterial(0, BloodBridgeMaterial);
    }
    BridgeSurface->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    BridgeDisplay->SetVisibility(true);
}

bool AWarlockStoryDungeonBlockoutDoor::CanResolveLesson(const APawn& Pawn, const AWarlockStoryPlayerState& State, FText& Help) const
{
    const auto* Entity = State.GetAncientEntity();
    if (!Entity)
    {
        Help = LOCTEXT("Unbound", "The lesson requires a bound character.");
        return false;
    }
    if (State.HasStoryGate(AWarlockStoryCampaignController::TutorialFinishedGate))
    {
        return true;
    }
    if (Entity->TutorialChallengeId == TEXT("GravityObstacles"))
    {
        Help = LOCTEXT("ClearStone", "Use Gravitational Pull to move the marked stone.");
        return IsValid(LessonStone) && !LessonStone->IsHeldBy(Pawn)
            && FVector::DistSquared2D(LessonStone->GetActorLocation(), StoneRestPosition) >= FMath::Square(115.0);
    }
    if (Entity->TutorialChallengeId == TEXT("ReanimateToOpenPassages"))
    {
        Help = LOCTEXT("BringServant", "Bring a living servant raised at the marked remains to the passage.");
        for (const auto* Servant : TActorRange<AWarlockStoryUndeadMinion>(GetWorld()))
        {
            if (Servant->GetSummoner() == &Pawn && Servant->GetHealth() > 0.0f
                && FVector::DistSquared2D(GetActorLocation(), Servant->GetActorLocation()) <= FMath::Square(360.0))
            {
                return true;
            }
        }
        return false;
    }
    if (Entity->TutorialChallengeId == TEXT("BloodBridgesAndObstacles"))
    {
        // The existing Blood lesson flag is earned from Forbidden Vitality healing on its marked target.
        return true;
    }
    Help = LOCTEXT("UnknownLesson", "This mechanism has no matching lesson.");
    return false;
}

#undef LOCTEXT_NAMESPACE
