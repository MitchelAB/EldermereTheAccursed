#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/GameViewportClient.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/Paths.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "ChapterCreatureMotion.h"
#include "HighlandServant.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "VillageRoute.h"
#include "ProceduralMeshComponent.h"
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
#include "WarlockStoryInputBindings.h"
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
        const FName Job=FParse::Param(FCommandLine::Get(),TEXT("TestVillageStag")) ? FName(TEXT("Farmer")) :
            FParse::Param(FCommandLine::Get(),TEXT("TestVillageRam")) ? FName(TEXT("Miner")) :
            FParse::Param(FCommandLine::Get(),TEXT("TestVillageSpider")) ? FName(TEXT("Herbalist")) : NAME_None;
        if (!Test.TestTrue(TEXT("Create the isolated tutorial campaign"), Controller->CreateCampaign(0, TEXT("Trial Test"), EntityId, Failure, Job)))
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
        if (World.GetMapName()==TEXT("L_FirstPassage"))
        {
            const FString Key=UWarlockStoryInputBindings::GetBoundKey(Controller,
                UWarlockStoryInputBindings::CastPrimaryMapping).GetDisplayName().ToString();
            Test.TestTrue(TEXT("Equipped lesson shows the actual cast binding"),
                !Key.IsEmpty() && Controller->GetTutorialObjective().ToString().Contains(FString::Printf(TEXT("[%s]"),*Key)));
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
            if (auto* Rig=Enemy->FindComponentByClass<UChapterCreatureMotion>())
            {
                const FVector Hoof=Rig->GetBoneLocationByName(Rig->GetBoneIndex(TEXT("Ankle0"))!=INDEX_NONE ? TEXT("Ankle0") : TEXT("HoofL"),EBoneSpaces::ComponentSpace);
                if (!FirstHoof.IsSet()) FirstHoof=Hoof;
                HoofTravel=FMath::Max(HoofTravel,FVector::Dist(FirstHoof.GetValue(),Hoof));
            }
            if (FirstHoof.IsSet() && !bBeastHitPlayer && Resources->GetHealth()<Resources->GetMaxHealth())
            {
                FirstHitTime=Now;
                const FVector Delta=Pawn->GetActorLocation()-Enemy->GetActorLocation();
                const double Facing=FVector::DotProduct(Enemy->GetActorForwardVector(),Delta.GetSafeNormal2D());
                Test.AddInfo(FString::Printf(TEXT("First strike centre gap %.1f cm, facing %.3f"),Delta.Size2D(),Facing));
                Test.TestTrue(TEXT("The creature strikes towards its victim"),Facing>.95);
            }
            if (FirstHitTime>0. && Now-FirstHitTime<.30)
            {
                auto* Rig=Enemy->FindComponentByClass<UChapterCreatureMotion>();
                const auto Head=Rig->GetBoneLocationByName(TEXT("Head"),EBoneSpaces::WorldSpace);
                MinGap=FMath::Min(MinGap,FVector::Dist2D(Head,Pawn->GetFirstPersonCamera()->GetComponentLocation()));
            }
            if (FirstHitTime>0. && Now-FirstHitTime>.35 && !bStepChecked && FParse::Param(FCommandLine::Get(),TEXT("TestCreatureStep")))
            {
                auto* Rig=Enemy->FindComponentByClass<UChapterCreatureMotion>();
                const FName Key=Rig->GetBoneIndex(TEXT("Ankle2"))!=INDEX_NONE ? TEXT("Ankle2") : TEXT("HeelL");
                const FVector Point=Rig->GetBoneLocationByName(Key,EBoneSpaces::WorldSpace);
                if (!Step.IsValid())
                {
                    // Query-only pad under one rear foot. Never block character movement.
                    auto* Pad=NewObject<UBoxComponent>(Marker.Get());
                    Pad->InitBoxExtent(FVector(18,18,2));
                    Pad->SetCanEverAffectNavigation(false);
                    Pad->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                    Pad->SetCollisionObjectType(ECC_WorldStatic);
                    Pad->SetCollisionResponseToAllChannels(ECR_Ignore);
                    Pad->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
                    Pad->SetWorldLocation(FVector(Point.X,Point.Y,6));
                    Pad->RegisterComponent();
                    Step=Pad;
                    BaselineZ=Point.Z;
                    CheckAt=Now+.35;
                }
                if (Now<CheckAt) return false;
                const double Rise=Point.Z-BaselineZ;
                Test.AddInfo(FString::Printf(TEXT("Rear foot rise on 8 cm pad %.2f cm"),Rise));
                Test.TestTrue(TEXT("Rear foot adapts to raised surface"),FMath::IsNearlyEqual(Rise,8.,1.));
                Step->DestroyComponent();
                bStepChecked=true;
            }
            if (Enemy->GetState() == EWarlockStoryTestEnemyState::Defeated)
            {
                if (FirstHoof.IsSet())
                {
                    Test.AddInfo(FString::Printf(TEXT("Minimum strike head pivot to camera XY %.1f cm"),MinGap));
                    Test.TestTrue(TEXT("Strike head stays clear of camera at approach stop"),MinGap>85. && MinGap<250.);
                    Test.AddInfo(FString::Printf(TEXT("Local leg excursion %.1f cm"),HoofTravel));
                    Test.TestTrue(TEXT("Creature animates its leg independently of actor travel"),HoofTravel>4.);
                }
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
            if (FirstHoof.IsSet() && !bCloseShot && FirstHitTime>0. && Now-FirstHitTime>.125 && FParse::Param(FCommandLine::Get(),TEXT("WarlockPresentationShots")))
            {
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
                    / TEXT("Artifacts/StagStrike.png")),true,false);
                bCloseShot=true;
            }
            bBeastHitPlayer |= Resources->GetHealth() < Resources->GetMaxHealth();
            if (bBeastHitPlayer && (!FirstHoof.IsSet() || bStepChecked || !FParse::Param(FCommandLine::Get(),TEXT("TestCreatureStep"))) && Pawn->GetSpellcasting()->GetSlotCooldownRemaining(EWarlockStorySpellSlot::LeftHand) <= 0.0f)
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
        TOptional<FVector> FirstHoof;
        double HoofTravel=0.,FirstHitTime=-1.,MinGap=10000.;
        TWeakObjectPtr<UBoxComponent> Step;
        double BaselineZ=0.,CheckAt=0.;
        bool bStepChecked=false;
        bool bCloseShot=false;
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
        if (!Test.TestTrue(TEXT("The lesson runs in a standalone tutorial dungeon"),
            Pawn && FVillageRoute::InDungeon(Pawn->GetWorld())))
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
                if (!World || Context.WorldType != EWorldType::Game || !FVillageRoute::InDungeon(World))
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

class FObservePassageCombat final : public IAutomationLatentCommand
{
public:
    FObservePassageCombat(FAutomationTestBase& InTest, AWarlockStoryCharacter* Player, AWarlockStoryTestEnemy* Enemy)
        : Test(InTest), Pawn(Player), Guard(Enemy), Start(Player->GetWorld()->GetTimeSeconds()),
          Health(Player->GetResources()->GetHealth()) {}
    bool Update() override
    {
        if (!Pawn.IsValid() || !Guard.IsValid()) { Test.AddError(TEXT("Lost encounter")); return true; }
        auto* Rig=Guard->FindComponentByClass<UHighlandWalkerBody>();
        const double Now=Pawn->GetWorld()->GetTimeSeconds();
        if (!Rig || Now-Start>7.) { Test.AddError(FString::Printf(TEXT("Combat stalled at %d"),Step)); return true; }
        const float Current=Pawn->GetResources()->GetHealth();
        if (FParse::Param(FCommandLine::Get(),TEXT("WarlockPresentationShots")))
        {
            const auto Shot=[](const TCHAR* Name)
            {
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
                    FPaths::ProjectSavedDir()/TEXT("Artifacts")/Name),true,false);
            };
            if (Step==1 && !bWide && Rig->StrikeAge>.30) { Shot(TEXT("GuardWide.png")); bWide=true; }
            if (Step==2 && !bDraw && Rig->StrikeAge>.25 && Rig->StrikeAge<.36)
            { Shot(TEXT("GuardDraw.png")); bDraw=true; }
            if (Step==3 && Rig->HitAge>.065 && !bHit) { Shot(TEXT("GuardHit.png")); bHit=true; return false; }
            if (Step==4 && Rig->FallAge>.72 && !bDown) { Shot(TEXT("GuardDown.png")); bDown=true; return false; }
        }
        if (Step==0 && Rig->StrikeAge<.32)
        {
            Test.TestEqual(TEXT("No instant damage"),Current,Health);
            Test.TestTrue(TEXT("Evade"),Pawn->TeleportTo(Guard->GetActorLocation()+FVector(0,215,4),FRotator::ZeroRotator));
            ++Step;
        }
        else if (Step==1 && Rig->StrikeAge>.54)
        {
            Test.TestEqual(TEXT("Evaded the committed swing"),Current,Health);
            Test.TestTrue(TEXT("Return to reach"),Pawn->TeleportTo(Guard->GetActorLocation()+FVector(0,103,4),FRotator::ZeroRotator));
            ++Step;
        }
        else if (Step==2 && Current==Health && Rig->StrikeAge>.22 && Rig->StrikeAge<.37)
        {
            const auto* Arm=Rig->Parts[4*Rig->StrikeArm].Get();
            const FVector Hand=Arm->GetComponentTransform().TransformPosition(FVector(6.,0.,-55.));
            bHandRaised |= Hand.Z>Arm->GetComponentLocation().Z-22.;
        }
        else if (Step==2 && Current<Health)
        {
            Test.TestTrue(TEXT("Guard lifts the striking hand before contact"),bHandRaised);
            Test.TestEqual(TEXT("One strike"),Health-Current,6.f);
            UGameplayStatics::ApplyDamage(Guard.Get(),5.f,Pawn->GetController(),Pawn.Get(),nullptr);
            ++Step;
        }
        else if (Step==3 && Rig->HitAge>.065)
        {
            Test.TestTrue(TEXT("Chest recoils"),Rig->GetComponentRotation().Pitch>4.);
            UGameplayStatics::ApplyDamage(Guard.Get(),100.f,Pawn->GetController(),Pawn.Get(),nullptr);
            Pawn->GetController()->SetControlRotation(FRotator(-34,-90,0));
            ++Step;
        }
        else if (Step==4 && Rig->FallAge>=.75)
        {
            Test.TestFalse(TEXT("Clear passage"),Guard->GetActorEnableCollision());
            Test.TestTrue(TEXT("Settled pose"),!Rig->IsComponentTickEnabled() && Rig->GetComponentRotation().Pitch < -55.);
            int32 Warm=0,Cold=0;
            for (auto* Lamp:TActorRange<APointLight>(Pawn->GetWorld()))
            {
                auto* Light=Lamp->FindComponentByClass<UPointLightComponent>();
                if (!Light || Light->AttenuationRadius!=520.f) continue;
                if (Light->LightColor.B>Light->LightColor.R && Light->Intensity==47.f) ++Cold;
                else if (Light->Intensity>51.f && Light->Intensity<63.f && Light->Intensity!=57.f) ++Warm;
            }
            Test.TestEqual(TEXT("Four moving flames"),Warm,4);
            Test.TestEqual(TEXT("One cold pool"),Cold,1);
            return true;
        }
        return false;
    }
private:
    FAutomationTestBase& Test;
    TWeakObjectPtr<AWarlockStoryCharacter> Pawn;
    TWeakObjectPtr<AWarlockStoryTestEnemy> Guard;
    double Start;
    float Health;
    bool bHandRaised=false,bWide=false,bDraw=false,bHit=false,bDown=false;
    int32 Step=0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPassageCombatTest,"WarlockStory.Passage.Combat",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FPassageCombatTest::RunTest(const FString&)
{
    auto* PC=FindTrialController(*this);
    FText Error;
    if (!PC || PC->GetWorld()->GetMapName()!=TEXT("L_FirstPassage") ||
        !PC->CreateCampaign(0,TEXT("Guard Test"),TEXT("UnboundVoid"),Error,TEXT("Farmer"))) return false;
    PC->EnterStaging();
    PC->BeginTutorialTrial();
    PC->PreparePassage();
    auto* Player=Cast<AWarlockStoryCharacter>(PC->GetPawn());
    for (auto* Guard:TActorRange<AWarlockStoryTestEnemy>(PC->GetWorld()))
    {
        if (!Guard->ActorHasTag(TEXT("PassageGuard")) || Guard->GetActorLocation().X>0) continue;
        if (!Player || !Player->TeleportTo(Guard->GetActorLocation()+FVector(0,103,4),FRotator::ZeroRotator)) return false;
        PC->SetControlRotation(FRotator(-12,-90,0));
        ADD_LATENT_AUTOMATION_COMMAND(FObservePassageCombat(*this,Player,Guard));
        return true;
    }
    AddError(TEXT("Missing gallery guard"));
    return false;
}

// Walk with the real capsule and camera. No teleporting, injected damage or story flags.
class FWalkFirstPassage final : public IAutomationLatentCommand
{
    enum EAction { Walk, Learn, Bridge, Lesson, Seal, Ally, GalleryView, Guard, StartBoss, Boss, SaveBoss, North, Surface, Landing, Outside };
    struct FStop { double X,Y; EAction Action=Walk; };
    const TArray<FStop> Route={
        {-420,0,Learn},{-120,154},{160,169,Bridge},{541,169,Lesson},
        {160,169},{-200,30},{-586,-85},{-589,-218,Seal},{-589,-456},
        {-684,-625,Ally},{-708,-1343},{-129,-1343,GalleryView},{115,-1480,Guard},
        {715,-1474},{715,-930},{440,-798},{305,-620,StartBoss},
        {305,-620,Boss},{305,-620,SaveBoss},{452,-885},{721,-963},{721,-1352},
        {-713,-1352},{-713,-605},{-589,-482},{-589,-190},{-780,32},
        {-785,277,North},{-785,630},{-480,744},{-202,744},{-85,515},{265,515},
        {512,630,Surface},{1110,630,Landing},{1840,630,Outside}};
    FAutomationTestBase& Test;
    TWeakObjectPtr<AWarlockStoryCharacter> Player;
    const FName EntityId;
    int32 Index=0;
    double Since=0.,LastUse=-1.;
    bool bCast=false,bShot=false;
    float InitialHealth=0.f;
    int32 Impacts=0;
    double HoldAimUntil=0.;
    void Shot(const TCHAR* Name)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("WarlockPresentationShots")))
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
                FPaths::ProjectSavedDir()/TEXT("Artifacts")/Name),true,false);
    }
public:
    FWalkFirstPassage(FAutomationTestBase& T,AWarlockStoryCharacter* P,FName InEntityId)
        : Test(T),Player(P),EntityId(InEntityId),Since(P->GetWorld()->GetTimeSeconds()) {}
    bool Update() override
    {
        auto* P=Player.Get();
        auto* PC=P ? Cast<FTrialController>(P->GetController()) : nullptr;
        if (!PC) { Test.AddError(TEXT("Lost passage player")); return true; }
        auto& World=*P->GetWorld();
        auto* State=PC->GetPlayerState<AWarlockStoryPlayerState>();
        if (!State) { Test.AddError(TEXT("Lost campaign player state")); return true; }
        const bool King=EntityId==TEXT("WitheredKing");
        const bool Blood=EntityId==TEXT("CrimsonSovereign");
        auto* Spells=P->GetSpellcasting();
        const double Now=World.GetTimeSeconds();
        const FVector Here=P->GetActorLocation();
        if (Now<HoldAimUntil) return false;
        const auto& Stop=Route[Index];
        const FVector Delta(Stop.X-Here.X,Stop.Y-Here.Y,0);
        AWarlockStoryUndeadMinion* Minion=nullptr;
        for (auto* M:TActorRange<AWarlockStoryUndeadMinion>(&World))
            if (M->GetSummoner()==P) { Minion=M; break; }
        if (Now-Since>15. || Here.Z < -50. || P->GetResources()->GetHealth()<=0.f)
        {
            Test.AddError(FString::Printf(TEXT("Walk stalled at %d player %s servant %s health %.1f objective %s focus %s"),
                Index,*Here.ToString(),Minion ? *Minion->GetActorLocation().ToString():TEXT("none"),
                P->GetResources()->GetHealth(),*PC->GetTutorialObjective().ToString(),*GetNameSafe(P->FindInteractionTarget())));
            return true;
        }
        if (Delta.Size()>28.)
        {
            PC->SetControlRotation(FRotator(-6,Delta.Rotation().Yaw,0));
            P->AddMovementInput(Delta.GetSafeNormal(),FMath::Clamp(Delta.Size()/150.,.22,1.));
            return false;
        }
        auto Advance=[&]()
        {
            UE_LOG(LogTemp,Display,TEXT("Passage walk %d at %s ally %s"),Index,*Here.ToCompactString(),
                Minion ? *Minion->GetActorLocation().ToCompactString():TEXT("none"));
            ++Index;
            Since=Now;
            bCast=bShot=false;
            InitialHealth=0.f;
            return false;
        };
        auto Aim=[&](FVector Target){ PC->SetControlRotation((Target-P->GetFirstPersonCamera()->GetComponentLocation()).Rotation()); };
        auto Equip=[&](FName Id)
        {
            const int32 Slot=Spells->GetAvailableSpells().IndexOfByPredicate([Id](const auto& S){return S && S->CatalogueId==Id;});
            if (Slot==INDEX_NONE) return false;
            if (!Spells->GetPrimarySpell() || Spells->GetPrimarySpell()->CatalogueId!=Id)
                Spells->RequestEquipSpell(EWarlockStorySpellSlot::LeftHand,Slot);
            return Spells->GetPrimarySpell() && Spells->GetPrimarySpell()->CatalogueId==Id;
        };
        auto Use=[&](AActor* A,double Height)
        {
            if (!A) return;
            Aim(A->GetActorLocation()+FVector(0,0,Height));
            if (P->FindInteractionTarget()==A && Now-LastUse>.25)
            {
                LastUse=Now;
                IWarlockStoryInteractable::Execute_Interact(A,P);
            }
        };
        switch (Stop.Action)
        {
        case GalleryView:
            if (FParse::Param(FCommandLine::Get(),TEXT("WarlockPresentationShots")))
            {
                Aim(FVector(265,-1670,163));
                if (!bShot) { Since=Now; bShot=true; return false; }
                if (Now-Since<.15) return false;
                Shot(King ? TEXT("GalleryCrypt.png") : Blood ? TEXT("GalleryMarsh.png") : TEXT("GalleryFort.png"));
            }
            return Advance();
        case Landing:
            Shot(TEXT("WalkStairs.png"));
            return Advance();
        case Walk:
            return Advance();
        case Learn:
        {
            if (State->HasStoryGate(FTrialController::TutorialLessonGate) && (!King || Minion)) return Advance();
            if (bCast) break;
            if (Blood && P->GetResources()->GetHealth()>=P->GetResources()->GetMaxHealth())
            {
                Use(FindTrialActor<AWarlockStoryResourceStation>(World,TEXT("CampaignTutorialDrain")),0.);
                break;
            }
            const FName Spell=King ? TEXT("RaiseTheDead") : Blood ? TEXT("BloodLance") : TEXT("GravitationalPull");
            const FName Target=King ? TEXT("CampaignTutorialRemains") :
                Blood ? TEXT("CampaignTutorialBloodTarget") : TEXT("CampaignTutorialStone");
            auto* A=FindTrialActor<AActor>(World,Target);
            if (!Test.TestNotNull(TEXT("Lesson target present"),A) ||
                !Test.TestTrue(TEXT("Lesson spell available"),Equip(Spell))) return true;
            Aim(A->GetActorLocation());
            Spells->CastPrimary();
            bCast=true;
            break;
        }
        case Bridge: case Seal: case North: case Surface:
        {
            const FName Tag=Stop.Action==Bridge ? TEXT("DungeonLessonGate") : Stop.Action==Seal ? TEXT("GalleryGate") :
                Stop.Action==North ? TEXT("DungeonEscapeGate") : TEXT("DungeonSurfaceGate");
            auto* Door=FindTrialActor<AWarlockStoryDungeonBlockoutDoor>(World,Tag);
            if (Door && Door->IsPassageOpen()) return Advance();
            const FText Before=PC->GetTutorialObjective();
            Use(Door,0.);
            if (Door && Door->IsPassageOpen())
            {
                const FText After=PC->GetTutorialObjective();
                Test.TestTrue(*FString::Printf(TEXT("Directions advance after opening %s"),*Tag.ToString()),
                    !After.IsEmpty() && !Before.EqualTo(After));
            }
            break;
        }
        case Lesson:
            if (State->HasStoryGate(FTrialController::TutorialFinishedGate)) return Advance();
            Use(FindTrialActor<AActor>(World,TEXT("CampaignTutorialExit")),110.);
            break;
        case StartBoss: case SaveBoss:
            if (Stop.Action==SaveBoss && State->HasStoryGate(FTrialController::PracticeBossVictoryGate)) return Advance();
            if (Stop.Action==StartBoss)
                for (auto* E:TActorRange<AWarlockStoryTestEnemy>(&World))
                    if (!E->ActorHasTag(TEXT("PassageGuard"))) return Advance();
            Use(FindTrialActor<AActor>(World,TEXT("CampaignPracticeBoss")),110.);
            break;
        case Ally: case Guard: case Boss:
        {
            AWarlockStoryTestEnemy* Enemy=nullptr;
            for (auto* E:TActorRange<AWarlockStoryTestEnemy>(&World))
                if (E->GetHealth()>0 && (!Enemy || E->GetDistanceTo(P)<Enemy->GetDistanceTo(P))) Enemy=E;
            if (!Enemy || Enemy->GetDistanceTo(P)>750.)
            {
                if (King && Stop.Action==Ally) Test.TestTrue(TEXT("Servant landed first hit"),bShot);
                return Advance();
            }
            Aim(Enemy->GetActorLocation()+FVector(0,0,18));
            if (InitialHealth==0.f) InitialHealth=Enemy->GetHealth();
            if (King && Stop.Action==Ally && !bShot)
            {
                if (Enemy->GetHealth()>=InitialHealth) return false;
                Test.TestTrue(TEXT("Living owned servant attacks guard"),Minion && Minion->GetHealth()>0.f);
                Shot(TEXT("WalkAlly.png"));
                bShot=true;
                return false;
            }
            if (Spells->GetPrimaryCooldownRemaining()<=0.f && Equip(King ? TEXT("ShadowLash") : TEXT("SoulStrike")))
            {
                const float Before=Enemy->GetHealth();
                Spells->CastPrimary();
                if (Enemy->GetHealth()<Before)
                {
                    ++Impacts;
                    HoldAimUntil=Now+.22;
                    if (Enemy->GetHealth()>0.f && FParse::Param(FCommandLine::Get(),TEXT("WarlockPresentationShots")))
                    {
                        FTimerHandle Capture;
                        World.GetTimerManager().SetTimer(Capture,FTimerDelegate::CreateLambda([IsBoss=Stop.Action==Boss]()
                        {
                            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
                                /TEXT("Artifacts")/(IsBoss ? TEXT("WalkBoss.png") : TEXT("WalkImpact.png"))),true,false);
                        }),.085f,false);
                    }
                }
            }
            break;
        }
        case Outside:
        {
            PC->SetControlRotation(FRotator(-5,0,0));
            if (!bShot) { Since=Now; bShot=true; return false; }
            if (Now-Since<.6) return false;
            UWarlockStoryCampaignSave* Record=nullptr;
            Test.TestTrue(TEXT("Saved victory and escape"),WarlockStoryCampaignStore::Read(0,Record)==EWarlockStoryCampaignSlot::Ready
                && Record && Record->EntityId==EntityId && Record->StoryGates.Contains(FTrialController::PracticeEscapeGate)
                && Record->StoryGates.Contains(FTrialController::PracticeBossVictoryGate));
            Test.TestTrue(TEXT("No stale surface objective"),PC->GetTutorialObjective().IsEmpty());
            Test.TestTrue(TEXT("Standing in the Vale"),Here.Z>150. && P->GetMovementComponent()->IsMovingOnGround());
            Test.TestTrue(TEXT("Offensive spell damaged enemies"),Impacts>0);
            if (King) Test.TestTrue(TEXT("Servant cleared the staircase"),Minion && Minion->GetActorLocation().X>1350.);
            UE_LOG(LogTemp,Display,TEXT("Reached meadow at %s with %d damaging casts"),*Here.ToString(),Impacts);
            Shot(TEXT("WalkVale.png"));
            return true;
        }
        }
        return false;
    }
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPassageWalkTest,"WarlockStory.Passage.Walk",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FPassageWalkTest::RunTest(const FString&)
{
    auto* PC=FindTrialController(*this);
    if (!PC || !TestEqual(TEXT("Walk map"),PC->GetWorld()->GetMapName(),FString(TEXT("L_FirstPassage")))) return false;
    const bool Ram=FParse::Param(FCommandLine::Get(),TEXT("TestVillageRam"));
    const bool Spider=FParse::Param(FCommandLine::Get(),TEXT("TestVillageSpider"));
    const bool Stag=FParse::Param(FCommandLine::Get(),TEXT("TestVillageStag"));
    if (int32(Ram)+int32(Spider)+int32(Stag)>1) { AddError(TEXT("Choose one village route")); return false; }
    const FName Entity=Ram ? TEXT("UnboundVoid") : Spider ? TEXT("CrimsonSovereign") : TEXT("WitheredKing");
    const FName Job=Ram ? TEXT("Miner") : Spider ? TEXT("Herbalist") : TEXT("Farmer");
    FText Error;
    if (!PC->CreateCampaign(0,TEXT("Walk Test"),Entity,Error,Job)) { AddError(Error.ToString()); return false; }
    PC->EnterStaging();
    PC->BeginTutorialTrial();
    PC->PreparePassage();
    auto* RoomSet=FindTrialActor<AActor>(*PC->GetWorld(),TEXT("VillagePassageArchitecture"));
    const FName Expected=Ram ? TEXT("Fortress") : Spider ? TEXT("BuriedSettlement") : TEXT("Crypt");
    if (!TestTrue(TEXT("Dungeon matches saved profession"),RoomSet && RoomSet->ActorHasTag(Expected))) return false;
    TInlineComponentArray<UProceduralMeshComponent*> Rooms(RoomSet);
    TestEqual(TEXT("Lesson, gallery, beast and escape spaces"),Rooms.Num(),4);
    for (const auto* Room:Rooms)
    {
        TestTrue(TEXT("Architecture is visible and leaves gameplay collision alone"),
            Room->IsRegistered() && Room->IsVisible() && Room->GetNumSections()>0 &&
            Room->GetCollisionEnabled()==ECollisionEnabled::NoCollision && !Room->CanEverAffectNavigation());
    }
    ADD_LATENT_AUTOMATION_COMMAND(FWalkFirstPassage(*this,CastChecked<AWarlockStoryCharacter>(PC->GetPawn()),Entity));
    return true;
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
        if (Controller->HasVillageRoute())
        {
            const FString Kind=Controller->ProfessionName()==TEXT("Miner") ? TEXT("Ram") :
                Controller->ProfessionName()==TEXT("Herbalist") ? TEXT("Spider") : TEXT("Stag");
            auto* Rig=Enemy->FindComponentByClass<UChapterCreatureMotion>();
            TestTrue(TEXT("Correct village rig visible and ticking"),Rig && Rig->IsVisible() && Rig->IsComponentTickEnabled()
                && Rig->GetSkinnedAsset() && Rig->GetSkinnedAsset()->GetName()==TEXT("SK_")+Kind);
        }
        TestTrue(TEXT("The marker is usable while the beast is alive"), UseBeastMarker(*Pawn, *Marker));
        ++Enemies;
        TestFalse(TEXT("Interacting twice does not spawn duplicates"), static_cast<bool>(Enemies));
        const auto* Approach = FindTrialActor<AActor>(World, TEXT("DungeonBeastApproach"));
        FVector FightPosition = Approach ? Approach->GetActorLocation() : Marker->GetActorLocation() + FVector(-10, 170, 94);
        if (Approach && Controller->HasVillageRoute()) FightPosition+=FVector(-177,-70,0);
        if (Controller->HasVillageRoute() && FParse::Param(FCommandLine::Get(),TEXT("TestSideApproach")))
            FightPosition=Enemy->GetActorLocation()+FVector(-226,-213,4);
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
    if (FVillageRoute::InDungeon(&World))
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
        Pawn && FVillageRoute::InDungeon(Pawn->GetWorld())))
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
        Pawn && FVillageRoute::InDungeon(Pawn->GetWorld()))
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
