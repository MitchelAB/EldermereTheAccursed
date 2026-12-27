#include "WarlockStoryCampaignSetup.h"

#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryDungeonBlockoutDoor.h"
#include "WarlockStoryPlayerState.h"

#define LOCTEXT_NAMESPACE "CampaignTutorial"

const FName AWarlockStoryCampaignController::TutorialStartedGate(TEXT("Practice.Tutorial.Started"));
const FName AWarlockStoryCampaignController::TutorialLessonGate(TEXT("Practice.Tutorial.EntityLesson"));
const FName AWarlockStoryCampaignController::TutorialFinishedGate(TEXT("Practice.Tutorial.Finished"));
const FName AWarlockStoryCampaignController::PracticeBossVictoryGate(TEXT("Practice.Boss.Victory"));
const FName AWarlockStoryCampaignController::PracticeEscapeGate(TEXT("Practice.Dungeon.Escaped"));

void AWarlockStoryCampaignController::BeginTutorialTrial()
{
    auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    if (CanManageCampaign() && HasCampaign() && State && GetPawn())
    {
        State->SetStoryGate(TutorialStartedGate, true);
    }
}

void AWarlockStoryCampaignController::RecordTutorialAction(FName ChallengeId)
{
    auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    const auto* Entity = State ? State->GetAncientEntity() : nullptr;
    if (CanManageCampaign() && HasCampaign() && Entity && Entity->TutorialChallengeId == ChallengeId
        && State->HasStoryGate(TutorialStartedGate) && !State->HasStoryGate(TutorialLessonGate))
    {
        State->SetStoryGate(TutorialLessonGate, true);
    }
}

void AWarlockStoryCampaignController::RecordTutorialSummon(const FVector& SpawnPosition)
{
    if (!CanManageCampaign())
    {
        return;
    }
    const FName RemainsTag(TEXT("CampaignTutorialRemains"));
    for (const auto* Marker : TActorRange<ATargetPoint>(GetWorld()))
    {
        if (Marker->ActorHasTag(RemainsTag)
            && FVector::DistSquared2D(Marker->GetActorLocation(), SpawnPosition) <= FMath::Square(145.0))
        {
            RecordTutorialAction(TEXT("ReanimateToOpenPassages"));
            return;
        }
    }
}

void AWarlockStoryCampaignController::FinishTutorialTrial()
{
    auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    if (!CanManageCampaign() || !HasCampaign() || !State || !State->HasStoryGate(TutorialStartedGate)
        || !State->HasStoryGate(TutorialLessonGate) || State->HasStoryGate(TutorialFinishedGate))
    {
        return;
    }
    State->SetStoryGate(TutorialFinishedGate, true);
    if (!SaveCampaign())
    {
        State->SetStoryGate(TutorialFinishedGate, false);
        ClientMessage(LOCTEXT("SaveFailed", "The trial exit could not save. Interact again to retry.").ToString());
    }
}

FText AWarlockStoryCampaignController::GetTutorialObjective() const
{
    if (IsDungeonRecoveryPending())
    {
        return LOCTEXT("DungeonRetry", "Defeated. Returning to the dungeon entrance.");
    }
    const auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    const auto* Entity = State ? State->GetAncientEntity() : nullptr;
    if (!HasCampaign() || !Entity)
    {
        return FText::GetEmpty();
    }
    if (State->HasStoryGate(TutorialFinishedGate))
    {
        if (State->HasStoryGate(PracticeEscapeGate))
        {
            return LOCTEXT("EscapeComplete", "Practice dungeon escape saved");
        }
        if (State->HasStoryGate(PracticeBossVictoryGate))
        {
            return LOCTEXT("FindEscape", "Beast defeated. Enter the practice passage and follow it to the exit.");
        }
        return LOCTEXT("FindBoss", "Practice trial complete. Use the beast encounter marker to fight or save your victory.");
    }
    if (!State->HasStoryGate(TutorialStartedGate))
    {
        return LOCTEXT("FindStart", "Practice trial: inspect the entry marker.");
    }
    if (State->HasStoryGate(TutorialLessonGate))
    {
        if (GetWorld()->GetMapName() == TEXT("L_DungeonBlockout"))
        {
            for (const auto* Door : TActorRange<AWarlockStoryDungeonBlockoutDoor>(GetWorld()))
            {
                if (Door->ActorHasTag(TEXT("DungeonLessonGate")) && Door->IsPassageOpen())
                {
                    return LOCTEXT("CrossSpan", "Cross the opened passage and use Trial exit to save.");
                }
            }
            if (Entity->TutorialChallengeId == TEXT("GravityObstacles"))
            {
                return LOCTEXT("VoidMechanism", "Clear the marked stone from its resting place, then use the lesson mechanism.");
            }
            if (Entity->TutorialChallengeId == TEXT("ReanimateToOpenPassages"))
            {
                return LOCTEXT("WitheredMechanism", "Bring your living servant to the lesson mechanism and interact.");
            }
            if (Entity->TutorialChallengeId == TEXT("BloodBridgesAndObstacles"))
            {
                return LOCTEXT("BloodMechanism", "Use the lesson mechanism to form a blood bridge from the vitality you recovered.");
            }
        }
        return LOCTEXT("FindExit", "Lesson complete. Interact with the trial exit to save.");
    }
    if (Entity->TutorialChallengeId == TEXT("GravityObstacles"))
    {
        return LOCTEXT("Gravity", "Equip Gravitational Pull and draw the marked stone toward you.");
    }
    if (Entity->TutorialChallengeId == TEXT("ReanimateToOpenPassages"))
    {
        return LOCTEXT("Necromancy", "Equip Raise the Dead. Aim at the remains and hold cast until the servant rises.");
    }
    if (Entity->TutorialChallengeId == TEXT("BloodBridgesAndObstacles"))
    {
        return LOCTEXT("Blood", "Use the drain, then hit the marked target with Blood Lance to recover health.");
    }
    return FText::GetEmpty();
}

bool AWarlockStoryCampaignController::IsPracticeBossAvailable() const
{
    const auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    return CanManageCampaign() && HasCampaign() && State && State->HasStoryGate(TutorialFinishedGate)
        && !State->HasStoryGate(PracticeBossVictoryGate);
}

bool AWarlockStoryCampaignController::SavePracticeBossVictory()
{
    if (!IsPracticeBossAvailable())
    {
        return false;
    }
    auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    State->SetStoryGate(PracticeBossVictoryGate, true);
    if (!SaveCampaign())
    {
        State->SetStoryGate(PracticeBossVictoryGate, false);
        return false;
    }
    return true;
}

bool AWarlockStoryCampaignController::CanEnterPracticeEscape() const
{
    const auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    return CanManageCampaign() && HasCampaign() && State && State->HasStoryGate(PracticeBossVictoryGate)
        && !State->HasStoryGate(PracticeEscapeGate);
}

bool AWarlockStoryCampaignController::SavePracticeEscape()
{
    if (!CanEnterPracticeEscape())
    {
        return false;
    }
    auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    State->SetStoryGate(PracticeEscapeGate, true);
    if (!SaveCampaign())
    {
        State->SetStoryGate(PracticeEscapeGate, false);
        return false;
    }
    return true;
}

#undef LOCTEXT_NAMESPACE
