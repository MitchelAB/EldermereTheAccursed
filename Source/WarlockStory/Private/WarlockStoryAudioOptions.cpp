#include "WarlockStoryAudioOptions.h"
#include "WarlockStoryVideoOptions.h"
#include "WarlockStoryCampaignSetup.h"
#include "Misc/PackageName.h"

#include "Blueprint/WidgetTree.h"
#include "Components/AudioComponent.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundWave.h"
#include "WarlockStoryTypography.h"

namespace EldermereAudio
{
    constexpr float Defaults[] = {0.30f, 0.35f, 0.50f};
    const TCHAR* Keys[] = {TEXT("Master"), TEXT("Music"), TEXT("Effects")};

    const TCHAR* Section()
    {
        return FParse::Param(FCommandLine::Get(), TEXT("WarlockAudioTest"))
            ? TEXT("Eldermere.AudioAutomation") : TEXT("Eldermere.Audio");
    }

    float Level(int32 Index)
    {
        float Value = Defaults[Index];
        GConfig->GetFloat(Section(), Keys[Index], Value, GGameUserSettingsIni);
        return FMath::IsFinite(Value) ? FMath::Clamp(Value, 0.f, 1.f) : Defaults[Index];
    }

    USoundWave* Cue(FName School)
    {
        const FString Name = TEXT("A_Cast") + School.ToString();
        return LoadObject<USoundWave>(nullptr, *FString::Printf(
            TEXT("/Game/WarlockStory/Dev/Effects/Audio/%s.%s"), *Name, *Name));
    }
}

float UWarlockStoryAudioOptions::MusicGain()
{
    return 0.8f * EldermereAudio::Level(0) * EldermereAudio::Level(1);
}

float UWarlockStoryAudioOptions::EffectsGain()
{
    return EldermereAudio::Level(0) * EldermereAudio::Level(2);
}

void UWarlockStoryAudioOptions::PlayCue(UObject* Context, FName School)
{
    const float Gain = EffectsGain();
    if (Gain > 0)
    {
        if (auto* Sound = EldermereAudio::Cue(School))
            UGameplayStatics::PlaySound2D(Context, Sound, Gain);
    }
}

void UWarlockStoryAudioOptions::Open(APlayerController* Player, UUserWidget* ReturnTo, UAudioComponent* Music, bool bPauseMenu)
{
    if (!Player || !Player->IsLocalController()) return;
    auto* Panel = CreateWidget<UWarlockStoryAudioOptions>(Player, StaticClass());
    if (!Panel) return;
    Panel->bPauseRoot = bPauseMenu;
    Panel->Previous = ReturnTo;
    if (ReturnTo) ReturnTo->SetIsEnabled(false);
    Panel->Theme = Music;
    Panel->SetIsFocusable(true);
    Panel->AddToPlayerScreen(ReturnTo ? 310 : 300);
    if (!ReturnTo && Player->GetNetMode() == NM_Standalone && !UGameplayStatics::IsGamePaused(Player))
        Panel->bPausedHere = UGameplayStatics::SetGamePaused(Player, true);
    Player->FlushPressedKeys();
    Player->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Panel->TakeWidget()));
    Player->bShowMouseCursor = true;
    Panel->SetKeyboardFocus();
}

TSharedRef<SWidget> UWarlockStoryAudioOptions::RebuildWidget()
{
    if (WidgetTree->RootWidget) return Super::RebuildWidget();
    auto* Background = WidgetTree->ConstructWidget<UBorder>();
    WidgetTree->RootWidget = Background;
    Background->SetBrushColor(FLinearColor(0.003f, 0.002f, 0.004f, 0.86f));
    Background->SetPadding(FMargin(0));
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
    Background->SetContent(Canvas);
    const auto Place = [Canvas](UWidget* Widget, float X, float Y, float W, float H)
    {
        auto* Area = Canvas->AddChildToCanvas(Widget);
        Area->SetAnchors(FAnchors(0.5f, 0.5f));
        Area->SetPosition(FVector2D(X, Y));
        Area->SetSize(FVector2D(W, H));
    };
    const FLinearColor Gold(0.89f, 0.63f, 0.33f);
    const auto Label = [this](const TCHAR* Value, int32 Size, FLinearColor Tint)
    {
        auto* Item = WidgetTree->ConstructWidget<UTextBlock>();
        Item->SetFont(WarlockStoryTypography::Display(Item->GetFont(), Size, 38));
        Item->SetText(FText::FromString(Value));
        Item->SetColorAndOpacity(FSlateColor(Tint));
        return Item;
    };
    auto* Card = WidgetTree->ConstructWidget<UBorder>();
    Card->SetBrushColor(FLinearColor(0.014f, 0.011f, 0.012f));
    Place(Card, -386, -300, 772, 600);
    for (float Y : {-300.f, 298.f})
    {
        auto* Rule = WidgetTree->ConstructWidget<UBorder>();
        Rule->SetBrushColor(Gold * 0.62f);
        Place(Rule, -386, Y, 772, 2);
    }
    if (bPauseRoot)
    {
        const bool bSolo = GetOwningPlayer()->GetNetMode() == NM_Standalone;
        auto* Title = Label(bSolo ? TEXT("Paused") : TEXT("Game menu"), 36, Gold);
        Title->SetJustification(ETextJustify::Center);
        Place(Title, -330, -244, 660, 70);
        const auto Action = [&](FName Id, const TCHAR* Caption, float Y)
        {
            auto* Item = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Id);
            Item->SetBackgroundColor(FLinearColor(.135f,.086f,.048f));
            Item->SetContent(Label(Caption, 19, Gold));
            Place(Item, -182, Y, 364, 64);
            return Item;
        };
        Action(TEXT("ResumeGame"), TEXT("Resume"), -158)->OnClicked.AddDynamic(this, &ThisClass::ClosePanel);
        Action(TEXT("PauseVideo"), TEXT("Display & graphics"), -76)->OnClicked.AddDynamic(this, &ThisClass::ShowVideo);
        Action(TEXT("PauseOptions"), TEXT("Sound options"), 6)->OnClicked.AddDynamic(this, &ThisClass::ShowOptions);
        const auto* Campaign = GetOwningPlayer<AWarlockStoryCampaignController>();
        const bool bSave = Campaign && Campaign->HasCampaign();
        if (bSolo)
        {
            Action(TEXT("ReturnToMainMenu"), TEXT("Return to main menu"), 88)
                ->OnClicked.AddDynamic(this, &ThisClass::ReturnToMainMenu);
        }
        PauseStatus = Label(!bSolo ? TEXT("Online play continues while this menu is open") :
            bSave ? TEXT("Returning saves your character and checkpoint progress.") : TEXT("Esc to resume"), 14, Gold);
        PauseStatus->SetJustification(ETextJustify::Center);
        PauseStatus->SetAutoWrapText(true);
        Place(PauseStatus, -340, 190, 680, 90);
        return Super::RebuildWidget();
    }
    auto* Heading = Label(TEXT("Sound options"), 32, Gold);
    Heading->SetJustification(ETextJustify::Center);
    Place(Heading, -330, -260, 660, 58);
    const TCHAR* Names[] = {TEXT("Master volume"), TEXT("Music & ambience"), TEXT("Sound effects")};
    for (int32 Index = 0; Index < 3; ++Index)
    {
        const float Y = -168.f + Index * 105;
        Place(Label(Names[Index], 18, FLinearColor(0.94f, 0.85f, 0.72f)), -320, Y, 470, 38);
        auto* Readout = Label(TEXT(""), 18, Gold);
        Readout->SetJustification(ETextJustify::Right);
        Place(Readout, 190, Y, 130, 38);
        Values.Add(Readout);
        auto* Control = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass(), FName(EldermereAudio::Keys[Index]));
        Control->SetSliderBarColor(FLinearColor(0.46f, 0.33f, 0.21f));
        Control->SetSliderHandleColor(Gold);
        Control->SetStepSize(0.01f);
        Control->SetValue(EldermereAudio::Level(Index));
        Control->OnValueChanged.AddDynamic(this, &ThisClass::Adjust);
        Controls.Add(Control);
        Place(Control, -320, Y + 36, 640, 36);
    }
    const auto Button = [this, &Place, &Label, Gold](FName Id, const TCHAR* Value, float X)
    {
        auto* Item = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Id);
        Item->SetBackgroundColor(FLinearColor(0.12f, 0.08f, 0.05f));
        Item->SetContent(Label(Value, 16, Gold));
        Place(Item, X, 166, 200, 54);
        return Item;
    };
    Button(TEXT("PreviewCue"), TEXT("Test effect"), -320)->OnClicked.AddDynamic(this, &ThisClass::Preview);
    Button(TEXT("Defaults"), TEXT("Defaults"), -100)->OnClicked.AddDynamic(this, &ThisClass::ResetLevels);
    Button(TEXT("OptionsBack"), TEXT("Back"), 120)->OnClicked.AddDynamic(this, &ThisClass::ClosePanel);
    auto* Hint = Label(TEXT("Changes save automatically    /    Esc to return"), 13, FLinearColor(0.61f, 0.54f, 0.46f));
    Hint->SetJustification(ETextJustify::Center);
    Place(Hint, -340, 243, 680, 34);
    Adjust(0);
    return Super::RebuildWidget();
}

void UWarlockStoryAudioOptions::Adjust(float)
{
    for (int32 Index = 0; Index < Controls.Num(); ++Index)
    {
        const int32 Percent = FMath::RoundToInt(Controls[Index]->GetValue() * 100.f);
        Values[Index]->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), Percent)));
        GConfig->SetFloat(EldermereAudio::Section(), EldermereAudio::Keys[Index], Percent / 100.f, GGameUserSettingsIni);
    }
    if (IsValid(Theme)) Theme->SetVolumeMultiplier(MusicGain());
    if (IsValid(Sample)) Sample->SetVolumeMultiplier(EffectsGain());
}

void UWarlockStoryAudioOptions::ResetLevels()
{
    for (int32 Index = 0; Index < Controls.Num(); ++Index)
        Controls[Index]->SetValue(EldermereAudio::Defaults[Index]);
    Adjust(0);
}

void UWarlockStoryAudioOptions::Preview()
{
    if (IsValid(Sample)) Sample->Stop();
    if (EffectsGain() <= 0) return;
    if (auto* Cue = EldermereAudio::Cue(TEXT("Soul")))
        Sample = UGameplayStatics::SpawnSound2D(this, Cue, EffectsGain());
}

void UWarlockStoryAudioOptions::ShowVideo()
{
    if (bPauseRoot && GetIsEnabled()) UWarlockStoryVideoOptions::Open(this);
}

void UWarlockStoryAudioOptions::ShowOptions()
{
    Open(GetOwningPlayer(), this);
}

void UWarlockStoryAudioOptions::ReturnToMainMenu()
{
    auto* Player = GetOwningPlayer();
    if (!bPauseRoot || bReturning || !Player || Player->GetNetMode() != NM_Standalone) return;
    const FString TitleMap = TEXT("/Game/WarlockStory/Campaign/Opening/L_BlackDawnOpening");
    if (!FPackageName::DoesPackageExist(TitleMap))
    {
        PauseStatus->SetText(FText::FromString(TEXT("The title screen is unavailable. Resume to keep playing.")));
        return;
    }

    auto* Campaign = Cast<AWarlockStoryCampaignController>(Player);
    if (Campaign && Campaign->HasCampaign() && !Campaign->SaveCampaign())
    {
        PauseStatus->SetText(FText::FromString(TEXT("Save failed. Your game is still paused. Retry or resume.")));
        PauseStatus->SetColorAndOpacity(FSlateColor(FLinearColor(1.f,.38f,.22f)));
        return;
    }

    bReturning = true;
    ClosePanel();
    UGameplayStatics::OpenLevel(Player, FName(*TitleMap), true);
}

void UWarlockStoryAudioOptions::ClosePanel()
{
    GConfig->Flush(false, GGameUserSettingsIni);
    if (IsValid(Sample)) Sample->Stop();
    auto* Player = GetOwningPlayer();
    RemoveFromParent();
    if (!Player) return;
    if (bPausedHere) UGameplayStatics::SetGamePaused(Player, false);
    Player->FlushPressedKeys();
    if (Previous)
    {
        Previous->SetIsEnabled(true);
        Player->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Previous->TakeWidget()));
        Previous->SetKeyboardFocus();
    }
    else
    {
        Player->SetInputMode(FInputModeGameOnly());
        Player->bShowMouseCursor = false;
    }
}

FReply UWarlockStoryAudioOptions::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if (Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::F10)
    {
        ClosePanel();
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(Geometry, Event);
}
