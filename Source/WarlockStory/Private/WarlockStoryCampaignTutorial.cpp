#include "WarlockStoryCampaignSetup.h"
#include "VillageRoute.h"
#include "PassageDressing.h"
#include "WarlockStoryTestEnemy.h"
#include "WarlockStoryEnemyDefinition.h"
#include "WarlockStoryResourceStation.h"
#include "WarlockStoryTargetDummy.h"
#include "WarlockStoryArcanePhysicsProp.h"
#include "WarlockStoryInputBindings.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"

#include "Engine/TargetPoint.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "TimerManager.h"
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

void AWarlockStoryCampaignController::PreparePassage()
{
    auto* State=GetPlayerState<AWarlockStoryPlayerState>();
    const auto* Entity=State ? State->GetAncientEntity() : nullptr;
    if (!Entity || !CanManageCampaign()) return;
    const auto* Route=FVillageRoute::Find(ProfessionName());
    if (Route) PassageDressing::Install(*GetWorld(),*Route);
    // Match authored fixtures first. Retain the placement fallback for older maps.
    if (GetNetMode()!=NM_DedicatedServer)
    {
        TArray<TWeakObjectPtr<UPointLightComponent>> Flames;
        for (auto* Lamp:TActorRange<APointLight>(GetWorld()))
        {
            auto* Light=Lamp->FindComponentByClass<UPointLightComponent>();
            const FVector P=Lamp->GetActorLocation();
            if (!Light || !FMath::IsNearlyEqual(Light->AttenuationRadius,520.f)
                || (!Lamp->ActorHasTag(TEXT("GalleryPractical")) &&
                    (!FMath::IsNearlyEqual(P.Z,227.,1.) || P.Y > -700. || P.Y < -1700. || FMath::Abs(P.X)>750.))) continue;
            // Cold light through the broken central vault between amber pools.
            if (P.Y < -1600.)
            {
                // Bring the original vault pool onto the bend where the second sentry approaches.
                if (P.Equals(FVector(-100,-1630,227),1.) && Light->Mobility==EComponentMobility::Movable)
                    Light->SetWorldLocation(FVector(80,-1630,227));
                Light->SetLightColor(FLinearColor(.38f,.57f,.86f));
                Light->SetIntensity(47.f);
                continue;
            }
            Flames.Add(Light);
        }
        if (!Flames.IsEmpty())
        {
            GetWorldTimerManager().SetTimer(GalleryLightTimer,FTimerDelegate::CreateWeakLambda(this,[this,Flames]()
            {
                const double T=GetWorld()->GetTimeSeconds();
                for (const auto& Weak:Flames)
                {
                    auto* Light=Weak.Get();
                    if (!Light) continue;
                    const double Phase=Light->GetComponentLocation().X*.019;
                    const double Draft=FMath::Sin(T*3.1+Phase)+.52*FMath::Sin(T*11.7+Phase*3.);
                    Light->SetIntensity(57.f+float(Draft*3.4));
                }
            }),.066f,true);
        }
    }
    const bool Blood=Entity->EntityId==TEXT("CrimsonSovereign");
    // Retain only the physical objects the bound character actually needs.
    const auto Retire=[](AActor* A)
    {
        A->SetActorHiddenInGame(true);
        A->SetActorEnableCollision(false);
    };
    for (auto* Prop:TActorRange<AActor>(GetWorld()))
    {
        if ((!Blood && Prop->ActorHasTag(TEXT("BloodProp"))) ||
            (Entity->EntityId!=TEXT("WitheredKing") && Prop->ActorHasTag(TEXT("KingProp"))))
            Retire(Prop);
    }
    if (!Blood)
    {
        for (auto* Target:TActorRange<AWarlockStoryTargetDummy>(GetWorld())) Retire(Target);
        for (auto* Font:TActorRange<AWarlockStoryResourceStation>(GetWorld()))
            if (Font->GetActorLocation().Y>0) Retire(Font);
    }
    if (Entity->EntityId!=TEXT("UnboundVoid"))
        for (auto* Stone:TActorRange<AWarlockStoryArcanePhysicsProp>(GetWorld())) Retire(Stone);
    if (State->HasStoryGate(PracticeEscapeGate))
    {
        GetPawn()->TeleportTo(FVector(1680,630,253),FRotator::ZeroRotator);
        SetControlRotation(FRotator(-5,0,0));
        return;
    }
    if (State->HasStoryGate(PracticeBossVictoryGate)) return;
    auto* Model=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/WarlockStory/Dev/Dungeon/Studies/SM_GraveServant.SM_GraveServant"));
    if (!Model) return;
    for (const FVector Location:{FVector(-681,-932,94),FVector(286,-1660,94)})
    {
        const FTransform Spawn(FRotator(0,90,0),Location);
        auto* Guard=GetWorld()->SpawnActorDeferred<AWarlockStoryTestEnemy>(
            AWarlockStoryTestEnemy::StaticClass(),Spawn,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
        if (!Guard) continue;
        // Provisional practice opponents, pending the enemy design package.
        auto* Def=NewObject<UWarlockStoryEnemyDefinition>(Guard);
        Def->BodyMesh=Model;
        Def->Health=48.f;
        Def->AttackDamage=6.f;
        Def->AggroRange=440.f;
        Def->MoveSpeed=155.f;
        Guard->ConfigureEncounter(*Def);
        Guard->Tags.Add(TEXT("PassageGuard"));
        Guard->FinishSpawning(Spawn);
        if (auto* Sign=Guard->FindComponentByClass<UTextRenderComponent>()) Sign->SetVisibility(false);
    }
}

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
        const auto IsOpen=[this](FName Gate)
        {
            for (const auto* Door:TActorRange<AWarlockStoryDungeonBlockoutDoor>(GetWorld()))
                if (Door->ActorHasTag(Gate)) return Door->IsPassageOpen();
            return false;
        };
        if (State->HasStoryGate(PracticeEscapeGate))
        {
            if (GetWorld()->GetMapName()==TEXT("L_FirstPassage"))
            {
                if (GetPawn() && GetPawn()->GetActorLocation().X>1350.) return FText::GetEmpty();
                if (IsOpen(TEXT("DungeonSurfaceGate")))
                    return LOCTEXT("ReachDaylight","Follow the daylight into Valemere.");
                return LOCTEXT("SurfaceDoor","Open the surface gate at the end of the passage.");
            }
            if (State->HasStoryGate(TEXT("Intro.PrivateCoopAvailable")))
                return LOCTEXT("VillageEscape", "Escape saved. End of preview. Esc to return to the main menu.");
            return LOCTEXT("EscapeComplete", "Practice dungeon escape saved");
        }
        if (State->HasStoryGate(PracticeBossVictoryGate))
        {
            if (IsOpen(TEXT("DungeonEscapeGate")))
                return LOCTEXT("ExitPassage","Turn right beyond the gate and follow the passage to the stairs.");
            if (GetPawn() && GetPawn()->GetActorLocation().Y < -355. && GetWorld()->GetMapName()==TEXT("L_FirstPassage"))
                return LOCTEXT("Backtrack","Retrace the gallery to the entrance hall. The north gate is unlocked.");
            return LOCTEXT("FindEscape", "Return to the north gate. Follow the passage to daylight.");
        }
        if (const auto* Row=FVillageRoute::Find(ProfessionName()))
        {
            if (const auto* Opponent=EncounterOpponent.Get())
            {
                if (Opponent->GetHealth()<=0.f) return LOCTEXT("ReturnAltar","Touch the beast altar again to save your victory and unlock the north gate.");
                return FText::FromString(FString::Printf(TEXT("Corrupted %s   /   %d HP%s"),*Row->Boss.ToString(),
                    FMath::CeilToInt(Opponent->GetHealth()), Opponent->IsMagicSuppressed()?TEXT("   /   Suppressed"):TEXT("")));
            }
            if (IsOpen(TEXT("GalleryGate")))
            {
                if (Row->Dungeon==TEXT("BuriedSettlement"))
                    return LOCTEXT("MarshPath","Follow the flooded boardwalk past the shuttered houses to the beast altar.");
                if (Row->Dungeon==TEXT("Fortress"))
                    return LOCTEXT("FortPath","Pass beneath the raised portcullises and follow the lanterns to the beast altar.");
                return LOCTEXT("GalleryPath","Follow the lanterns past the burial niches to the beast altar.");
            }
            return FText::FromString(TEXT("Open the west gate and follow the gallery to the altar. Defeat the corrupted ")+Row->Boss.ToString()+TEXT("."));
        }
        return LOCTEXT("FindBoss", "Practice trial complete. Use the beast encounter marker to fight or save your victory.");
    }
    if (!State->HasStoryGate(TutorialStartedGate))
    {
        if (const auto* Row=FVillageRoute::Find(ProfessionName()))
        {
            const FString Place=Row->Dungeon==TEXT("Crypt") ? TEXT("Burial crypt") :
                Row->Dungeon==TEXT("Fortress") ? TEXT("Mountain fortress") : TEXT("Buried settlement");
            return FText::FromString(Place+TEXT("  /  Inspect the entry marker on the left."));
        }
        return LOCTEXT("FindStart", "Practice trial: inspect the entry marker.");
    }
    if (State->HasStoryGate(TutorialLessonGate))
    {
        if (FVillageRoute::InDungeon(GetWorld()))
        {
            for (const auto* Door : TActorRange<AWarlockStoryDungeonBlockoutDoor>(GetWorld()))
            {
                if (Door->ActorHasTag(TEXT("DungeonLessonGate")) && Door->IsPassageOpen())
                {
                    return LOCTEXT("CrossSpan", "Cross the passage and inspect the far altar to save.");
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
    if (GetWorld()->GetMapName()==TEXT("L_FirstPassage"))
    {
        using Bindings=UWarlockStoryInputBindings;
        using Slot=EWarlockStorySpellSlot;
        const auto KeyLabel=[this](FName Mapping)
        {
            return Bindings::GetBoundKey(this,Mapping).GetDisplayName().ToString();
        };
        const bool King=Entity->EntityId==TEXT("WitheredKing");
        const bool Blood=Entity->EntityId==TEXT("CrimsonSovereign");
        const FName Id=King ? TEXT("RaiseTheDead") : Blood ? TEXT("BloodLance") : TEXT("GravitationalPull");
        const auto* Hero=Cast<AWarlockStoryCharacter>(GetPawn());
        const auto* Spells=Hero ? Hero->GetSpellcasting() : nullptr;
        const TPair<Slot,FName> Keys[]={
            {Slot::LeftHand,Bindings::CastPrimaryMapping}, {Slot::RightHand,Bindings::CastRightHandMapping},
            {Slot::AbilityOne,Bindings::CastAbilityOneMapping}, {Slot::AbilityTwo,Bindings::CastAbilityTwoMapping}};
        for (const auto& Entry:Keys)
        {
            const auto* Spell=Spells ? Spells->GetSlotSpell(Entry.Key) : nullptr;
            if (!Spell || Spell->CatalogueId!=Id) continue;
            const FString Key=KeyLabel(Entry.Value);
            if (King)
                return FText::FromString(FString::Printf(TEXT("Aim at the remains and hold [%s] to raise a servant."),*Key));
            if (Blood)
                return FText::FromString(FString::Printf(TEXT("Use the red font [%s], then hit the effigy with Blood Lance [%s]."),
                    *KeyLabel(Bindings::InteractMapping),*Key));
            return FText::FromString(FString::Printf(TEXT("Aim at the loose stone and cast Gravitational Pull [%s]."),*Key));
        }
        const TCHAR* Name=King ? TEXT("Raise the Dead") : Blood ? TEXT("Blood Lance") : TEXT("Gravitational Pull");
        return FText::FromString(FString::Printf(TEXT("Open spells [%s] and equip %s."),*KeyLabel(Bindings::SpellLoadoutMapping),Name));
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
    const bool bVillageEscape=HasVillageRoute() && State->HasStoryGate(TEXT("Intro.Manifested"))
        && State->HasStoryGate(TEXT("RehearsalAwakened"));
    if (bVillageEscape) State->SetStoryGate(TEXT("Intro.PrivateCoopAvailable"),true);
    if (!SaveCampaign())
    {
        State->SetStoryGate(PracticeEscapeGate, false);
        if (bVillageEscape) State->SetStoryGate(TEXT("Intro.PrivateCoopAvailable"),false);
        return false;
    }
    return true;
}

#undef LOCTEXT_NAMESPACE
