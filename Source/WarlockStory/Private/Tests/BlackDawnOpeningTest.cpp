#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "WarlockStoryAudioOptions.h"
#include "WarlockStoryInputBindings.h"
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

    bool VerifyOpeningRoute(FAutomationTestBase& Test, bool bSkip)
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
        if (!Test.TestTrue(TEXT("Title offers story, characters and the separate practice map"),
            Begin && Begin->IsVisible() && Widgets[0]->GetWidgetFromName(TEXT("Characters"))
            && Widgets[0]->GetWidgetFromName(TEXT("PracticeArena")))) return false;
        Begin->OnClicked.Broadcast();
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
            : Test(InTest), Deadline(FPlatformTime::Seconds() + 100.0) {}

        bool Update() override
        {
            UWorld* World = FindOpeningTestWorld();
            if (World)
            {
                auto* Campaign = Cast<AWarlockStoryCampaignController>(World->GetFirstPlayerController());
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
                    && World->GetMapName() == TEXT("L_DungeonBlockout"))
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
                    return true;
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
            Entities->SetSelectedOption(Choice);
            Entities->OnSelectionChanged.Broadcast(Choice, ESelectInfo::OnMouseClick);
            Test.TestTrue(TEXT("Browsing the entity updates its portrait"), Portrait && Portrait->GetBrush().GetResourceObject()
                && GetNameSafe(Portrait->GetBrush().GetResourceObject()) == FString(TEXT("T_EntityPreview_")) + Bond.ToString());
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
            FText Message;
            bRequestedDungeon = Campaign.EnterDungeonRehearsal(Message);
            if (!bRequestedDungeon)
            {
                Test.AddError(Message.ToString());
                return true;
            }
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
            Test.TestTrue(TEXT("The loaded character has the selected starter"), Starter && Starter->CatalogueId == SpellId);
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
        double LightAt = 0, ImpactAt = 0;
        bool bWalked = false, bAttack = false, bMagic = false, bFell = false;
        bool bPreparedCampaign = false;
        double CreationAt = 0, PauseAt = 0;
        bool bCreationShot = false, bPauseShot = false;
        double DungeonShotAt = 0.0;
        bool bCapturedDungeon = false;
        bool bCapturedSetup = false;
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
    auto* Select = Cast<UButton>(Widgets[0]->GetWidgetFromName(TEXT("Characters")));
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
    if (VerifyOpeningRoute(*this, false))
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
    if (VerifyOpeningRoute(*this, true))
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
