#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "WarlockStoryAudioOptions.h"
#include "WarlockStoryInputBindings.h"
#include "VillageRoute.h"
#include "WarlockStoryResourcesComponent.h"
#include "Camera/CameraComponent.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Components/Slider.h"
#include "Camera/CameraActor.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryCampaignMenu.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCampaignStore.h"
#include "WarlockStoryCampaignSave.h"
#include "HAL/PlatformFileManager.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryOpening.h"
#include "WarlockStoryOpeningWidget.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"

namespace
{
    void TakePresentationScreenshot(const TCHAR* Filename)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("Artifacts") / Filename), true, false);
    }

    UWorld* FindOpeningTestWorld()
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (Context.WorldType == EWorldType::Game && World && World->GetNetMode() == NM_Standalone)
            {
                return World;
            }
        }
        return nullptr;
    }

    class FWaitForCampaignSetupFromOpening final : public IAutomationLatentCommand
    {
    public:
        explicit FWaitForCampaignSetupFromOpening(FAutomationTestBase& InTest)
            : Test(InTest), Deadline(FPlatformTime::Seconds() + 20.0) {}

        bool Update() override
        {
            UWorld* World = FindOpeningTestWorld();
            if (World && AWarlockStoryCampaignGameMode::IsCampaignStaging(World))
            {
                auto* Player = Cast<AWarlockStoryCampaignController>(World->GetFirstPlayerController());
                TArray<UUserWidget*> Menus;
                UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Menus, UWarlockStoryCampaignMenu::StaticClass());
                if (Player && Menus.Num() == 1)
                {
                    Test.TestFalse(TEXT("The opening leaves campaign creation to the existing menu"), Player->HasCampaign());
                    return true;
                }
            }
            if (FPlatformTime::Seconds() >= Deadline)
            {
                Test.AddError(TEXT("The opening did not transition to the Campaign Setup menu."));
                return true;
            }
            return false;
        }

    private:
        FAutomationTestBase& Test;
        double Deadline;
    };

    bool VerifyOpeningRoute(FAutomationTestBase& Test, bool bSkip, bool bReview = false)
    {
        UWorld* World = FindOpeningTestWorld();
        if (!Test.TestTrue(TEXT("Standalone startup loaded the opening map"), World && World->GetMapName() == TEXT("L_BlackDawnOpening")))
        {
            return false;
        }
        TArray<UUserWidget*> Widgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UWarlockStoryOpeningWidget::StaticClass());
        if (!Test.TestEqual(TEXT("The cinematic overlay is visible once"), Widgets.Num(), 1))
        {
            return false;
        }
        auto* Controller = Cast<AWarlockStoryOpeningController>(World->GetFirstPlayerController());
        auto* Begin = Cast<UButton>(Widgets[0]->GetWidgetFromName(TEXT("BeginStory")));
        if (!Test.TestTrue(TEXT("Title offers campaign and the separate practice map"),
            Begin && Begin->IsVisible() && Controller && Controller->IsAtTitle()
            && Widgets[0]->GetWidgetFromName(TEXT("PracticeArena")))) return false;
        if (!bReview)
        {
            Begin->OnClicked.Broadcast();
            return Test.TestTrue(TEXT("Begin goes straight to character selection"), Controller->IsAtTitle());
        }
        Controller->RestartCinematic();
        auto* Camera = Controller ? Cast<ACameraActor>(Controller->GetViewTarget()) : nullptr;
        auto* Skip = Cast<UButton>(Widgets[0]->GetWidgetFromName(TEXT("SkipOpening")));
        if (!Test.TestNotNull(TEXT("The opening exposes a skip button"), Skip)
            || !Test.TestTrue(TEXT("The opening uses the tagged live cinematic camera"),
                Camera && Camera->ActorHasTag(TEXT("OpeningCamera"))))
        {
            return false;
        }
        if (bSkip)
        {
            Skip->OnClicked.Broadcast();
        }
        return true;
    }

    class FWatchOpeningCinematic final : public IAutomationLatentCommand
    {
    public:
        explicit FWatchOpeningCinematic(FAutomationTestBase& InTest)
            : Test(InTest), Deadline(FPlatformTime::Seconds() + (FParse::Param(FCommandLine::Get(), TEXT("WarlockCinematicCapture")) ? 240.0 : 40.0)) {}

        bool Update() override
        {
            UWorld* World = FindOpeningTestWorld();
            if (World && AWarlockStoryCampaignGameMode::IsCampaignStaging(World))
            {
                Test.TestTrue(TEXT("All three timed shots played before automatic travel"), SeenBeats == 7);
                Test.TestTrue(TEXT("The camera moved during the opening"), bSawCameraMove);
                return true;
            }
            if (World && World->GetMapName() == TEXT("L_BlackDawnOpening"))
            {
                TArray<UUserWidget*> Widgets;
                UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UWarlockStoryOpeningWidget::StaticClass());
                const auto* Caption = Widgets.IsEmpty() ? nullptr
                    : Cast<UTextBlock>(Widgets[0]->GetWidgetFromName(TEXT("OpeningCaption")));
                if (Caption)
                {
                    const FString Text = Caption->GetText().ToString();
                    const uint8 CurrentBeat = Text.Contains(TEXT("Fifteen years")) ? 1
                        : Text.Contains(TEXT("black sun")) ? 2 : Text.Contains(TEXT("sunlight returned")) ? 4 : 0;
                    if (CurrentBeat != LastBeat)
                    {
                        LastBeat = CurrentBeat;
                        ShotStart = FPlatformTime::Seconds();
                    }
                    if (!(SeenBeats & CurrentBeat) && FPlatformTime::Seconds() - ShotStart >= 1.0)
                    {
                        SeenBeats |= CurrentBeat;
                        if (FParse::Param(FCommandLine::Get(), TEXT("WarlockPresentationShots")))
                        {
                            TakePresentationScreenshot(CurrentBeat == 1 ? TEXT("BlackDawnStreet.png") : CurrentBeat == 2
                                ? TEXT("BlackDawnEclipse.png") : TEXT("BlackDawnDaylight.png"));
                        }
                    }
                }
                if (auto* Camera = World->GetFirstPlayerController()->GetViewTarget())
                {
                    if (!FirstPosition.IsSet())
                    {
                        FirstPosition = Camera->GetActorLocation();
                    }
                    bSawCameraMove |= FVector::DistSquared(Camera->GetActorLocation(), FirstPosition.GetValue()) > 100.0;
                }
            }
            if (FPlatformTime::Seconds() >= Deadline)
            {
                Test.AddError(TEXT("The cinematic did not automatically travel to Campaign Setup."));
                return true;
            }
            return false;
        }

    private:
        FAutomationTestBase& Test;
        double Deadline;
        TOptional<FVector> FirstPosition;
        double ShotStart = 0.0;
        uint8 SeenBeats = 0;
        uint8 LastBeat = 0;
        bool bSawCameraMove = false;
    };
    class FChapterRehearsalTravel final : public IAutomationLatentCommand
    {
    public:
        explicit FChapterRehearsalTravel(FAutomationTestBase& InTest)
            : Test(InTest), Deadline(FPlatformTime::Seconds() + 155.0) {}

        bool Update() override
        {
            UWorld* World = FindOpeningTestWorld();
            if (World)
            {
                auto* Campaign = Cast<AWarlockStoryCampaignController>(World->GetFirstPlayerController());
                if (bRequestedDungeon && !bReturning && World->GetMapName()==TEXT("L_BlackDawnOpening"))
                {
                    auto* Intro=Cast<AWarlockStoryOpeningController>(World->GetFirstPlayerController());
                    if (Intro && !Intro->IsAtTitle() && !bSawPrologue)
                    {
                        bSawPrologue=true;
                        Test.TestTrue(TEXT("Film follows creation and spell selection"),bPreparedCampaign);
                        if (FParse::Param(FCommandLine::Get(),TEXT("TestSkipPrologue")))
                        {
                            TArray<UUserWidget*> Films;
                            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Films,UWarlockStoryOpeningWidget::StaticClass());
                            CastChecked<UButton>(Films[0]->GetWidgetFromName(TEXT("SkipOpening")))->OnClicked.Broadcast();
                        }
                    }
                }
                if (VistaStart>0.)
                {
                    if (FPlatformTime::Seconds()>VistaStart+10.) { Test.AddError(TEXT("Exterior walk timed out")); return true; }
                    if (!Campaign || !Campaign->GetPawn()) return false;
                    APawn* Walker=Campaign->GetPawn();
                    const FVector At=Walker->GetActorLocation();
                    Campaign->SetControlRotation(FRotator(-6.,0.,0.));
                    if (!bArch && At.X>1030.)
                    {
                        TakePresentationScreenshot(TEXT("PassageArch.png"));
                        bArch=true;
                    }
                    if (At.X<2150.) Walker->AddMovementInput(FVector::ForwardVector);
                    else if (!bVista)
                    {
                        Test.TestTrue(TEXT("Walking from stairs to solid meadow"),At.Z>140 && At.Z<330);
                        TakePresentationScreenshot(TEXT("PassageMeadow.png"));
                        bVista=true;
                    }
                    else return true;
                    return false;
                }
                if (bReturning)
                {
                    if (FPlatformTime::Seconds()>Deadline) { Test.AddError(TEXT("Menu return timed out")); return true; }
                    if (!bSelectedCharacters && World->GetMapName()==TEXT("L_BlackDawnOpening"))
                    {
                        TArray<UUserWidget*> Titles;
                        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Titles,UWarlockStoryOpeningWidget::StaticClass());
                        if (Titles.IsEmpty()) return false;
                        Test.TestFalse(TEXT("Title is unpaused"),UGameplayStatics::IsGamePaused(World));
                        CastChecked<UButton>(Titles[0]->GetWidgetFromName(TEXT("BeginStory")))->OnClicked.Broadcast();
                        bSelectedCharacters=true;
                    }
                    if (bSelectedCharacters && Campaign && World->GetMapName()==TEXT("L_CampaignSetup"))
                    {
                        TArray<UUserWidget*> Menus;
                        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Menus,UWarlockStoryCampaignMenu::StaticClass());
                        if (Menus.IsEmpty()) return false;
                        UWarlockStoryCampaignSave* Saved=nullptr;
                        Test.TestTrue(TEXT("Return persisted latest gate and binding"),
                            WarlockStoryCampaignStore::Read(RehearsalSlot,Saved)==EWarlockStoryCampaignSlot::Ready
                            && Saved && Saved->EntityId==Bond && Saved->StoryGates.Contains(TEXT("Practice.MenuReturn")));
                        FText Failure;
                        const FName Other=Bond==TEXT("CrimsonSovereign") ? TEXT("UnboundVoid") : TEXT("CrimsonSovereign");
                        Test.TestTrue(TEXT("Different character can occupy another slot"),
                            !Campaign->HasCampaign() && Campaign->CreateCampaign(0,TEXT("Second traveller"),Other,Failure,TEXT("Miner"))
                            && Campaign->GetActiveSlot()==0);
                        return true;
                    }
                    return false;
                }
                if (Campaign && !bRequestedDungeon && World->GetMapName() == TEXT("L_CampaignSetup"))
                {
                    if (!bPreparedCampaign)
                    {
                        return RequestDungeon(*Campaign);
                    }
                    const double Now = FPlatformTime::Seconds();
                    if (Now < FinishTravelAfter)
                    {
                        return false;
                    }
                    if (!bCapturedSetup)
                    {
                        TakePresentationScreenshot(TEXT("CampaignSetupPreview.png"));
                        bCapturedSetup = true;
                        FinishTravelAfter = Now + 0.25;
                        return false;
                    }
                    return FinishDungeonTravel(*Campaign);
                }
                if (bRequestedDungeon && Campaign && Campaign->GetPawn() && Campaign->IsAwakening()
                    && FPlatformTime::Seconds() < Deadline)
                {
                    APawn* Pawn = Campaign->GetPawn();
                    if (FVillageRoute::InVillage(World))
                    {
                        if (!bSawPrologue) { Test.AddError(TEXT("Village reached without prologue")); return true; }
                        return WalkVillage(*Campaign,*Pawn);
                    }
                    const FString Prompt = Campaign->AwakeningPrompt();
                    if (Prompt.StartsWith(TEXT("Tend")))
                    {
                        if (!bWalked)
                        {
                            Campaign->TendBrazier();
                            Test.TestEqual(TEXT("Cannot light from afar"),Campaign->AwakeningPrompt(),Prompt);
                            bWalked = true;
                        }
                        Pawn->AddMovementInput(FVector::ForwardVector);
                    }
                    else if (Prompt.StartsWith(TEXT("Interact")))
                    {
                        if (!LightAt)
                        {
                            TakePresentationScreenshot(TEXT("Watch.png"));
                            LightAt = FPlatformTime::Seconds()+.55;
                        }
                        if (FPlatformTime::Seconds() > LightAt)
                            Campaign->InputKey(FInputKeyEventArgs(nullptr, IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(),
                                UWarlockStoryInputBindings::GetBoundKey(Campaign, UWarlockStoryInputBindings::InteractMapping), IE_Pressed, 1.f, false, FPlatformTime::Cycles64()));
                    }
                    else if (Prompt.StartsWith(TEXT("An attacker"))) bAttack = true;
                    else if (Prompt.StartsWith(TEXT("Awakening")) && !bMagic)
                    {
                        if (!ImpactAt) ImpactAt = FPlatformTime::Seconds()+.23;
                        if (FPlatformTime::Seconds() < ImpactAt) return false;
                        Test.TestTrue(TEXT("Reflex stays in view"), Campaign->GetControlRotation().Vector().X > .9);
                        TakePresentationScreenshot(bVoid ? TEXT("VoidAwakening.png") : bBlood ? TEXT("BloodAwakening.png") : TEXT("Manifestation.png"));
                        bMagic = true;
                    }
                    if (Pawn->GetActorLocation().Z < -120) bFell = true;
                    return false;
                }
                if (bRequestedDungeon && Campaign && Campaign->GetPawn() && Campaign->GetPawn()->HasActorBegunPlay()
                    && FVillageRoute::InDungeon(World))
                {
                    if (FParse::Param(FCommandLine::Get(), TEXT("WarlockPresentationShots")))
                    {
                        const double Now = FPlatformTime::Seconds();
                        if (!DungeonShotAt) DungeonShotAt = Now + 2.0;
                        if (Now < DungeonShotAt) return false;
                        if (!bCapturedDungeon)
                        {
                            TakePresentationScreenshot(TEXT("DungeonFirstPerson.png"));
                            bCapturedDungeon = true;
                            DungeonShotAt = Now + 0.45;
                            return false;
                        }
                    }
                    if (bPortrait && !bAltarView)
                    {
                        Campaign->SetControlRotation(FRotator(-16,-49,0));
                        DungeonShotAt=FPlatformTime::Seconds()+.5;
                        bAltarView=true;
                        return false;
                    }
                    if (bAltarView && !bAltarShot)
                    {
                        TakePresentationScreenshot(TEXT("CarvedAltar.png"));
                        DungeonShotAt=FPlatformTime::Seconds()+.3;
                        bAltarShot=true;
                        return false;
                    }
                    if (bAltarShot && !bStandView)
                    {
                        const FVector Stand( -170,-175,98 );
                        Campaign->SetControlRotation((Stand-Campaign->GetPawn()->GetPawnViewLocation()).Rotation());
                        DungeonShotAt=FPlatformTime::Seconds()+.5;
                        bStandView=true;
                        return false;
                    }
                    if (bStandView && !bStandShot)
                    {
                        TakePresentationScreenshot(TEXT("CryptDisplay.png"));
                        DungeonShotAt=FPlatformTime::Seconds()+.3;
                        bStandShot=true;
                        return false;
                    }
                    if (bAltarShot && !PauseAt) Campaign->SetControlRotation(FRotator::ZeroRotator);
                    if (!PauseAt)
                    {
                        const auto Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
                        Campaign->InputKey(FInputKeyEventArgs(nullptr, Device, EKeys::Escape, IE_Pressed,
                            1.f, false, FPlatformTime::Cycles64()));
                        PauseAt = FPlatformTime::Seconds() + .45;
                        return false;
                    }
                    if (FPlatformTime::Seconds() < PauseAt) return false;
                    TArray<UUserWidget*> Panels;
                    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Panels, UWarlockStoryAudioOptions::StaticClass());
                    if (!Test.TestTrue(TEXT("Esc pauses the standalone dungeon"), Panels.Num() == 1 && UGameplayStatics::IsGamePaused(World))) return true;
                    if (!bPauseShot)
                    {
                        TakePresentationScreenshot(TEXT("DungeonPause.png"));
                        PauseAt = FPlatformTime::Seconds() + .25;
                        bPauseShot = true;
                        return false;
                    }
                    auto* Resume = Cast<UButton>(Panels[0]->GetWidgetFromName(TEXT("ResumeGame")));
                    auto* Options = Cast<UButton>(Panels[0]->GetWidgetFromName(TEXT("PauseOptions")));
                    if (!Test.TestTrue(TEXT("Pause offers resume and sound"), Resume && Options)) return true;
                    Options->OnClicked.Broadcast();
                    Panels.Reset();
                    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Panels, UWarlockStoryAudioOptions::StaticClass());
                    UButton* Back = nullptr;
                    for (auto* Panel : Panels)
                        if (auto* Button = Cast<UButton>(Panel->GetWidgetFromName(TEXT("OptionsBack")))) Back = Button;
                    if (!Test.TestNotNull(TEXT("Sound options opened from pause"), Back)) return true;
                    Back->OnClicked.Broadcast();
                    Test.TestTrue(TEXT("Back keeps the dungeon paused"), UGameplayStatics::IsGamePaused(World));
                    Resume->OnClicked.Broadcast();
                    Test.TestFalse(TEXT("Resume restores play"), UGameplayStatics::IsGamePaused(World) || Campaign->bShowMouseCursor);
                    VerifyArrival(*Campaign);
                    if (FParse::Param(FCommandLine::Get(),TEXT("TestDaybreak")))
                    {
                        Test.TestEqual(TEXT("Dedicated tutorial"),World->GetMapName(),FString(TEXT("L_FirstPassage")));
                        TArray<AActor*> Guards;
                        UGameplayStatics::GetAllActorsWithTag(World,TEXT("PassageGuard"),Guards);
                        Test.TestEqual(TEXT("Two gallery opponents"),Guards.Num(),2);
                        Test.TestTrue(TEXT("Tutorial starts on arrival"),Campaign->GetPlayerState<AWarlockStoryPlayerState>()->HasStoryGate(AWarlockStoryCampaignController::TutorialStartedGate));
                        Test.TestTrue(TEXT("Place after the locked exit for isolated walk"),Campaign->GetPawn()->TeleportTo(FVector(732,630,122),FRotator::ZeroRotator));
                        VistaStart=FPlatformTime::Seconds();
                        return false;
                    }
                    if (!FParse::Param(FCommandLine::Get(),TEXT("TestMenuReturn"))) return true;
                    Campaign->GetPlayerState<AWarlockStoryPlayerState>()->SetStoryGate(TEXT("Practice.MenuReturn"),true);
                    UWarlockStoryAudioOptions::Open(Campaign,nullptr,nullptr,true);
                    Panels.Reset();
                    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Panels,UWarlockStoryAudioOptions::StaticClass());
                    if (!Test.TestEqual(TEXT("Reopened pause"),Panels.Num(),1)) return true;
                    auto* ReturnButton=CastChecked<UButton>(Panels[0]->GetWidgetFromName(TEXT("ReturnToMainMenu")));
                    FGuid Run;
                    if (!WarlockStoryCampaignStore::TryGetIsolatedProfile(Run)) return true;
                    const FString LockPath=FPaths::ProjectSavedDir()/TEXT("Automation/CampaignProfiles")/Run.ToString()
                        /FString::Printf(TEXT("Campaign%d.sav.lock"),RehearsalSlot+1);
                    {
                        TUniquePtr<IFileHandle> Lock(FPlatformFileManager::Get().GetPlatformFile().OpenWrite(*LockPath,true,false));
                        if (!Test.TestTrue(TEXT("Locked disposable slot"),Lock.IsValid())) return true;
                        ReturnButton->OnClicked.Broadcast();
                        if (!Test.TestTrue(TEXT("Save failure retains the paused menu"),
                            UGameplayStatics::IsGamePaused(World) && Panels[0]->IsInViewport())) return true;
                    }
                    ReturnButton->OnClicked.Broadcast();
                    bReturning=true;
                    return false;
                }
            }
            if (FPlatformTime::Seconds() > Deadline)
            {
                Test.AddError(TEXT("The opt-in opening, setup and dungeon transition did not finish."));
                return true;
            }
            return false;
        }

    private:
        bool WalkVillage(AWarlockStoryCampaignController& PC, APawn& Hero)
        {
            const int32 Stage=PC.IntroStage();
            UWorld* World=PC.GetWorld();
            const double T=World->GetTimeSeconds();
            const FVector P=Hero.GetActorLocation();
            if (Stage!=PriorStage)
            {
                UE_LOG(LogTemp,Display,TEXT("Village test stage %d %s"),Stage,*P.ToString());
                PriorStage=Stage;
                Mark=T;
            }
            if (Stage==0) return false;
            if (Stage==7)
            {
                if (T-Mark>.55)
                    PC.InputKey(FInputKeyEventArgs(nullptr,IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(),
                        UWarlockStoryInputBindings::GetBoundKey(&PC,UWarlockStoryInputBindings::InteractMapping),IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
                return false;
            }
            if (Stage==1 && !bWalked)
            {
                if (T-Mark<1.) return false;
                PC.InputKey(FInputKeyEventArgs(nullptr,IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(),
                    UWarlockStoryInputBindings::GetBoundKey(&PC,UWarlockStoryInputBindings::InteractMapping),IE_Released,0.f,false,FPlatformTime::Cycles64()));
                bWalked=true;
                Test.TestTrue(TEXT("No village spell grants"),CastChecked<AWarlockStoryCharacter>(&Hero)->GetSpellcasting()->GetAvailableSpells().IsEmpty());
                Test.TestTrue(TEXT("Profession selects the expected village"),PC.VillageName()==Expected && PC.ProfessionName()==Job);
                PC.TendBrazier();
                Test.TestEqual(TEXT("Help requires proximity"),PC.IntroStage(),1);
                TakePresentationScreenshot(TEXT("VillageStart.png"));
            }
            if (Stage==1)
            {
                if (T-Mark<1.6) return false;
                if (!Overhead)
                {
                    Overhead=World->SpawnActor<ACameraActor>(FVector(3000,0,5900),FRotator(-90,-90,0));
                    PC.SetViewTarget(Overhead);
                    return false;
                }
                if (T-Mark<2.3) return false;
                if (!bTop)
                {
                    TakePresentationScreenshot(TEXT("VillagePlan.png"));
                    bTop=true;
                    return false;
                }
                if (T-Mark<2.8) return false;
                if (PC.GetViewTarget()!=&Hero) PC.SetViewTarget(&Hero);
                if (P.X<440.) Hero.AddMovementInput(FVector::ForwardVector);
                else if (!bPortrait && FParse::Param(FCommandLine::Get(),TEXT("WarlockPresentationShots")))
                {
                    TakePresentationScreenshot(TEXT("VillagePortrait.png"));
                    bPortrait=true;
                }
                else PC.InputKey(FInputKeyEventArgs(nullptr,IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(),
                    UWarlockStoryInputBindings::GetBoundKey(&PC,UWarlockStoryInputBindings::InteractMapping),IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
            }
            if (Stage==2)
            {
                if (P.X<4000.) Hero.AddMovementInput(FVector::ForwardVector);
                if (!bTrailShot && P.X>2450.) { TakePresentationScreenshot(TEXT("VillageEscort.png")); bTrailShot=true; }
            }
            if (Stage==3)
            {
                if (!SceneFrame) { SceneFrame=GFrameCounter; SceneTime=FPlatformTime::Seconds(); }
                if (T-Mark>1.1 && !bAttack)
                {
                    Test.TestTrue(TEXT("Isolated robbery camera"),P.X>3800 && PC.GetViewTarget()->ActorHasTag(TEXT("SceneCamera")));
                    TakePresentationScreenshot(TEXT("VillageRobbery.png"));
                    bAttack=true;
                }
                if (T-Mark>1.92 && !bKnife) { TakePresentationScreenshot(TEXT("PassageStrike.png")); bKnife=true; }
                if (T-Mark>4.99 && !bRush) { TakePresentationScreenshot(TEXT("PassageRush.png")); bRush=true; }
                if (T-Mark>7.0 && !bFallShot)
                {
                    TakePresentationScreenshot(TEXT("VillageFallPose.png"));
                    bFallShot=true;
                }
                if (T-Mark>5.45 && !bMagic)
                {
                    TakePresentationScreenshot(TEXT("VillageBurst.png"));
                    bMagic=true;
                }
            }
            if (Stage==4 && T-Mark>.6)
            {
                if (!bFlee)
                {
                    Test.TestTrue(TEXT("First person returns before flight"),PC.GetViewTarget()==&Hero);
                    TakePresentationScreenshot(TEXT("VillageEscape.png"));
                    if (SceneFrame)
                        Test.AddInfo(FString::Printf(TEXT("Robbery and blend %.1f FPS (%llu frames, %.3f seconds)"),
                            double(GFrameCounter-SceneFrame)/(FPlatformTime::Seconds()-SceneTime),static_cast<unsigned long long>(GFrameCounter-SceneFrame),FPlatformTime::Seconds()-SceneTime));
                    bFlee=true;
                }
                // The cinematic must reach the collapse without player input.
            }
            if (Stage==5 && !bCrack && T-Mark>.56)
            {
                TakePresentationScreenshot(TEXT("PassageCrack.png"));
                bCrack=true;
            }
            if (Stage==5 && !bDrop && P.Z<58)
            {
                TakePresentationScreenshot(TEXT("PassageDrop.png"));
                bDrop=true;
            }
            if (Stage==5 && P.Z<-90) bFell=true;
            return false;
        }

        bool RequestDungeon(AWarlockStoryCampaignController& Campaign)
        {
            TArray<UUserWidget*> Menus;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(&Campaign, Menus, UWarlockStoryCampaignMenu::StaticClass());
            if (Menus.IsEmpty())
            {
                return false;
            }
            auto* Menu = Menus[0];
            auto* Slots = Cast<UComboBoxString>(Menu->GetWidgetFromName(TEXT("CampaignSlots")));
            auto* Entities = Cast<UComboBoxString>(Menu->GetWidgetFromName(TEXT("CampaignEntities")));
            auto* Name = Cast<UEditableTextBox>(Menu->GetWidgetFromName(TEXT("CampaignName")));
            auto* Create = Cast<UButton>(Menu->GetWidgetFromName(TEXT("CreateCampaignButton")));
            auto* Enter = Cast<UButton>(Menu->GetWidgetFromName(TEXT("EnterDungeonRehearsalButton")));
            auto* CharacterImage = Cast<UImage>(Menu->GetWidgetFromName(TEXT("CharacterPreview")));
            auto* Portrait = Cast<UImage>(Menu->GetWidgetFromName(TEXT("AncientEntityPortrait")));
            auto* State = Campaign.GetPlayerState<AWarlockStoryPlayerState>();
            const auto* Binding = State ? State->FindEntity(Bond) : nullptr;
            if (!Test.TestTrue(TEXT("Campaign Setup exposes the standard creation controls and rehearsal action"),
                Slots && Entities && Name && Create && Enter && Binding))
            {
                return true;
            }
            Test.TestTrue(TEXT("Campaign Setup shows a Blender character portrait"), CharacterImage
                && GetNameSafe(CharacterImage->GetBrush().GetResourceObject()) == TEXT("T_AccursedPortrait"));
            if (FParse::Param(FCommandLine::Get(), TEXT("WarlockPresentationShots")))
            {
                auto* SaveControl = Cast<UButton>(Menu->GetWidgetFromName(TEXT("SaveCampaignButton")));
                Test.TestTrue(TEXT("Campaign Setup binds the original Blender button surfaces and hover images"),
                    GetNameSafe(Create->GetStyle().Normal.GetResourceObject()) == TEXT("T_SetupButton_Primary")
                    && GetNameSafe(Create->GetStyle().Hovered.GetResourceObject()) == TEXT("T_SetupButton_PrimaryHover")
                    && SaveControl && GetNameSafe(SaveControl->GetStyle().Normal.GetResourceObject()) == TEXT("T_SetupButton_Secondary")
                    && GetNameSafe(SaveControl->GetStyle().Hovered.GetResourceObject()) == TEXT("T_SetupButton_SecondaryHover"));
            }
            Test.TestEqual(TEXT("The route is hidden until a campaign is selected"), Enter->GetVisibility(), ESlateVisibility::Collapsed);
            Slots->SetSelectedIndex(RehearsalSlot);
            Name->SetText(FText::FromString(CharacterName));
            Name->OnTextChanged.Broadcast(Name->GetText());
            const auto* Preview = Cast<UTextBlock>(Menu->GetWidgetFromName(TEXT("CharacterPreviewName")));
            Test.TestTrue(TEXT("Portrait name matches input"), Preview
                && Preview->GetText().ToString() == CharacterName);
            if (FParse::Param(FCommandLine::Get(), TEXT("WarlockPresentationShots")))
            {
                if (!CreationAt) CreationAt = FPlatformTime::Seconds() + .55;
                if (FPlatformTime::Seconds() < CreationAt) return false;
                if (!bCreationShot)
                {
                    TakePresentationScreenshot(TEXT("CampaignCreation.png"));
                    bCreationShot = true;
                    CreationAt = FPlatformTime::Seconds() + .2;
                    return false;
                }
            }
            const FString Choice = Binding->DisplayName.ToString();
            const int32 CardIndex = Entities->FindOptionIndex(Choice);
            auto* Card = Cast<UButton>(Menu->GetWidgetFromName(FName(*FString::Printf(TEXT("BondChoice%d"), CardIndex))));
            if (Test.TestNotNull(TEXT("Entity portrait offers a selectable bond"), Card))
            {
                Card->OnClicked.Broadcast();
                Test.TestEqual(TEXT("Portrait selects the correct entity"), Entities->GetSelectedOption(), Choice);
            }
            Test.TestTrue(TEXT("Portrait click alone enables binding"),Create->GetIsEnabled());
            Test.TestTrue(TEXT("Browsing the entity updates its portrait"), Portrait && Portrait->GetBrush().GetResourceObject()
                && GetNameSafe(Portrait->GetBrush().GetResourceObject()) == FString(TEXT("T_EntityPreview_")) + Bond.ToString());
            if (FParse::Param(FCommandLine::Get(),TEXT("WarlockVillages")))
            {
                auto* Jobs=Cast<UComboBoxString>(Menu->GetWidgetFromName(TEXT("CampaignProfession")));
                if (!Test.TestNotNull(TEXT("Village profession picker"),Jobs)) return true;
                Test.TestEqual(TEXT("Seven approved professions"),Jobs->GetOptionCount(),7);
                const TCHAR* Names[]={TEXT("Farmer"),TEXT("Woodcutter"),TEXT("Carpenter"),TEXT("Blacksmith"),TEXT("Miner"),TEXT("Herbalist"),TEXT("Fisherman")};
                int32 Checked=0;
                for (int32 I=0; I<7; ++I)
                {
                    Jobs->SetSelectedOption(Names[I]);
                    const auto* Route=FVillageRoute::Find(FName(*Jobs->GetSelectedOption()));
                    const FName Village=I<3?TEXT("Briarhaven"):I<5?TEXT("Stonebrook"):TEXT("Mistwood");
                    for (const TCHAR* ChoiceName:{TEXT("UnboundVoid"),TEXT("WitheredKing"),TEXT("CrimsonSovereign")})
                    {
                        const auto* Option=State->FindEntity(ChoiceName);
                        if (Test.TestTrue(*FString::Printf(TEXT("%s / %s"),Names[I],ChoiceName),
                            Route && Route->Village==Village && Option && Entities->FindOptionIndex(Option->DisplayName.ToString())!=INDEX_NONE))
                            ++Checked;
                    }
                }
                Test.AddInfo(FString::Printf(TEXT("Profession and bond combinations checked: %d"),Checked));
                auto* Next=CastChecked<UButton>(Menu->GetWidgetFromName(TEXT("NextOrigin")));
                for (int32 I=0; I<Jobs->GetOptionCount() && Jobs->GetSelectedOption()!=Job.ToString(); ++I)
                    Next->OnClicked.Broadcast();
                Test.TestEqual(TEXT("Origin arrows select the profession"),Jobs->GetSelectedOption(),Job.ToString());
            }
            Create->OnClicked.Broadcast();
            if (!Test.TestTrue(TEXT("The isolated rehearsal route is available after creation"),
                Campaign.CanEnterDungeonRehearsal() && Enter->GetVisibility() == ESlateVisibility::Visible))
            {
                return true;
            }
            auto* SpellSlots = Cast<UComboBoxString>(Menu->GetWidgetFromName(TEXT("CampaignSpellSlot")));
            auto* Spells = Cast<UComboBoxString>(Menu->GetWidgetFromName(TEXT("CampaignSpellChoice")));
            auto* Assign = Cast<UButton>(Menu->GetWidgetFromName(TEXT("EquipCampaignSpellButton")));
            auto* Pawn = Cast<AWarlockStoryCharacter>(Campaign.GetPawn());
            if (Test.TestTrue(TEXT("The active campaign exposes its allowed starter spells"), !SpellSlots && Spells
                && Spells->GetOptionCount() > 0 && Assign && Pawn))
            {
                Spells->SetSelectedOption(SpellName);
                Assign->OnClicked.Broadcast();
                const auto* Spell = Pawn->GetSpellcasting()->GetPrimarySpell();
                Test.TestTrue(TEXT("Assigning a starter spell through the panel changes the live slot"),
                    Spell && Spell->DisplayName.ToString() == Spells->GetSelectedOption());
            }

            bPreparedCampaign = true;
            if (FParse::Param(FCommandLine::Get(), TEXT("WarlockPresentationShots")))
            {
                FinishTravelAfter = FPlatformTime::Seconds() + 0.75;
                return false;
            }
            return FinishDungeonTravel(Campaign);
        }

        bool FinishDungeonTravel(AWarlockStoryCampaignController& Campaign)
        {
            if (!Campaign.NeedsAwakening()) Campaign.BeginTutorialTrial();
            TArray<UUserWidget*> Menus;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(&Campaign,Menus,UWarlockStoryCampaignMenu::StaticClass());
            if (!Test.TestEqual(TEXT("One campaign panel"),Menus.Num(),1)) return true;
            auto* Start=CastChecked<UButton>(Menus[0]->GetWidgetFromName(TEXT("EnterDungeonRehearsalButton")));
            Start->OnClicked.Broadcast();
            bRequestedDungeon=!Campaign.CanEnterDungeonRehearsal();
            if (!Test.TestTrue(TEXT("Start campaign button requests travel"),bRequestedDungeon)) return true;
            return false;
        }

        void VerifyArrival(AWarlockStoryCampaignController& Campaign)
        {
            const auto* State = Campaign.GetPlayerState<AWarlockStoryPlayerState>();
            const auto* Pawn = Cast<AWarlockStoryCharacter>(Campaign.GetPawn());
            const auto* Starter = Pawn ? Pawn->GetSpellcasting()->GetPrimarySpell() : nullptr;
            Test.TestEqual(TEXT("The handoff loads the chosen slot"), Campaign.GetActiveSlot(), RehearsalSlot);
            Test.TestTrue(TEXT("The handoff restores the name, permanent binding and saved practice progress"), State
                && State->GetPlayerName() == CharacterName && State->GetAncientEntity()
                && State->GetAncientEntity()->EntityId == Bond
                && (FParse::Param(FCommandLine::Get(), TEXT("WarlockAwakening"))
                    ? bWalked && bAttack && bMagic && bFell && State->HasStoryGate(TEXT("RehearsalAwakened"))
                    : State->HasStoryGate(AWarlockStoryCampaignController::TutorialStartedGate)));
            if (FParse::Param(FCommandLine::Get(),TEXT("WarlockVillages")))
                Test.TestTrue(TEXT("Intro and profession persisted into dungeon"), bFlee && bTrailShot && Campaign.ProfessionName()==Job
                    && State && State->HasStoryGate(TEXT("Intro.DayWork")) && State->HasStoryGate(TEXT("Intro.Manifested")) && State->HasStoryGate(TEXT("Intro.HelpAccepted")));
            Test.TestTrue(TEXT("The loaded character has the selected starter"), Starter && Starter->CatalogueId == SpellId);
            if (bFlee && Pawn && Starter)
            {
                auto* Resources=Pawn->GetResources();
                const float Before=Resources->GetMana();
                Pawn->GetSpellcasting()->CastSlot(EWarlockStorySpellSlot::LeftHand);
                Test.TestTrue(TEXT("Controlled casting spends mana inside the dungeon"), Resources->GetMana()<Before);
            }
            Test.TestFalse(TEXT("Dungeon arrival cannot recurse into the same travel action"), Campaign.CanEnterDungeonRehearsal());
            TArray<UUserWidget*> Menus;
            UWidgetBlueprintLibrary::GetAllWidgetsOfClass(&Campaign, Menus, UWarlockStoryCampaignMenu::StaticClass());
            Test.TestTrue(TEXT("The dungeon player can play without a second setup prompt"), Menus.IsEmpty());
        }

        static constexpr int32 RehearsalSlot = 1;
        const bool bVoid = FParse::Param(FCommandLine::Get(), TEXT("TestVoidBond"));
        const bool bBlood = FParse::Param(FCommandLine::Get(), TEXT("TestBloodBond"));
        const FName Bond = bVoid ? TEXT("UnboundVoid") : bBlood ? TEXT("CrimsonSovereign") : TEXT("WitheredKing");
        const FString SpellName = bVoid ? TEXT("Void Bolt") : bBlood ? TEXT("Blood Lance") : TEXT("Soul Strike");
        const FName SpellId = bVoid ? TEXT("VoidBolt") : bBlood ? TEXT("BloodLance") : TEXT("SoulStrike");
        const FString CharacterName = bVoid ? TEXT("Rehearsal Void") : bBlood ? TEXT("Rehearsal Blood") : TEXT("Rehearsal Withered");
        FAutomationTestBase& Test;
        double Deadline;
        double FinishTravelAfter = 0.0;
        const FName Job=FParse::Param(FCommandLine::Get(),TEXT("TestStonebrook")) ? TEXT("Miner") :
            FParse::Param(FCommandLine::Get(),TEXT("TestMistwood")) ? TEXT("Herbalist") : TEXT("Farmer");
        const FName Expected=Job==TEXT("Miner") ? TEXT("Stonebrook") : Job==TEXT("Herbalist") ? TEXT("Mistwood") : TEXT("Briarhaven");
        uint64 SceneFrame=0;
        double SceneTime=0;
        int32 PriorStage=-1;
        double Mark=0;
        bool bTop=false,bFlee=false,bTrailShot=false;
        ACameraActor* Overhead=nullptr;
        double LightAt = 0, ImpactAt = 0;
        bool bWalked = false, bAttack = false, bMagic = false, bFell = false;
        bool bReturning=false, bSelectedCharacters=false;
        double VistaStart=0.;
        bool bCrack=false,bDrop=false;
        bool bSawPrologue=false;
        bool bArch=false,bVista=false,bKnife=false,bRush=false;
        bool bPreparedCampaign = false;
        double CreationAt = 0, PauseAt = 0;
        bool bCreationShot = false, bPauseShot = false;
        double DungeonShotAt = 0.0;
        bool bCapturedDungeon = false;
        bool bCapturedSetup = false;
        bool bPortrait=false,bAltarView=false,bAltarShot=false,bStandView=false,bStandShot=false,bFallShot=false;
        bool bRequestedDungeon = false;
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStorySoundOptionsTest, "WarlockStory.Opening.SoundOptions",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStorySoundOptionsTest::RunTest(const FString& Parameters)
{
    auto* World = FindOpeningTestWorld();
    if (!World || !FParse::Param(FCommandLine::Get(), TEXT("WarlockAudioTest"))) return false;
    TArray<UUserWidget*> Widgets;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UWarlockStoryOpeningWidget::StaticClass());
    if (Widgets.Num() != 1) return false;
    auto* Open = Cast<UButton>(Widgets[0]->GetWidgetFromName(TEXT("AudioOptions")));
    if (!TestNotNull(TEXT("Options on title"), Open)) return false;
    Open->OnClicked.Broadcast();
    Widgets.Reset();
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UWarlockStoryAudioOptions::StaticClass());
    if (!TestEqual(TEXT("Options overlay"), Widgets.Num(), 1)) return false;
    auto* Panel = Widgets[0];
    auto* Master = Cast<USlider>(Panel->GetWidgetFromName(TEXT("Master")));
    auto* Music = Cast<USlider>(Panel->GetWidgetFromName(TEXT("Music")));
    auto* Effects = Cast<USlider>(Panel->GetWidgetFromName(TEXT("Effects")));
    auto* Reset = Cast<UButton>(Panel->GetWidgetFromName(TEXT("Defaults")));
    auto* Preview = Cast<UButton>(Panel->GetWidgetFromName(TEXT("PreviewCue")));
    auto* Back = Cast<UButton>(Panel->GetWidgetFromName(TEXT("OptionsBack")));
    if (!TestTrue(TEXT("All controls present"), Master && Music && Effects && Reset && Preview && Back)) return false;
    using Audio = UWarlockStoryAudioOptions;
    Reset->OnClicked.Broadcast();
    TestTrue(TEXT("Quieter startup gain"), FMath::IsNearlyEqual(Audio::MusicGain(), .084f));
    Master->SetValue(0);
    Master->OnValueChanged.Broadcast(0);
    TestTrue(TEXT("Master mutes both"), Audio::MusicGain() == 0 && Audio::EffectsGain() == 0);
    Master->SetValue(.25f);
    Music->SetValue(0);
    Music->OnValueChanged.Broadcast(0);
    TestTrue(TEXT("Music mutes independently"), Audio::MusicGain() == 0 && Audio::EffectsGain() > 0);
    Music->SetValue(.4f);
    Effects->SetValue(0);
    Effects->OnValueChanged.Broadcast(0);
    TestTrue(TEXT("Effects mute independently"), Audio::EffectsGain() == 0 && FMath::IsNearlyEqual(Audio::MusicGain(), .08f));
    Reset->OnClicked.Broadcast();
    Preview->OnClicked.Broadcast();
    TakePresentationScreenshot(TEXT("SoundOptions.png"));
    ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Master, Back, Open, World, End = FPlatformTime::Seconds() + 1.7](){
        if (FPlatformTime::Seconds() < End) return false;
        Master->SetValue(.23f);
        Master->OnValueChanged.Broadcast(.23f);
        Back->OnClicked.Broadcast();
        Open->OnClicked.Broadcast();
        TArray<UUserWidget*> Panels;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Panels, UWarlockStoryAudioOptions::StaticClass());
        if (!TestEqual(TEXT("Panel reopens"), Panels.Num(), 1)) return true;
        auto* Slider = Cast<USlider>(Panels[0]->GetWidgetFromName(TEXT("Master")));
        TestTrue(TEXT("Reopened slider retains level"), Slider && FMath::RoundToInt(Slider->GetValue() * 100.f) == 23);
        CastChecked<UButton>(Panels[0]->GetWidgetFromName(TEXT("Defaults")))->OnClicked.Broadcast();
        CastChecked<UButton>(Panels[0]->GetWidgetFromName(TEXT("OptionsBack")))->OnClicked.Broadcast();
        return true;
    }));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryDemoArena, "WarlockStory.Opening.Arena",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryDemoArena::RunTest(const FString& Parameters)
{
    auto* World = FindOpeningTestWorld();
    if (!World) return false;
    TArray<UUserWidget*> Widgets;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UWarlockStoryOpeningWidget::StaticClass());
    if (!TestEqual(TEXT("Title visible"), Widgets.Num(), 1)) return false;
    auto* Arena = Cast<UButton>(Widgets[0]->GetWidgetFromName(TEXT("PracticeArena")));
    if (!TestNotNull(TEXT("Arena button"), Arena)) return false;
    Arena->OnClicked.Broadcast();
    ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Deadline = FPlatformTime::Seconds() + 30.0]() {
        auto* Game = FindOpeningTestWorld();
        if (Game && Game->GetMapName() == TEXT("L_ArcaneTestingGrounds") && Game->GetFirstPlayerController()
            && Game->GetFirstPlayerController()->GetPawn()) return true;
        if (FPlatformTime::Seconds() < Deadline) return false;
        AddError(TEXT("No arena pawn after title travel"));
        return true;
    }));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryTitleScreen, "WarlockStory.Opening.Title",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryTitleScreen::RunTest(const FString& Parameters)
{
    auto* World = FindOpeningTestWorld();
    if (!World) return false;
    TArray<UUserWidget*> Widgets;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UWarlockStoryOpeningWidget::StaticClass());
    if (!TestEqual(TEXT("Title visible"), Widgets.Num(), 1)) return false;
    auto* Select = Cast<UButton>(Widgets[0]->GetWidgetFromName(TEXT("BeginStory")));
    if (!TestNotNull(TEXT("Characters shortcut"), Select)) return false;
    TakePresentationScreenshot(TEXT("WarlockTitle.png"));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.4f));
    ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Select]() {
        if (IsValid(Select)) Select->OnClicked.Broadcast();
        return true;
    }));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitForCampaignSetupFromOpening(*this));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryOpeningStory, "WarlockStory.Opening.Story",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryOpeningStory::RunTest(const FString& Parameters)
{
    if (VerifyOpeningRoute(*this, false, true))
    {
        ADD_LATENT_AUTOMATION_COMMAND(FWatchOpeningCinematic(*this));
        ADD_LATENT_AUTOMATION_COMMAND(FWaitForCampaignSetupFromOpening(*this));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryOpeningSkip, "WarlockStory.Opening.Skip",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryOpeningSkip::RunTest(const FString& Parameters)
{
    if (VerifyOpeningRoute(*this, true, true))
    {
        ADD_LATENT_AUTOMATION_COMMAND(FWaitForCampaignSetupFromOpening(*this));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryChapterRehearsal, "WarlockStory.Opening.ChapterRehearsal",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryChapterRehearsal::RunTest(const FString& Parameters)
{
    FGuid Profile;
    if (!TestTrue(TEXT("The rehearsal test uses an explicitly isolated save profile"),
        FParse::Param(FCommandLine::Get(), TEXT("WarlockChapterRehearsal")) && WarlockStoryCampaignStore::TryGetIsolatedProfile(Profile)))
    {
        return false;
    }
    if (VerifyOpeningRoute(*this, !FParse::Param(FCommandLine::Get(), TEXT("WarlockAwakening"))))
    {
        ADD_LATENT_AUTOMATION_COMMAND(FChapterRehearsalTravel(*this));
    }
    return true;
}

#endif
