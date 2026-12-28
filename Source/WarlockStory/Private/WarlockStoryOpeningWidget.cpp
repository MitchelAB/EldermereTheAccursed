#include "WarlockStoryOpeningWidget.h"
#include "WarlockStoryAudioOptions.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Image.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Sound/SoundWave.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Engine/Texture2D.h"
#include "Kismet/KismetSystemLibrary.h"
#include "WarlockStoryTypography.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Kismet/GameplayStatics.h"
#include "WarlockStoryOpening.h"

#define LOCTEXT_NAMESPACE "BlackDawnOpening"

TSharedRef<SWidget> UWarlockStoryOpeningWidget::RebuildWidget()
{
    if (WidgetTree->RootWidget)
    {
        return Super::RebuildWidget();
    }

    auto* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget = Root;
    const auto Layer = [this, Root]()
    {
        auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
        auto* Area = Root->AddChildToCanvas(Canvas);
        Area->SetAnchors(FAnchors(0, 0, 1, 1));
        Area->SetOffsets(FMargin(0));
        return Canvas;
    };
    auto* Menu = Layer();
    auto* Film = Layer();
    TitleLayer = Menu;
    StoryLayer = Film;
    const auto Band = [this](UCanvasPanel* Parent, float From, float To, float Opacity)
    {
        auto* Back = WidgetTree->ConstructWidget<UBorder>();
        Back->SetBrushColor(FLinearColor(0.002f, 0.002f, 0.004f, Opacity));
        Back->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto* Area = Parent->AddChildToCanvas(Back);
        Area->SetAnchors(FAnchors(0, From, 1, To));
        Area->SetOffsets(FMargin(0));
    };
    const auto Center = [](UCanvasPanel* Parent, UWidget* Content, float Y, float Width, float Height)
    {
        auto* Area = Parent->AddChildToCanvas(Content);
        Area->SetAnchors(FAnchors(0.5f, Y));
        Area->SetAlignment(FVector2D(0.5f, 0.5f));
        Area->SetSize(FVector2D(Width, Height));
    };
    const auto Text = [this](FName Id, FText Value, int32 Size, int32 Tracking, FLinearColor Ink)
    {
        auto* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Id);
        Label->SetText(Value);
        Label->SetFont(WarlockStoryTypography::Display(Label->GetFont(), Size, Tracking));
        Label->SetJustification(ETextJustify::Center);
        Label->SetShadowOffset(FVector2D(1, 3));
        Label->SetShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.96f));
        Label->SetColorAndOpacity(FSlateColor(Ink));
        return Label;
    };
    const FLinearColor Gold(0.89f, 0.65f, 0.36f);
    const FLinearColor Ivory(0.96f, 0.87f, 0.71f);
    const auto Choice = [this, &Text, Ivory](FName Id, FText Value, int32 Size)
    {
        auto* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Id);
        FButtonStyle Style;
        Style.SetNormal(FSlateColorBrush(FLinearColor(0.01f, 0.01f, 0.01f, 0.16f)));
        Style.SetHovered(FSlateColorBrush(FLinearColor(0.19f, 0.095f, 0.037f, 0.83f)));
        Style.SetPressed(FSlateColorBrush(FLinearColor(0.08f, 0.03f, 0.01f, 0.85f)));
        Button->SetStyle(Style);
        Button->SetContent(Text(NAME_None, Value, Size, 110, Ivory));
        return Button;
    };
    Band(Menu, 0, 1, 0.31f);
    const auto Sprites = [this, Menu, &Center](TArray<TObjectPtr<UImage>>& List, const TCHAR* Name, int32 Count)
    {
        auto* Texture = LoadObject<UTexture2D>(nullptr, Name);
        for (int32 Index = 0; Texture && Index < Count; ++Index)
        {
            auto* Image = WidgetTree->ConstructWidget<UImage>();
            Image->SetBrushFromTexture(Texture);
            Image->SetVisibility(ESlateVisibility::HitTestInvisible);
            Center(Menu, Image, 0.5f, 1, 1);
            List.Add(Image);
        }
    };
    Sprites(Mists, TEXT("/Game/WarlockStory/UI/CampaignSetup/T_DawnVeil.T_DawnVeil"), 5);
    Sprites(Flames, TEXT("/Game/WarlockStory/UI/CampaignSetup/T_DawnFire.T_DawnFire"), 2);
    Sprites(Embers, TEXT("/Game/WarlockStory/UI/CampaignSetup/T_DawnCinder.T_DawnCinder"), 64);
    auto* Crest = WidgetTree->ConstructWidget<UImage>();
    Crest->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,
        TEXT("/Game/WarlockStory/UI/CampaignSetup/T_TitleCrest.T_TitleCrest")), true);
    Center(Menu, Crest, 0.316f, 450, 131);
    Center(Menu, Text(NAME_None, LOCTEXT("Logo", "ELDERMERE"), 67, 164, Ivory), 0.466f, 1040, 109);
    Center(Menu, Text(NAME_None, LOCTEXT("Chapter", "THE ACCURSED"), 21, 241, Gold), 0.535f, 710, 42);
    auto* Begin = Choice(TEXT("BeginStory"), LOCTEXT("Begin", "Begin story"), 22);
    Begin->OnClicked.AddDynamic(this, &ThisClass::EnterCampaign);
    Center(Menu, Begin, 0.649f, 420, 58);
#if !UE_BUILD_SHIPPING
    auto* Arena = Choice(TEXT("PracticeArena"), LOCTEXT("Arena", "Arcane testing grounds"), 17);
    Arena->OnClicked.AddDynamic(this, &ThisClass::VisitArena);
    Center(Menu, Arena, 0.711f, 420, 55);
#endif
    auto* Settings = Choice(TEXT("AudioOptions"), LOCTEXT("Options", "Options"), 18);
    Settings->OnClicked.AddDynamic(this, &ThisClass::Options);
    Center(Menu, Settings, 0.77f, 420, 55);
    auto* Leave = Choice(TEXT("LeaveGame"), LOCTEXT("Leave", "Quit"), 17);
    Leave->OnClicked.AddDynamic(this, &ThisClass::QuitDemo);
    Center(Menu, Leave, 0.83f, 420, 55);

    Band(Film, 0, 0.064f, 1);
    Band(Film, 0.841f, 1, 0.96f);
    Caption = Text(TEXT("OpeningCaption"), FText::GetEmpty(), 22, 16, Ivory);
    Caption->SetAutoWrapText(true);
    auto* Words = Film->AddChildToCanvas(Caption);
    Words->SetAnchors(FAnchors(0.055f, 0.92f, 0.945f, 0.92f));
    Words->SetAlignment(FVector2D(0, 0.5));
    Words->SetOffsets(FMargin(0, 0, 0, 83));
    auto* Skip = Choice(TEXT("SkipOpening"), LOCTEXT("Skip", "Skip   -   Esc"), 13);
    Skip->OnClicked.AddDynamic(this, &ThisClass::EnterCampaign);
    auto* Position = Film->AddChildToCanvas(Skip);
    Position->SetAnchors(FAnchors(0.98f, 0.032f));
    Position->SetAlignment(FVector2D(1, 0.5));
    Position->SetSize(FVector2D(180, 48));
    ShowTitle(bTitle);
    return Super::RebuildWidget();
}

void UWarlockStoryOpeningWidget::ShowTitle(bool bShow)
{
    bTitle = bShow;
    if (TitleLayer) TitleLayer->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (StoryLayer) StoryLayer->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    if (!bShow)
    {
        FadeCaption(0);
        for (AActor* Fire : Braziers) if (IsValid(Fire)) Fire->Destroy();
        Braziers.Reset();
        FireLights.Reset();
        if (Vigil) Vigil->AdjustVolume(1.2f, 0.46f);
    }
}

void UWarlockStoryOpeningWidget::FadeCaption(float Opacity)
{
    if (Caption) Caption->SetRenderOpacity(Opacity);
}

void UWarlockStoryOpeningWidget::VisitArena()
{
#if !UE_BUILD_SHIPPING
    if (!bTravelRequested && GetWorld()->GetNetMode() == NM_Standalone)
    {
        bTravelRequested = true;
        UGameplayStatics::OpenLevel(this, TEXT("/Game/WarlockStory/Maps/L_ArcaneTestingGrounds"));
    }
#endif
}

void UWarlockStoryOpeningWidget::Options()
{
    UWarlockStoryAudioOptions::Open(GetOwningPlayer(), this, Vigil);
}

void UWarlockStoryOpeningWidget::QuitDemo()
{
    UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UWarlockStoryOpeningWidget::SetCaptionBeat(int32 Beat)
{
    const FText Captions[] = {
        LOCTEXT("Night", "Fifteen years ago, in Everlight, the Black Dawn began.\nThe first Accursed appeared."),
        LOCTEXT("Sunrise", "Morning came.\nAbove the rooftops rose a black sun."),
        LOCTEXT("Daylight", "Then sunlight returned.\nIn its light lay the ruins of Caelrath."),
    };
    if (Caption && ensure(Beat >= 0 && Beat < UE_ARRAY_COUNT(Captions)))
    {
        Caption->SetText(Captions[Beat]);
        if (IsValid(Narration)) Narration->Stop();
        const FString Path = FString::Printf(TEXT("/Game/WarlockStory/Campaign/Opening/A_DawnVoice%d.A_DawnVoice%d"), Beat, Beat);
        if (auto* Voice = LoadObject<USoundWave>(nullptr, *Path))
        {
            Narration = UGameplayStatics::SpawnSound2D(this, Voice, UWarlockStoryAudioOptions::EffectsGain());
        }
    }
}

void UWarlockStoryOpeningWidget::EnterCampaign()
{
    if (!bTravelRequested)
    {
        bTravelRequested = true;
        if (IsValid(Narration)) Narration->Stop();
        if (auto* PC = GetOwningPlayer<AWarlockStoryOpeningController>()) PC->ContinueStory();
    }
}

FReply UWarlockStoryOpeningWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
    if (Event.GetKey() == EKeys::F10)
    {
        Options();
        return FReply::Handled();
    }
    if (bTitle && Event.GetKey() == EKeys::Enter)
    {
        EnterCampaign();
        return FReply::Handled();
    }
    if (!bTitle && Event.GetKey() == EKeys::Escape)
    {
        EnterCampaign();
        return FReply::Handled();
    }
    return Super::NativeOnKeyDown(Geometry, Event);
}

void UWarlockStoryOpeningWidget::StartAtmosphere()
{
    if (auto* Sound = LoadObject<USoundWave>(nullptr,
        TEXT("/Game/WarlockStory/UI/CampaignSetup/A_EverlightVigil.A_EverlightVigil")))
    {
        Sound->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
        Vigil = UGameplayStatics::CreateSound2D(this, Sound, UWarlockStoryAudioOptions::MusicGain());
        if (Vigil) { Vigil->bIsUISound = true; Vigil->FadeIn(2.4f); }
    }
    auto* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/WarlockStory/UI/CampaignSetup/SM_TitleBrazier.SM_TitleBrazier"));
    if (!Mesh) return;
    for (int32 Side : {-1, 1})
    {
        auto* Stand = GetWorld()->SpawnActor<AStaticMeshActor>(FVector(-238, Side * 163, 0), FRotator::ZeroRotator);
        if (!Stand) continue;
        auto* Body = Stand->GetStaticMeshComponent();
        Body->SetMobility(EComponentMobility::Movable);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetStaticMesh(Mesh);
        auto* Light = NewObject<UPointLightComponent>(Stand);
        Light->SetupAttachment(Body);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetRelativeLocation(FVector(0, 0, 157));
        Light->SetCastShadows(false);
        Light->SetAttenuationRadius(525);
        Light->SetLightColor(FLinearColor(1, 0.285f, 0.062f));
        Light->SetIntensity(46.0f);
        Light->RegisterComponent();
        FireLights.Add(Light);
        Braziers.Add(Stand);
    }
}

void UWarlockStoryOpeningWidget::UpdateAtmosphere(float Seconds)
{
    const FVector2D Screen = UWidgetLayoutLibrary::GetViewportSize(this)
        / FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
    if (Screen.X <= 0 || Screen.Y <= 0) return;
    const auto Place = [Screen](UImage* Image, FVector2D CenterPoint, FVector2D Size)
    {
        auto* Area = CastChecked<UCanvasPanelSlot>(Image->Slot);
        Area->SetPosition(CenterPoint - Screen * 0.5);
        Area->SetSize(Size);
    };
    for (int32 I = 0; I < Mists.Num(); ++I)
    {
        const float Drift = FMath::Sin(Seconds * 0.087f + I * 2.5f);
        Place(Mists[I], Screen * FVector2D(0.06 + I * 0.22 + 0.2 * Drift, 0.54 + 0.081 * I),
            Screen * FVector2D(1.26, 0.86));
        Mists[I]->SetColorAndOpacity(FLinearColor(0.26f, 0.30f, 0.38f, 0.17f + Drift * 0.04f));
    }
    for (int32 I = 0; I < Braziers.Num() && I < Flames.Num(); ++I)
    {
        FVector2D Base;
        const FVector CenterPoint = Braziers[I]->GetActorLocation() + FVector::UpVector * 132.0;
        if (!UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(), CenterPoint, Base, true)) continue;
        const double Time = Seconds + 1.17 * I;
        const double Flicker = 0.55 * FMath::Sin(Time * 8.3) + 0.31 * FMath::Cos(Time * 16.0) + 0.14 * FMath::Sin(Time * 31.0);
        FireLights[I]->SetIntensity(61.0 + 18.0 * Flicker);
        const double W = Screen.X * 0.176;
        const double H = W * (1.39 + 0.1 * Flicker);
        const int32 Frame = FMath::FloorToInt(Time * 26.0) % 64;
        const FVector2f Corner(Frame % 8 / 8.f, Frame / 8 / 8.f);
        FSlateBrush Brush = Flames[I]->GetBrush();
        Brush.SetUVRegion(FBox2f(Corner + FVector2f(0.001f), Corner + FVector2f(0.124f)));
        Flames[I]->SetBrush(Brush);
        Place(Flames[I], Base - FVector2D(0, H * 0.45), FVector2D(W, H));
        for (int32 J = I; J < Embers.Num(); J += 2)
        {
            const double Phase = FMath::Frac(Time * (0.10 + (J % 7) * 0.037) + J * 0.61803);
            const double Wind = FMath::Sin(J * 17.0 + Phase * 4.0) * (0.21 + Phase * 0.4) + (I ? -1 : 1) * Phase * Phase;
            const double Diameter = W * (0.017 + 0.007 * (J % 4));
            Place(Embers[J], Base + FVector2D(W * Wind, -Phase * Screen.Y * 0.72), FVector2D(Diameter, Diameter * 1.63));
            Embers[J]->SetColorAndOpacity(FLinearColor(1.f, 0.38f + 0.18f * (J % 3), 0.085f, 1.0 - Phase));
        }
    }
}

#undef LOCTEXT_NAMESPACE
