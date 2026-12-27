#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/GameViewportClient.h"
#include "Misc/Paths.h"

#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WarlockStoryArcanePhysicsProp.h"
#include "WarlockStoryCampaignSave.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCampaignStore.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryDungeonBlockoutDoor.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryPracticeEscape.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStoryResourceStation.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryTargetDummy.h"
#include "WarlockStoryTestEnemy.h"
#include "WarlockStoryTutorialCheckpoint.h"
#include "WarlockStoryUndeadMinion.h"

namespace
{
    using FTrialController = AWarlockStoryCampaignController;


    FTrialController* FindTrialController(FAutomationTestBase& Test)
    {
        FString Run;
        FGuid RunId;
        if (!FParse::Value(FCommandLine::Get(), TEXT("WarlockCampaignTestRun="), Run) || !FGuid::Parse(Run, RunId))
        {
            Test.AddError(TEXT("Tutorial checks require an isolated campaign test GUID."));
            return nullptr;
        }
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            if (Context.WorldType == EWorldType::Game && AWarlockStoryCampaignGameMode::IsCampaignStaging(Context.World()))
            {
                return Cast<FTrialController>(Context.World()->GetFirstPlayerController());
            }
        }
        Test.AddError(TEXT("Open Campaign Setup in standalone."));
        return nullptr;
    }

    template <typename T>
    T* FindTrialActor(UWorld& World, FName Tag)
    {
        for (T* Actor : TActorRange<T>(&World))
        {
            if (Actor->ActorHasTag(Tag))
            {
                return Actor;
            }
        }
        return nullptr;
    }

    bool VerifyTutorialRoute(FAutomationTestBase& Test, FName EntityId, FName ChallengeId, bool bCompleteExit = true)
    {
        auto* Controller = FindTrialController(Test);
        auto* Pawn = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
        auto* State = Controller ? Controller->GetPlayerState<AWarlockStoryPlayerState>() : nullptr;
        if (!Test.TestTrue(TEXT("Tutorial staging player exists"), Pawn && State))
        {
            return false;
        }
        FText Failure;
        if (!Test.TestTrue(TEXT("Create the isolated tutorial campaign"), Controller->CreateCampaign(0, TEXT("Trial Test"), EntityId, Failure)))
        {
            Test.AddError(Failure.ToString());
            return false;
        }
        Controller->EnterStaging();
        UWorld& World = *Pawn->GetWorld();
        auto* Entry = FindTrialActor<AWarlockStoryTutorialCheckpoint>(World, TEXT("CampaignTutorialEntry"));
        auto* Exit = FindTrialActor<AWarlockStoryTutorialCheckpoint>(World, TEXT("CampaignTutorialExit"));
        if (!Test.TestTrue(TEXT("Both authoring checkpoints are present"), Entry && Exit))
        {
            return false;
        }

        Controller->RecordTutorialAction(ChallengeId);
        Test.TestFalse(TEXT("An action before accepting the trial gives no credit"),
            State->HasStoryGate(FTrialController::TutorialLessonGate));
        IWarlockStoryInteractable::Execute_Interact(Exit, Pawn);
        Test.TestFalse(TEXT("The exit rejects skipping the trial"), State->HasStoryGate(FTrialController::TutorialFinishedGate));
        IWarlockStoryInteractable::Execute_Interact(Entry, Pawn);
        Test.TestTrue(TEXT("Interacting with the entry starts the trial"), State->HasStoryGate(FTrialController::TutorialStartedGate));
        Controller->RecordTutorialAction(TEXT("UnrelatedFixtureAction"));
        Test.TestFalse(TEXT("An unrelated lesson gives no credit"), State->HasStoryGate(FTrialController::TutorialLessonGate));

        auto* Spells = Pawn->GetSpellcasting();
        const auto AimAt = [&](const FVector& Point)
        {
            Controller->SetControlRotation((Point - Pawn->GetFirstPersonCamera()->GetComponentLocation()).Rotation());
        };
        const FName LessonSpell = ChallengeId == TEXT("GravityObstacles") ? FName(TEXT("GravitationalPull"))
            : ChallengeId == TEXT("ReanimateToOpenPassages") ? FName(TEXT("RaiseTheDead")) : FName(TEXT("BloodLance"));
        const int32 Index = Spells->GetAvailableSpells().IndexOfByPredicate([LessonSpell](const auto& Spell)
        {
            return Spell && Spell->CatalogueId == LessonSpell;
        });
        Spells->RequestEquipSpell(EWarlockStorySpellSlot::LeftHand, Index);
        if (!Test.TestTrue(TEXT("Lesson uses the approved spell"), Spells->GetPrimarySpell()
            && Spells->GetPrimarySpell()->CatalogueId == LessonSpell))
        {
            return false;
        }
        float BeforeHeal = 0.0f;
        FVector StoneStart = FVector::ZeroVector;
        if (ChallengeId == TEXT("GravityObstacles"))
        {
            auto* Stone = FindTrialActor<AWarlockStoryArcanePhysicsProp>(World, TEXT("CampaignTutorialStone"));
            if (!Test.TestNotNull(TEXT("The marked stone is available"), Stone))
            {
                return false;
            }
            StoneStart = Stone->GetActorLocation();
            AimAt(StoneStart);
            Spells->CastPrimary();
            Test.TestFalse(TEXT("Instant Pull never enters grab mode"), Stone->IsHeldBy(*Pawn));
        }
        else if (ChallengeId == TEXT("ReanimateToOpenPassages"))
        {
            auto* Remains = FindTrialActor<AActor>(World, TEXT("CampaignTutorialRemains"));
            if (!Test.TestNotNull(TEXT("Marked remains are available"), Remains))
            {
                return false;
            }
            AimAt(Remains->GetActorLocation());
            const float Mana = Pawn->GetResources()->GetMana();
            Spells->CastPrimary();
            Test.TestTrue(TEXT("Raise starts charging"), Spells->IsCharging());
            Spells->CancelChargedCast();
            Test.TestTrue(TEXT("Cancelled Raise spends nothing and creates no servant"),
                !Spells->IsCharging() && Mana == Pawn->GetResources()->GetMana()
                && !static_cast<bool>(TActorIterator<AWarlockStoryUndeadMinion>(&World)));
            Spells->CastPrimary();
            Test.TestTrue(TEXT("Raise can restart"), Spells->IsCharging());
        }
        else
        {
            auto* Target = FindTrialActor<AWarlockStoryTargetDummy>(World, TEXT("CampaignTutorialBloodTarget"));
            auto* Drain = FindTrialActor<AWarlockStoryResourceStation>(World, TEXT("CampaignTutorialDrain"));
            if (!Test.TestTrue(TEXT("The Blood target and optional drain are present"), Target && Drain))
            {
                return false;
            }
            IWarlockStoryInteractable::Execute_Interact(Drain, Pawn);
            BeforeHeal = Pawn->GetResources()->GetHealth();
            AimAt(Target->GetActorLocation());
            Spells->CastPrimary();
        }

        const double Deadline = FPlatformTime::Seconds() + 10.0;
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, &Test, &World]()
        {
            if ((!State->HasStoryGate(FTrialController::TutorialLessonGate) || Spells->GetPrimaryCooldownRemaining() > 0.0f)
                && FPlatformTime::Seconds() < Deadline)
            {
                return false;
            }
            if (LessonSpell == TEXT("GravitationalPull"))
            {
                auto* Stone = FindTrialActor<AWarlockStoryArcanePhysicsProp>(World, TEXT("CampaignTutorialStone"));
                Test.TestTrue(TEXT("Pull moved the marked stone"), Stone && FVector::Dist2D(StoneStart, Stone->GetActorLocation()) > 5.0);
            }
            else if (LessonSpell == TEXT("RaiseTheDead"))
            {
                TActorIterator<AWarlockStoryUndeadMinion> Minion(&World);
                Test.TestTrue(TEXT("An owned persistent servant finished charging"), !Spells->IsCharging()
                    && Minion && Minion->GetSummoner() == Pawn && Minion->GetLifeSpan() == 0.0f);
                if (bCompleteExit && Minion)
                {
                    TWeakObjectPtr<AWarlockStoryUndeadMinion> Raised(*Minion);
                    Spells->CastPrimary();
                    Test.TestTrue(TEXT("Re-press dismisses the servant"), !Raised.IsValid() && !Spells->IsCharging());
                }
            }
            else
            {
                Test.TestTrue(TEXT("Blood Lance restored health on impact"), Pawn->GetResources()->GetHealth() > BeforeHeal);
            }
            Test.TestTrue(TEXT("The real spell action marks the entity lesson complete"), State->HasStoryGate(FTrialController::TutorialLessonGate));
            Test.TestFalse(TEXT("The lesson alone has not finished the trial"), State->HasStoryGate(FTrialController::TutorialFinishedGate));
            if (!bCompleteExit)
            {
                return true;
            }
            IWarlockStoryInteractable::Execute_Interact(Exit, Pawn);
            Test.TestTrue(TEXT("The exit completes the ordered trial"), State->HasStoryGate(FTrialController::TutorialFinishedGate));

            UWarlockStoryCampaignSave* Record = nullptr;
            Test.TestTrue(TEXT("The exit saves all three checkpoint flags"),
                WarlockStoryCampaignStore::Read(0, Record) == EWarlockStoryCampaignSlot::Ready && Record
                && Record->StoryGates.Contains(FTrialController::TutorialStartedGate)
                && Record->StoryGates.Contains(FTrialController::TutorialLessonGate)
                && Record->StoryGates.Contains(FTrialController::TutorialFinishedGate));
            Test.TestTrue(TEXT("Saved the selected introductory spell"), Record && Record->SelectedSpellId == LessonSpell);
            return true;
        }));
        return true;
    }

    bool UseBeastMarker(AWarlockStoryCharacter& Pawn, AActor& Marker)
    {
        const FVector Position = Marker.GetActorLocation() + FVector(-125, 0, 94);
        if (!Pawn.TeleportTo(Position, FRotator::ZeroRotator))
        {
            return false;
        }
        Pawn.GetController()->SetControlRotation(FRotator::ZeroRotator);
        if (Pawn.FindInteractionTarget() != &Marker)
        {
            return false;
        }
        IWarlockStoryInteractable::Execute_Interact(&Marker, &Pawn);
        return true;
    }

    class FPracticeBeastFight final : public IAutomationLatentCommand
    {
    public:
        FPracticeBeastFight(FAutomationTestBase& InTest, AWarlockStoryCharacter& InPawn,
            AWarlockStoryTutorialCheckpoint& InMarker, AWarlockStoryTestEnemy& InEnemy)
            : Test(InTest), Pawn(&InPawn), Marker(&InMarker), Enemy(&InEnemy), Start(InPawn.GetWorld()->GetTimeSeconds()) {}

        bool Update() override
        {
            if (!Pawn.IsValid() || !Marker.IsValid() || !Enemy.IsValid())
            {
                Test.AddError(TEXT("An encounter actor disappeared before victory."));
                return true;
            }
            const double Now = Pawn->GetWorld()->GetTimeSeconds();
            auto* Resources = Pawn->GetResources();
            if (Now - Start > 18.0 || Resources->GetHealth() <= 0.0f)
            {
                Test.AddError(FString::Printf(TEXT("The encounter did not finish. Beast health %.1f; player health %.1f; state %d."),
                    Enemy->GetHealth(), Resources->GetHealth(), static_cast<int32>(Enemy->GetState())));
                return true;
            }
            if (Enemy->GetState() == EWarlockStoryTestEnemyState::Defeated)
            {
                Test.TestTrue(TEXT("The practice beast attacks during the fight"), bBeastHitPlayer);
                const auto* State = Pawn->GetPlayerState<AWarlockStoryPlayerState>();
                Test.TestFalse(TEXT("Victory is not recorded before interacting with the marker"),
                    State->HasStoryGate(FTrialController::PracticeBossVictoryGate));
                Test.TestTrue(TEXT("The defeated encounter can be claimed from the marker"), UseBeastMarker(*Pawn.Get(), *Marker.Get()));
                UWarlockStoryCampaignSave* Record = nullptr;
                Test.TestTrue(TEXT("The victory is written to the slot"),
                    WarlockStoryCampaignStore::Read(0, Record) == EWarlockStoryCampaignSlot::Ready && Record
                    && Record->StoryGates.Contains(FTrialController::PracticeBossVictoryGate));
                return true;
            }

            if (!bCapturedBeast && FParse::Param(FCommandLine::Get(), TEXT("WarlockPresentationShots")))
            {
                Pawn->GetController()->SetControlRotation((Enemy->GetActorLocation() + FVector(0, 0, 30)
                    - Pawn->GetFirstPersonCamera()->GetComponentLocation()).Rotation());
                if (Now - Start > .18)
                {
                    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
                        / TEXT("Artifacts/BeastRevision.png")), true, false);
                    bCapturedBeast = true;
                }
            }
            bBeastHitPlayer |= Resources->GetHealth() < Resources->GetMaxHealth();
            if (bBeastHitPlayer && Pawn->GetSpellcasting()->GetSlotCooldownRemaining(EWarlockStorySpellSlot::LeftHand) <= 0.0f)
            {
                Pawn->GetController()->SetControlRotation((Enemy->GetActorLocation()
                    - Pawn->GetFirstPersonCamera()->GetComponentLocation()).Rotation());
                Pawn->GetSpellcasting()->CastSlot(EWarlockStorySpellSlot::LeftHand);
            }
            return false;
        }

    private:
        FAutomationTestBase& Test;
        TWeakObjectPtr<AWarlockStoryCharacter> Pawn;
        TWeakObjectPtr<AWarlockStoryTutorialCheckpoint> Marker;
        TWeakObjectPtr<AWarlockStoryTestEnemy> Enemy;
        double Start;
        bool bCapturedBeast = false;
        bool bBeastHitPlayer = false;
    };

    class FDungeonLessonBridgeCheck final : public IAutomationLatentCommand
    {
    public:
        FDungeonLessonBridgeCheck(FAutomationTestBase& InTest, AWarlockStoryCharacter& InPawn,
            AWarlockStoryDungeonBlockoutDoor& InDoor, AWarlockStoryTutorialCheckpoint& InExit, bool bInBlood)
            : Test(InTest), Pawn(&InPawn), Door(&InDoor), Exit(&InExit),
              Deadline(FPlatformTime::Seconds() + 12.0), bBlood(bInBlood) {}

        bool Update() override
        {
            if (!Pawn.IsValid() || !Door.IsValid() || !Exit.IsValid())
            {
                Test.AddError(TEXT("The dungeon lesson lost a required actor."));
                return true;
            }
            const double Now = FPlatformTime::Seconds();
            if (Now - LastAttempt < 0.35)
            {
                return false;
            }
            LastAttempt = Now;
            if (Pawn->FindInteractionTarget() == Door.Get())
            {
                IWarlockStoryInteractable::Execute_Interact(Door.Get(), Pawn.Get());
            }
            if (!Door->IsPassageOpen())
            {
                if (Now > Deadline)
                {
                    Test.AddError(TEXT("The eligible starter action did not resolve the physical lesson passage."));
                    return true;
                }
                return false;
            }

            const FVector Center = Door->GetActorLocation() + FVector(180, 0, 0);
            FHitResult Floor;
            const bool bSupport = Pawn->GetWorld()->LineTraceSingleByChannel(Floor, Center,
                Center - FVector(0, 0, 200), ECC_Pawn);
            Test.TestTrue(TEXT("The mechanism adds a solid bridge across the previously empty floor"),
                bSupport && Floor.GetActor() == Door.Get() && FMath::Abs(Floor.ImpactPoint.Z) <= 2.0);
            for (const auto* Mesh : TInlineComponentArray<UStaticMeshComponent*>(Door.Get()))
            {
                if (Mesh->GetFName() == TEXT("BridgeDisplay"))
                {
                    Test.TestEqual(TEXT("Only the Crimson route uses the blood span presentation"),
                        GetNameSafe(Mesh->GetMaterial(0)) == TEXT("M_PracticeBlood"), bBlood);
                }
            }
            FHitResult Crossing;
            const FVector FarSide = Exit->GetActorLocation() + FVector(-58, 0, 94);
            Pawn->SetActorLocation(FarSide, true, &Crossing);
            if (Test.TestTrue(TEXT("The player can cross and focus the far-side exit"),
                !Crossing.bBlockingHit && Pawn->FindInteractionTarget() == Exit.Get()))
            {
                IWarlockStoryInteractable::Execute_Interact(Exit.Get(), Pawn.Get());
            }

            UWarlockStoryCampaignSave* Record = nullptr;
            Test.TestTrue(TEXT("The far-side checkpoint saves the completed lesson"),
                WarlockStoryCampaignStore::Read(0, Record) == EWarlockStoryCampaignSlot::Ready && Record
                && Record->StoryGates.Contains(FTrialController::TutorialFinishedGate));
            return true;
        }

    private:
        FAutomationTestBase& Test;
        TWeakObjectPtr<AWarlockStoryCharacter> Pawn;
        TWeakObjectPtr<AWarlockStoryDungeonBlockoutDoor> Door;
        TWeakObjectPtr<AWarlockStoryTutorialCheckpoint> Exit;
        double Deadline;
        double LastAttempt = 0.0;
        bool bBlood;
    };

    bool VerifyDungeonLessonBridge(FAutomationTestBase& Test, FName Entity, FName Challenge)
    {
        auto* Controller = FindTrialController(Test);
        auto* Pawn = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
        if (!Test.TestTrue(TEXT("The lesson runs on the standalone dungeon blockout"),
            Pawn && Pawn->GetWorld()->GetMapName() == TEXT("L_DungeonBlockout")))
        {
            return false;
        }
        UWorld& World = *Pawn->GetWorld();
        auto* Door = FindTrialActor<AWarlockStoryDungeonBlockoutDoor>(World, TEXT("DungeonLessonGate"));
        auto* Exit = FindTrialActor<AWarlockStoryTutorialCheckpoint>(World, TEXT("CampaignTutorialExit"));
        if (!Test.TestTrue(TEXT("The authored mechanism and checkpoint exist"), Door && Exit))
        {
            return false;
        }
        const FVector Center = Door->GetActorLocation() + FVector(180, 0, 0);
        FHitResult Floor;
        Test.TestTrue(TEXT("Before the lesson, the trench has no floor at bridge height"),
            World.LineTraceSingleByChannel(Floor, Center, Center - FVector(0, 0, 220), ECC_Pawn)
            && Floor.ImpactPoint.Z < -50.0);
        if (!VerifyTutorialRoute(Test, Entity, Challenge, false))
        {
            return false;
        }
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, &Test]()
        {
            if (!Test.TestTrue(TEXT("The player can approach the mechanism with their starter kit"),
                Pawn->TeleportTo(Door->GetActorLocation() - FVector(125, 0, 28), FRotator::ZeroRotator)))
            {
                return true;
            }
            Controller->SetControlRotation(FRotator::ZeroRotator);
            ADD_LATENT_AUTOMATION_COMMAND(FDungeonLessonBridgeCheck(
                Test, *Pawn, *Door, *Exit, Challenge == TEXT("BloodBridgesAndObstacles")));
            return true;
        }));
        return true;
    }

    const FName UnsavedRetryFlag(TEXT("Fixture.DungeonRetry.Unsaved"));

    class FVerifyDungeonRetry final : public IAutomationLatentCommand
    {
    public:
        FVerifyDungeonRetry(FAutomationTestBase& InTest, FTrialController& InController)
            : Test(InTest), Original(&InController), Deadline(FPlatformTime::Seconds() + 35.0) {}

        bool Update() override
        {
            if (Original.IsValid())
            {
                bObservedRecovery |= Original->IsDungeonRecoveryPending();
            }
            for (const FWorldContext& Context : GEngine->GetWorldContexts())
            {
                UWorld* World = Context.World();
                if (!World || Context.WorldType != EWorldType::Game || World->GetMapName() != TEXT("L_DungeonBlockout"))
                {
                    continue;
                }
                auto* Campaign = Cast<FTrialController>(World->GetFirstPlayerController());
                auto* Pawn = Campaign ? Cast<AWarlockStoryCharacter>(Campaign->GetPawn()) : nullptr;
                if (Campaign && Campaign != Original.Get() && Campaign->HasCampaign() && Pawn && Pawn->HasActorBegunPlay()
                    && VerifyArrival(*Campaign, *Pawn))
                {
                    return true;
                }
            }
            if (FPlatformTime::Seconds() > Deadline)
            {
                Test.AddError(TEXT("The real beast encounter did not return the player to the dungeon entrance."));
                return true;
            }
            return false;
        }

    private:
        bool VerifyArrival(FTrialController& Campaign, AWarlockStoryCharacter& Pawn)
        {
            UWorld& World = *Pawn.GetWorld();
            const TActorIterator<APlayerStart> Entrance(&World);
            if (!Test.TestTrue(TEXT("The authored entrance player start exists"), static_cast<bool>(Entrance)))
            {
                return true;
            }
            Test.TestTrue(TEXT("Defeat always respawns at the entrance even after saving the lesson"),
                FVector::DistSquared2D(Pawn.GetActorLocation(), Entrance->GetActorLocation()) <= FMath::Square(35.0));

            Test.TestTrue(TEXT("The beast depleted health and started a recovery"), bObservedRecovery);
            Test.TestEqual(TEXT("The isolated run resumes its original slot"), Campaign.GetActiveSlot(), 0);
            const auto* Resources = Pawn.GetResources();
            Test.TestEqual(TEXT("Retry starts at full health"), Resources->GetHealth(), Resources->GetMaxHealth());
            Test.TestEqual(TEXT("Retry starts at full mana"), Resources->GetMana(), Resources->GetMaxMana());
            const auto* State = Campaign.GetPlayerState<AWarlockStoryPlayerState>();
            Test.TestTrue(TEXT("The checkpoint retains the saved lesson"), State && State->HasStoryGate(FTrialController::TutorialFinishedGate));
            Test.TestFalse(TEXT("The abandoned attempt did not write new progress"), State && State->HasStoryGate(UnsavedRetryFlag));
            Test.TestFalse(TEXT("No victory is created by defeat"), State && State->HasStoryGate(FTrialController::PracticeBossVictoryGate));
            Test.TestFalse(TEXT("The old beast is gone after reloading the level"), static_cast<bool>(TActorIterator<AWarlockStoryTestEnemy>(&World)));

            auto* Marker = FindTrialActor<AWarlockStoryTutorialCheckpoint>(World, TEXT("CampaignPracticeBoss"));
            if (Test.TestTrue(TEXT("The existing encounter can be restarted"), Marker && UseBeastMarker(Pawn, *Marker)))
            {
                const TActorIterator<AWarlockStoryTestEnemy> Beast(&World);
                Test.TestTrue(TEXT("A fresh living beast spawns for the retry"), Beast && Beast->GetHealth() > 0.0f);
            }
            return true;
        }

        FAutomationTestBase& Test;
        TWeakObjectPtr<FTrialController> Original;
        double Deadline;
        bool bObservedRecovery = false;
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryTutorialVoid, "WarlockStory.TutorialTrial.Void",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryTutorialVoid::RunTest(const FString& Parameters)
{
    return VerifyTutorialRoute(*this, TEXT("UnboundVoid"), TEXT("GravityObstacles"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryTutorialWithered, "WarlockStory.TutorialTrial.Withered",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryTutorialWithered::RunTest(const FString& Parameters)
{
    return VerifyTutorialRoute(*this, TEXT("WitheredKing"), TEXT("ReanimateToOpenPassages"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryTutorialCrimson, "WarlockStory.TutorialTrial.Crimson",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryTutorialCrimson::RunTest(const FString& Parameters)
{
    return VerifyTutorialRoute(*this, TEXT("CrimsonSovereign"), TEXT("BloodBridgesAndObstacles"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryTutorialReload, "WarlockStory.TutorialTrial.Reload",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryTutorialReload::RunTest(const FString& Parameters)
{
    auto* Controller = FindTrialController(*this);
    if (!Controller)
    {
        return false;
    }
    FText Failure;
    if (!TestTrue(TEXT("A new Unreal process loads the finished tutorial"), Controller->LoadCampaign(0, Failure)))
    {
        AddError(Failure.ToString());
        return false;
    }
    const auto* State = Controller->GetPlayerState<AWarlockStoryPlayerState>();
    TestTrue(TEXT("Reload restores ordered checkpoints"), State && State->HasStoryGate(FTrialController::TutorialStartedGate)
        && State->HasStoryGate(FTrialController::TutorialLessonGate) && State->HasStoryGate(FTrialController::TutorialFinishedGate));
    Controller->EnterStaging();
    const auto* Pawn = Cast<AWarlockStoryCharacter>(Controller->GetPawn());
    const auto* Equipped = Pawn ? Pawn->GetSpellcasting()->GetPrimarySpell() : nullptr;
    UWarlockStoryCampaignSave* Record = nullptr;
    TestTrue(TEXT("Reload restores the selected spell in the two-handed slot"),
        WarlockStoryCampaignStore::Read(0, Record) == EWarlockStoryCampaignSlot::Ready && Record
        && Equipped && !Record->SelectedSpellId.IsNone() && Equipped->CatalogueId == Record->SelectedSpellId);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryPracticeBeast, "WarlockStory.PracticeBeast.Victory",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryPracticeBeast::RunTest(const FString& Parameters)
{
    auto* Controller = FindTrialController(*this);
    auto* Pawn = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
    if (!TestNotNull(TEXT("Staging player exists"), Pawn))
    {
        return false;
    }
    UWorld& World = *Pawn->GetWorld();
    auto* Marker = FindTrialActor<AWarlockStoryTutorialCheckpoint>(World, TEXT("CampaignPracticeBoss"));
    if (!TestNotNull(TEXT("The practice beast marker is authored"), Marker) ||
        !VerifyTutorialRoute(*this, TEXT("UnboundVoid"), TEXT("GravityObstacles")))
    {
        return false;
    }

    ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Controller, Pawn, Marker, &World]()
    {
        Pawn->GetSpellcasting()->RequestEquipSpell(EWarlockStorySpellSlot::LeftHand, 0);
        TestTrue(TEXT("Fight uses Void Bolt"), Pawn->GetSpellcasting()->GetPrimarySpell()
            && Pawn->GetSpellcasting()->GetPrimarySpell()->CatalogueId == TEXT("VoidBolt"));
        auto* State = Controller->GetPlayerState<AWarlockStoryPlayerState>();
        State->SetStoryGate(FTrialController::TutorialFinishedGate, false);
        TestTrue(TEXT("The marker can be focused and interacted with"), UseBeastMarker(*Pawn, *Marker));
        TestFalse(TEXT("No beast spawns before the trial is complete"), static_cast<bool>(TActorIterator<AWarlockStoryTestEnemy>(&World)));
        State->SetStoryGate(FTrialController::TutorialFinishedGate, true);
        TestTrue(TEXT("The completed trial allows interacting with the same marker"), UseBeastMarker(*Pawn, *Marker));
        TActorIterator<AWarlockStoryTestEnemy> Enemies(&World);
        if (!TestTrue(TEXT("The encounter spawned a living beast"), Enemies && Enemies->GetHealth() > 0.0f))
        {
            return true;
        }
        auto* Enemy = *Enemies;
        TestTrue(TEXT("The marker is usable while the beast is alive"), UseBeastMarker(*Pawn, *Marker));
        ++Enemies;
        TestFalse(TEXT("Interacting twice does not spawn duplicates"), static_cast<bool>(Enemies));
        const auto* Approach = FindTrialActor<AActor>(World, TEXT("DungeonBeastApproach"));
        const FVector FightPosition = Approach ? Approach->GetActorLocation() : Marker->GetActorLocation() + FVector(-10, 170, 94);
        TestTrue(TEXT("The player can approach the fight from the side"), Pawn->TeleportTo(FightPosition, FRotator::ZeroRotator));
        ADD_LATENT_AUTOMATION_COMMAND(FPracticeBeastFight(*this, *Pawn, *Marker, *Enemy));
        return true;
    }));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryPracticeBeastReload, "WarlockStory.PracticeBeast.Reload",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryPracticeBeastReload::RunTest(const FString& Parameters)
{
    auto* Controller = FindTrialController(*this);
    FText Failure;
    if (!TestTrue(TEXT("A fresh game process loads the finished practice encounter"), Controller && Controller->LoadCampaign(0, Failure)))
    {
        AddError(Failure.ToString());
        return false;
    }
    TestTrue(TEXT("Reload restores the saved beast victory"),
        Controller->GetPlayerState<AWarlockStoryPlayerState>()->HasStoryGate(FTrialController::PracticeBossVictoryGate));
    auto* Pawn = Cast<AWarlockStoryCharacter>(Controller->GetPawn());
    auto* Marker = FindTrialActor<AWarlockStoryTutorialCheckpoint>(*Controller->GetWorld(), TEXT("CampaignPracticeBoss"));
    TestTrue(TEXT("The marker is still reachable after loading"), Pawn && Marker && UseBeastMarker(*Pawn, *Marker));
    TestFalse(TEXT("The consumed encounter does not respawn"), static_cast<bool>(TActorIterator<AWarlockStoryTestEnemy>(Controller->GetWorld())));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryPracticeEscapeTraverse, "WarlockStory.PracticeEscape.Traverse",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryPracticeEscapeTraverse::RunTest(const FString& Parameters)
{
    auto* Controller = FindTrialController(*this);
    FText Failure;
    if (!TestTrue(TEXT("Load the isolated campaign with its saved beast victory"), Controller && Controller->LoadCampaign(0, Failure)))
    {
        AddError(Failure.ToString());
        return false;
    }
    Controller->EnterStaging();
    auto* Pawn = Cast<AWarlockStoryCharacter>(Controller->GetPawn());
    auto* State = Controller->GetPlayerState<AWarlockStoryPlayerState>();
    auto* Route = FindTrialActor<AWarlockStoryPracticeEscape>(*Controller->GetWorld(), TEXT("CampaignPracticeEscape"));
    if (!TestTrue(TEXT("The authored passage and staging player exist"), Route && Pawn && State)
        || !TestTrue(TEXT("The beast victory is saved"), State->HasStoryGate(FTrialController::PracticeBossVictoryGate)))
    {
        return false;
    }

    const FVector Origin = Route->GetActorLocation();
    const auto Touch = [&](double X)
    {
        return Pawn->TeleportTo(Origin + FVector(X, 0, 94), FRotator::ZeroRotator);
    };
    State->SetStoryGate(FTrialController::PracticeBossVictoryGate, false);
    TestTrue(TEXT("Touch the passage checkpoints before saving victory"), Touch(0) && Touch(490) && Touch(1185));
    TestFalse(TEXT("Crossing before the beast victory gives no credit"), State->HasStoryGate(FTrialController::PracticeEscapeGate));
    State->SetStoryGate(FTrialController::PracticeBossVictoryGate, true);

    TestTrue(TEXT("Walk away and touch the exit from outside"), Touch(1351) && Touch(1185));
    TestFalse(TEXT("The exit alone cannot save an escape"), State->HasStoryGate(FTrialController::PracticeEscapeGate));
    TestTrue(TEXT("Touch the entrance then skip the middle"), Touch(0) && Touch(1185));
    TestFalse(TEXT("The middle threshold is required"), State->HasStoryGate(FTrialController::PracticeEscapeGate));

    if (!TestTrue(TEXT("Stand outside the passage start"), Touch(-160)))
    {
        return false;
    }
    const FVector Waypoints[] = {
        FVector(0, 0, 94), FVector(155, 0, 94), FVector(155, 107, 94), FVector(490, 107, 94), FVector(490, 0, 94),
        FVector(559, 0, 94), FVector(559, -108, 94), FVector(875, -108, 94), FVector(875, 0, 94),
        FVector(1240, 0, 94),
    };
    for (const FVector& Offset : Waypoints)
    {
        FHitResult Hit;
        Pawn->SetActorLocation(Origin + Offset, true, &Hit);
        if (!TestTrue(TEXT("Player capsule clears the authored slalom"),
            !Hit.bBlockingHit && FVector::DistSquared(Pawn->GetActorLocation(), Origin + Offset) < 1.0))
        {
            AddError(FString::Printf(TEXT("Blocked near %s by %s"), *Offset.ToString(), *GetNameSafe(Hit.GetActor())));
            return false;
        }
    }
    UWarlockStoryCampaignSave* Record = nullptr;
    TestTrue(TEXT("Crossing the whole route writes the practice escape to disk"),
        WarlockStoryCampaignStore::Read(0, Record) == EWarlockStoryCampaignSlot::Ready && Record
        && Record->StoryGates.Contains(FTrialController::PracticeEscapeGate));
    return true;
}

namespace
{
    class FWalkToSurfaceLanding final : public IAutomationLatentCommand
    {
    public:
        FWalkToSurfaceLanding(FAutomationTestBase& InTest, AWarlockStoryCharacter& InPawn)
            : Test(InTest), Pawn(&InPawn), Deadline(FPlatformTime::Seconds() + 7.0) {}

        bool Update() override
        {
            auto* Character = Pawn.Get();
            if (!Character || FPlatformTime::Seconds() >= Deadline)
            {
                Test.AddError(FString::Printf(TEXT("The player could not walk onto the exterior landing; final location %s."),
                    Character ? *Character->GetActorLocation().ToString() : TEXT("unavailable")));
                return true;
            }
            const FVector Position = Character->GetActorLocation();
            if (Position.X >= 1150 && Position.Z > 232.0)
            {
                Test.TestTrue(TEXT("The player reaches the elevated landing through normal walking"),
                    FMath::Abs(Position.Z - 247.0) < 6.0);
                return true;
            }
            Character->AddMovementInput(FVector::ForwardVector);
            return false;
        }

    private:
        FAutomationTestBase& Test;
        TWeakObjectPtr<AWarlockStoryCharacter> Pawn;
        double Deadline;
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryPracticeEscapeReload, "WarlockStory.PracticeEscape.Reload",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryPracticeEscapeReload::RunTest(const FString& Parameters)
{
    auto* Controller = FindTrialController(*this);
    FText Failure;
    if (!TestTrue(TEXT("A fresh process loads the completed rehearsal"), Controller && Controller->LoadCampaign(0, Failure)))
    {
        AddError(Failure.ToString());
        return false;
    }
    const auto* State = Controller->GetPlayerState<AWarlockStoryPlayerState>();
    TestTrue(TEXT("The practice escape and boss victory both restore"), State->HasStoryGate(FTrialController::PracticeEscapeGate)
        && State->HasStoryGate(FTrialController::PracticeBossVictoryGate));
    TestFalse(TEXT("The completed practice checkpoint cannot be awarded again"), Controller->CanEnterPracticeEscape());
    UWorld& World = *Controller->GetWorld();
    if (World.GetMapName() == TEXT("L_DungeonBlockout"))
    {
        Controller->EnterStaging();
        auto* Door = FindTrialActor<AWarlockStoryDungeonBlockoutDoor>(World, TEXT("DungeonSurfaceGate"));
        auto* Pawn = Cast<AWarlockStoryCharacter>(Controller->GetPawn());
        if (!TestTrue(TEXT("The restored player can approach a closed surface gate from the escape passage"),
            Door && !Door->IsPassageOpen() && Pawn && Pawn->TeleportTo(FVector(595, 630, 94), FRotator::ZeroRotator)))
        {
            return false;
        }
        Controller->SetControlRotation(FRotator::ZeroRotator);
        TestTrue(TEXT("The normal interaction trace selects the surface gate"), Pawn->FindInteractionTarget() == Door);
        IWarlockStoryInteractable::Execute_Interact(Door, Pawn);
        if (!TestTrue(TEXT("The persisted escape unlocks the surface gate"), Door->IsPassageOpen()))
        {
            return false;
        }
        ADD_LATENT_AUTOMATION_COMMAND(FWalkToSurfaceLanding(*this, *Pawn));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryDungeonBlockoutDoors, "WarlockStory.DungeonBlockout.Doors",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryDungeonBlockoutDoors::RunTest(const FString& Parameters)
{
    auto* Controller = FindTrialController(*this);
    auto* Pawn = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
    if (!TestTrue(TEXT("The standalone player is on the dungeon blockout"),
        Pawn && Pawn->GetWorld()->GetMapName() == TEXT("L_DungeonBlockout")))
    {
        return false;
    }

    UWorld& World = *Pawn->GetWorld();
    auto* LessonDoor = FindTrialActor<AWarlockStoryDungeonBlockoutDoor>(World, TEXT("DungeonLessonGate"));
    auto* EscapeDoor = FindTrialActor<AWarlockStoryDungeonBlockoutDoor>(World, TEXT("DungeonEscapeGate"));
    if (!TestTrue(TEXT("The copied dungeon has both passage doors"), LessonDoor && EscapeDoor))
    {
        return false;
    }

    const auto CheckDoor = [this, Pawn, Controller](AWarlockStoryDungeonBlockoutDoor& Door, const FVector& Direction, bool bExpectedOpen)
    {
        const FVector Ground = Door.GetActorLocation() - FVector(0, 0, 28);
        const FRotator Facing = Direction.Rotation();
        if (!TestTrue(TEXT("The player can stand before the passage"), Pawn->TeleportTo(Ground - Direction * 125, Facing)))
        {
            return;
        }
        Controller->SetControlRotation(Facing);
        TestTrue(TEXT("The normal interaction trace can focus the closed passage"), Pawn->FindInteractionTarget() == &Door);
        IWarlockStoryInteractable::Execute_Interact(&Door, Pawn);
        FHitResult Hit;
        Pawn->SetActorLocation(Ground + Direction * 125, true, &Hit);
        TestEqual(TEXT("The passage collision follows the prerequisite"), Door.IsPassageOpen(), bExpectedOpen);
        if (bExpectedOpen)
        {
            TestTrue(TEXT("The capsule clears the open passage"), !Hit.bBlockingHit);
        }
        else
        {
            TestTrue(TEXT("The closed door physically blocks the capsule"), Hit.GetActor() == &Door);
        }
    };

    const FVector Start = Pawn->GetActorLocation();
    CheckDoor(*LessonDoor, FVector::ForwardVector, false);
    if (!TestTrue(TEXT("Return to the tutorial start"), Pawn->TeleportTo(Start, FRotator::ZeroRotator))
        || !VerifyTutorialRoute(*this, TEXT("UnboundVoid"), TEXT("GravityObstacles")))
    {
        return false;
    }
    ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([CheckDoor, LessonDoor, EscapeDoor, Controller]()
    {
        CheckDoor(*LessonDoor, FVector::ForwardVector, true);
        CheckDoor(*EscapeDoor, FVector::RightVector, false);
        auto* State = Controller->GetPlayerState<AWarlockStoryPlayerState>();
        State->SetStoryGate(FTrialController::PracticeBossVictoryGate, true);
        CheckDoor(*EscapeDoor, FVector::RightVector, true);
        State->SetStoryGate(FTrialController::PracticeBossVictoryGate, false);
        return true;
    }));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryDungeonVoidBridge, "WarlockStory.DungeonLessons.Void",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryDungeonVoidBridge::RunTest(const FString& Parameters)
{
    return VerifyDungeonLessonBridge(*this, TEXT("UnboundVoid"), TEXT("GravityObstacles"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryDungeonWitheredBridge, "WarlockStory.DungeonLessons.Withered",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryDungeonWitheredBridge::RunTest(const FString& Parameters)
{
    return VerifyDungeonLessonBridge(*this, TEXT("WitheredKing"), TEXT("ReanimateToOpenPassages"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryDungeonCrimsonBridge, "WarlockStory.DungeonLessons.Crimson",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryDungeonCrimsonBridge::RunTest(const FString& Parameters)
{
    return VerifyDungeonLessonBridge(*this, TEXT("CrimsonSovereign"), TEXT("BloodBridgesAndObstacles"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryDungeonDeathRetry, "WarlockStory.DungeonCheckpoint.BeastDefeat",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryDungeonDeathRetry::RunTest(const FString& Parameters)
{
    auto* Controller = FindTrialController(*this);
    auto* Pawn = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
    if (!TestTrue(TEXT("Checkpoint recovery runs on the standalone dungeon"),
        Pawn && Pawn->GetWorld()->GetMapName() == TEXT("L_DungeonBlockout"))
        || !VerifyTutorialRoute(*this, TEXT("UnboundVoid"), TEXT("GravityObstacles")))
    {
        return false;
    }
    ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Pawn, Controller]()
    {
        UWorld& World = *Pawn->GetWorld();
        auto* Marker = FindTrialActor<AWarlockStoryTutorialCheckpoint>(World, TEXT("CampaignPracticeBoss"));
        auto* Approach = FindTrialActor<AActor>(World, TEXT("DungeonBeastApproach"));
        if (!TestTrue(TEXT("Start the actual beast encounter and move into its chamber"),
            Marker && Approach && UseBeastMarker(*Pawn, *Marker)
            && Pawn->TeleportTo(Approach->GetActorLocation(), FRotator::ZeroRotator)))
        {
            return true;
        }
        Pawn->GetResources()->TrySpendMana(35.0f);
        Controller->GetPlayerState<AWarlockStoryPlayerState>()->SetStoryGate(UnsavedRetryFlag, true);
        ADD_LATENT_AUTOMATION_COMMAND(FVerifyDungeonRetry(*this, *Controller));
        return true;
    }));
    return true;
}

#endif
