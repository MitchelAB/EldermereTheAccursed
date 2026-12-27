#include "WarlockStoryTutorialCheckpoint.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Pawn.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryEnemyDefinition.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStoryTestEnemy.h"

#define LOCTEXT_NAMESPACE "TutorialCheckpoint"

AWarlockStoryTutorialCheckpoint::AWarlockStoryTutorialCheckpoint()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("CheckpointRoot")));
    FocusTarget = CreateDefaultSubobject<UBoxComponent>(TEXT("FocusTarget"));
    FocusTarget->SetupAttachment(GetRootComponent());
    FocusTarget->SetRelativeLocation(FVector(0, 0, 110));
    FocusTarget->SetBoxExtent(FVector(36, 70, 105));
    FocusTarget->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    FocusTarget->SetCollisionResponseToAllChannels(ECR_Ignore);
    FocusTarget->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    FocusTarget->SetCanEverAffectNavigation(false);

    DisplayMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DisplayMesh"));
    DisplayMesh->SetupAttachment(GetRootComponent());
    DisplayMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DisplayMesh->SetCanEverAffectNavigation(false);

    Sign = CreateDefaultSubobject<UTextRenderComponent>(TEXT("CheckpointSign"));
    Sign->SetupAttachment(GetRootComponent());
    Sign->SetRelativeLocation(FVector(0, 0, 178));
    Sign->SetRelativeRotation(FRotator(0, 180, 0));
    Sign->SetHorizontalAlignment(EHTA_Center);
    Sign->SetWorldSize(23.0f);
    Sign->SetTextRenderColor(FColor(223, 192, 129));
}

void AWarlockStoryTutorialCheckpoint::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (EncounterDefinition)
    {
        Sign->SetText(LOCTEXT("BeastSign", "Practice beast encounter"));
        return;
    }
    Sign->SetText(bExitCheckpoint ? LOCTEXT("ExitSign", "Trial exit") : LOCTEXT("StartSign", "Trial entry"));
    if (bExitCheckpoint)
    {
        Sign->SetRelativeLocation(FVector(0, 0, 248));
    }
}

FText AWarlockStoryTutorialCheckpoint::GetInteractionPrompt_Implementation() const
{
    if (EncounterDefinition)
    {
        return LOCTEXT("InspectBeast", "Use beast encounter marker");
    }
    return bExitCheckpoint ? LOCTEXT("InspectExit", "Inspect trial exit")
        : LOCTEXT("InspectEntry", "Begin practice trial");
}

void AWarlockStoryTutorialCheckpoint::Interact_Implementation(APawn* InstigatorPawn)
{
    auto* Campaign = InstigatorPawn ? Cast<AWarlockStoryCampaignController>(InstigatorPawn->GetController()) : nullptr;
    if (!HasAuthority() || !Campaign || !Campaign->HasCampaign())
    {
        return;
    }
    if (EncounterDefinition)
    {
        if (auto* Player = Cast<AWarlockStoryCharacter>(InstigatorPawn))
        {
            UseEncounter(*Campaign, *Player);
        }
        return;
    }
    if (!bExitCheckpoint)
    {
        Campaign->BeginTutorialTrial();
        return;
    }
    const auto* State = Campaign->GetPlayerState<AWarlockStoryPlayerState>();
    if (!State || !State->HasStoryGate(AWarlockStoryCampaignController::TutorialLessonGate))
    {
        Campaign->ClientMessage(LOCTEXT("LockedExit", "Complete your entity's lesson to use this checkpoint.").ToString());
        return;
    }
    Campaign->FinishTutorialTrial();
}

void AWarlockStoryTutorialCheckpoint::UseEncounter(AWarlockStoryCampaignController& Campaign, AWarlockStoryCharacter& Player)
{
    const auto* State = Campaign.GetPlayerState<AWarlockStoryPlayerState>();
    if (!Campaign.IsPracticeBossAvailable())
    {
        Campaign.ClientMessage(State && State->HasStoryGate(AWarlockStoryCampaignController::PracticeBossVictoryGate)
            ? LOCTEXT("AlreadyWon", "The practice victory is already saved.").ToString()
            : LOCTEXT("LockedBeast", "Save your tutorial trial at the exit before starting this encounter.").ToString());
        return;
    }

    auto* Resources = Player.GetResources();
    if (auto* Enemy = ActiveEnemy.Get())
    {
        if (Enemy->GetState() == EWarlockStoryTestEnemyState::Defeated)
        {
            if (Campaign.SavePracticeBossVictory())
            {
                Enemy->Destroy();
                ActiveEnemy.Reset();
            }
            else
            {
                Campaign.ClientMessage(LOCTEXT("RetryBeastSave", "The victory could not save. Interact again to retry.").ToString());
            }
            return;
        }
        if (Resources->GetHealth() > 0.0f)
        {
            Campaign.ClientMessage(LOCTEXT("LiveBeast", "Defeat the practice beast, then return to this marker.").ToString());
            return;
        }
        Enemy->Destroy();
        ActiveEnemy.Reset();
    }

    const FVector Location = GetActorTransform().TransformPosition(EncounterSpawnOffset);
    const FTransform SpawnTransform((Player.GetActorLocation() - Location).GetSafeNormal2D().Rotation(), Location);
    auto* Enemy = GetWorld()->SpawnActorDeferred<AWarlockStoryTestEnemy>(AWarlockStoryTestEnemy::StaticClass(),
        SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
    if (!Enemy)
    {
        Campaign.ClientMessage(LOCTEXT("BlockedBeast", "The beast's spawn is blocked. Clear the area and try again.").ToString());
        return;
    }
    Enemy->ConfigureEncounter(*EncounterDefinition);
    Enemy->FinishSpawning(SpawnTransform);
    ActiveEnemy = Enemy;
    Resources->RestoreHealth(Resources->GetMaxHealth());
    Resources->RestoreMana(Resources->GetMaxMana());
}

#undef LOCTEXT_NAMESPACE
