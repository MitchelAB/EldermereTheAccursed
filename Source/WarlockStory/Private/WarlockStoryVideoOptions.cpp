#include "WarlockStoryVideoOptions.h"
#include "WarlockStoryTypography.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"

namespace PassageVideo
{
    using FLevels=Scalability::FQualityLevels;
    struct FGroup { const TCHAR* Name; int32 FLevels::* Field; };
    constexpr FGroup QualityGroups[]={
        {TEXT("Textures"),&FLevels::TextureQuality},
        {TEXT("Shadows"),&FLevels::ShadowQuality},
        {TEXT("Lighting"),&FLevels::GlobalIlluminationQuality},
        {TEXT("Reflections"),&FLevels::ReflectionQuality},
        {TEXT("Spell effects"),&FLevels::EffectsQuality},
        {TEXT("View distance"),&FLevels::ViewDistanceQuality},
        {TEXT("Foliage"),&FLevels::FoliageQuality},
        {TEXT("Anti-aliasing"),&FLevels::AntiAliasingQuality},
        {TEXT("Post-processing"),&FLevels::PostProcessQuality},
        {TEXT("Shading"),&FLevels::ShadingQuality},
        {TEXT("Landscape"),&FLevels::LandscapeQuality}
    };
    constexpr EWindowMode::Type Modes[]={EWindowMode::Windowed,EWindowMode::WindowedFullscreen,EWindowMode::Fullscreen};
    FText Text(const FString& Value) { return FText::FromString(Value); }
}

UWarlockVideoChoice::UWarlockVideoChoice(const FObjectInitializer& Init) : Super(Init)
{
    auto FontInfo=GetFont();
    FontInfo.Size=14;
    InitFont(FontInfo);
    InitForegroundColor(FSlateColor(FLinearColor(.98f,.88f,.69f)));
    auto Style=GetWidgetStyle();
    auto& Button=Style.ComboButtonStyle.ButtonStyle;
    Button.Normal.TintColor=FSlateColor(FLinearColor(.095f,.075f,.06f));
    Button.Hovered.TintColor=FSlateColor(FLinearColor(.24f,.16f,.085f));
    Button.Pressed.TintColor=Button.Hovered.TintColor;
    SetWidgetStyle(Style);
    SetContentPadding(FMargin(10,2));
    SetMaxListHeight(260.f);
}

void UWarlockStoryVideoOptions::Open(UUserWidget* ParentPanel)
{
    auto* PC=ParentPanel->GetOwningPlayer();
    if (!PC || !UGameUserSettings::GetGameUserSettings()) return;
    auto* Panel=CreateWidget<UWarlockStoryVideoOptions>(PC,StaticClass());
    if (!Panel) return;
    Panel->Previous=ParentPanel;
    ParentPanel->SetIsEnabled(false);
    Panel->SetIsFocusable(true);
    Panel->AddToPlayerScreen(320);
    PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Panel->TakeWidget()));
    Panel->SetKeyboardFocus();
}

TSharedRef<SWidget> UWarlockStoryVideoOptions::RebuildWidget()
{
    using namespace PassageVideo;
    if (WidgetTree->RootWidget) return Super::RebuildWidget();
    auto* Shade=WidgetTree->ConstructWidget<UBorder>();
    WidgetTree->RootWidget=Shade;
    Shade->SetBrushColor(FLinearColor(.003f,.003f,.005f,.96f));
    Shade->SetPadding(FMargin(18));
    auto* Fit=WidgetTree->ConstructWidget<UScaleBox>();
    Fit->SetStretch(EStretch::ScaleToFit);
    Fit->SetStretchDirection(EStretchDirection::DownOnly);
    Shade->SetContent(Fit);
    auto* Box=WidgetTree->ConstructWidget<USizeBox>();
    Box->SetWidthOverride(1110);
    Box->SetHeightOverride(780);
    Fit->SetContent(Box);
    auto* Outer=WidgetTree->ConstructWidget<UCanvasPanel>();
    Box->SetContent(Outer);
    auto* Canvas=WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("Editors"));
    Outer->AddChildToCanvas(Canvas)->SetSize(FVector2D(1110,628));
    const FLinearColor Gold(.94f,.65f,.32f),Ivory(.93f,.85f,.71f),Line(.35f,.21f,.095f);
    auto Place=[&Canvas](UWidget* W,float X,float Y,float Width,float Height)
    {
        auto* Area=Canvas->AddChildToCanvas(W);
        Area->SetPosition(FVector2D(X,Y));
        Area->SetSize(FVector2D(Width,Height));
    };
    auto Panel=[&](float X,float Y,float Width,float Height,FLinearColor Color)
    {
        auto* B=WidgetTree->ConstructWidget<UBorder>();
        B->SetBrushColor(Color);
        Place(B,X,Y,Width,Height);
    };
    auto Label=[&](const TCHAR* Caption,int32 Size,FLinearColor Color)
    {
        auto* L=WidgetTree->ConstructWidget<UTextBlock>();
        L->SetText(Text(Caption));
        L->SetFont(WarlockStoryTypography::Display(L->GetFont(),Size,12));
        L->SetColorAndOpacity(FSlateColor(Color));
        return L;
    };
    auto Choice=[&](FName Id,const TCHAR* Caption,int X,int Y)
    {
        Place(Label(Caption,15,Ivory),X,Y+6,215,32);
        auto* C=WidgetTree->ConstructWidget<UWarlockVideoChoice>(UWarlockVideoChoice::StaticClass(),Id);
        Place(C,X+215,Y,245,36);
        return C;
    };
    auto Action=[&](FName Id,const TCHAR* Caption,int X)
    {
        auto* B=WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),Id);
        B->SetBackgroundColor(FLinearColor(.21f,.13f,.065f));
        B->SetContent(Label(Caption,17,Gold));
        Place(B,X,698,230,54);
        return B;
    };
    Panel(0,0,1110,628,FLinearColor(.017f,.014f,.016f));
    for (int Y:{0,84}) Panel(0,Y,1110,2,Line);
    Panel(553,112,1,490,Line);
    auto* Title=Label(TEXT("Display & graphics"),30,Gold);
    Title->SetJustification(ETextJustify::Center);
    Place(Title,0,19,1110,58);
    Place(Label(TEXT("Display"),21,Gold),46,104,460,44);
    Mode=Choice(TEXT("DisplayMode"),TEXT("Window mode"),46,158);
    for (auto M:{TEXT("Windowed"),TEXT("Borderless"),TEXT("Fullscreen")}) Mode->AddOption(M);
    Resolution=Choice(TEXT("Resolution"),TEXT("Resolution"),46,207);
    Limit=Choice(TEXT("FrameLimit"),TEXT("Frame limit"),46,256);
    Sync=Choice(TEXT("VSync"),TEXT("Vertical sync"),46,305);
    Sync->AddOption(TEXT("Off"));
    Sync->AddOption(TEXT("On"));
    Panel(46,374,460,1,Line);
    Place(Label(TEXT("Render scale"),21,Gold),46,397,300,42);
    ScaleNumber=Label(TEXT(""),20,Ivory);
    ScaleNumber->SetJustification(ETextJustify::Right);
    Place(ScaleNumber,370,397,136,42);
    Scale=WidgetTree->ConstructWidget<USlider>(USlider::StaticClass(),TEXT("RenderScale"));
    Scale->SetMinValue(50.f);
    Scale->SetMaxValue(100.f);
    Scale->SetStepSize(1.f);
    Scale->SetSliderHandleColor(Gold);
    Scale->SetSliderBarColor(Line);
    Place(Scale,46,448,460,40);
    Estimate=Label(TEXT(""),14,Ivory);
    Place(Estimate,46,497,490,35);
    Place(Label(TEXT("* Desktop resolution. Fixed in borderless mode."),14,Ivory),46,542,490,34);
    Place(Label(TEXT("Lower render scale for higher frame rates."),14,Ivory),46,574,490,34);
    Preset=Choice(TEXT("QualityPreset"),TEXT("Graphics preset"),604,105);
    for (int32 I=0;I<UE_ARRAY_COUNT(QualityGroups);++I)
        Groups.Add(Choice(FName(*FString::Printf(TEXT("Quality%d"),I)),QualityGroups[I].Name,604,155+42*I));
    for (auto Name:{TEXT("Low"),TEXT("Medium"),TEXT("High"),TEXT("Epic"),TEXT("Cinematic")})
    {
        Preset->AddOption(Name);
        for (auto* Group:Groups) Group->AddOption(Name);
    }
    Preset->AddOption(TEXT("Custom"));
    Canvas=Outer;
    Panel(0,628,1110,152,FLinearColor(.017f,.014f,.016f,.98f));
    for (int Y:{628,778}) Panel(0,Y,1110,2,Line);
    Message=Label(TEXT(""),15,Gold);
    Message->SetJustification(ETextJustify::Center);
    Place(Message,20,650,1070,40);
    RecommendButton=Action(TEXT("Balanced"),TEXT("Balanced"),46);
    RecommendButton->OnClicked.AddDynamic(this,&ThisClass::Recommended);
    auto* Cancel=Action(TEXT("VideoBack"),TEXT("Back"),588);
    BackText=CastChecked<UTextBlock>(Cancel->GetContent());
    Cancel->OnClicked.AddDynamic(this,&ThisClass::Back);
    auto* Accept=Action(TEXT("VideoApply"),TEXT("Apply"),834);
    ApplyText=CastChecked<UTextBlock>(Accept->GetContent());
    Accept->OnClicked.AddDynamic(this,&ThisClass::Apply);
    Mode->OnSelectionChanged.AddDynamic(this,&ThisClass::ModeChanged);
    Resolution->OnSelectionChanged.AddDynamic(this,&ThisClass::ModeChanged);
    Preset->OnSelectionChanged.AddDynamic(this,&ThisClass::PresetChanged);
    for (auto* Group:Groups) Group->OnSelectionChanged.AddDynamic(this,&ThisClass::QualityChanged);
    Scale->OnValueChanged.AddDynamic(this,&ThisClass::UpdateScale);
    ReadCurrent();
    Refresh();
    return Super::RebuildWidget();
}

void UWarlockStoryVideoOptions::ReadCurrent()
{
    auto* S=UGameUserSettings::GetGameUserSettings();
    OriginalSize=S->GetScreenResolution();
    OriginalMode=S->GetFullscreenMode();
    if (auto* Client=GetWorld()->GetGameViewport(); Client && Client->Viewport)
    {
        OriginalSize=Client->Viewport->GetSizeXY();
        OriginalMode=Client->Viewport->GetWindowMode();
    }
    Desktop=S->GetDesktopResolution();
    if (Desktop.X<=0 || Desktop.Y<=0) Desktop=OriginalSize;
    if (OriginalSize.X<=0 || OriginalSize.Y<=0) OriginalSize=Desktop;
    OriginalQuality=S->ScalabilityQuality;
    OriginalLimit=S->GetFrameRateLimit();
    bOriginalSync=S->IsVSyncEnabled();
    bOriginalDynamic=S->IsDynamicResolutionEnabled();
}

void UWarlockStoryVideoOptions::FillResolutions(FIntPoint Wanted)
{
    TGuardValue<bool> Guard(bUpdating,true);
    Resolution->ClearOptions();
    Sizes.Reset();
    const auto Window=PassageVideo::Modes[Mode->GetSelectedIndex()];
    if (Window!=EWindowMode::WindowedFullscreen)
    {
        TArray<FIntPoint> Supported;
        if (FApp::CanEverRender()) UKismetSystemLibrary::GetSupportedFullscreenResolutions(Supported);
        if (Window==EWindowMode::Windowed)
        {
            Supported.Append({FIntPoint(1280,720),FIntPoint(1600,900),FIntPoint(1920,1080),
                FIntPoint(2560,1080),FIntPoint(2560,1440),FIntPoint(3440,1440)});
        }
        for (const FIntPoint& Size:Supported)
            if (Size.X>=1024 && Size.Y>=720 && (Window!=EWindowMode::Windowed ||
                (Size.X<=Desktop.X && Size.Y<=Desktop.Y))) Sizes.AddUnique(Size);
        if (Window==OriginalMode) Sizes.AddUnique(OriginalSize);
    }
    Sizes.AddUnique(Desktop);
    Sizes.Sort([](FIntPoint A,FIntPoint B){return A.X==B.X ? A.Y<B.Y : A.X<B.X;});
    for (const auto& Size:Sizes)
        Resolution->AddOption(FString::Printf(TEXT("%d \u00d7 %d%s"),Size.X,Size.Y,Size==Desktop?TEXT("  *"):TEXT("")));
    Resolution->SetSelectedIndex(Sizes.IndexOfByKey(Sizes.Contains(Wanted)?Wanted:Desktop));
    Resolution->SetIsEnabled(!bPreview && Sizes.Num()>1);
    ListedMode=Mode->GetSelectedIndex();
}

void UWarlockStoryVideoOptions::Refresh()
{
    using namespace PassageVideo;
    {
        TGuardValue<bool> Guard(bUpdating,true);
        LastSelectable=OriginalSize;
        Mode->SetSelectedIndex(OriginalMode==EWindowMode::Windowed ? 0 : OriginalMode==EWindowMode::Fullscreen ? 2 : 1);
        FillResolutions(OriginalSize);
        Caps={0,30,45,60,75,90,100,120,144,165,180,200,240};
        Caps.AddUnique(OriginalLimit);
        Caps.Sort();
        Limit->ClearOptions();
        for (float Cap:Caps) Limit->AddOption(Cap==0 ? FString(TEXT("Uncapped")) : FString::Printf(TEXT("%g FPS"),Cap));
        Limit->SetSelectedIndex(Caps.IndexOfByKey(OriginalLimit));
        Sync->SetSelectedIndex(bOriginalSync?1:0);
        for (int32 I=0;I<Groups.Num();++I)
            Groups[I]->SetSelectedIndex(OriginalQuality.*QualityGroups[I].Field);
        Scale->SetValue(OriginalQuality.ResolutionQuality>0 ? OriginalQuality.ResolutionQuality : 100.f);
    }
    UpdateScale(Scale->GetValue());
    QualityChanged({},ESelectInfo::Direct);
    Message->SetText(Text(TEXT("Apply to preview changes for 15 seconds. Back discards edits.")));
}

void UWarlockStoryVideoOptions::ModeChanged(FString Item,ESelectInfo::Type How)
{
    if (bUpdating || Mode->GetSelectedIndex()<0) return;
    if (ListedMode!=Mode->GetSelectedIndex()) FillResolutions(LastSelectable);
    if (Mode->GetSelectedIndex()!=1 && Sizes.IsValidIndex(Resolution->GetSelectedIndex()))
        LastSelectable=Sizes[Resolution->GetSelectedIndex()];
    UpdateScale(Scale->GetValue());
}

void UWarlockStoryVideoOptions::UpdateScale(float Value)
{
    const int32 Pct=FMath::RoundToInt(Value);
    ScaleNumber->SetText(PassageVideo::Text(FString::Printf(TEXT("%d%%"),Pct)));
    if (!Sizes.IsValidIndex(Resolution->GetSelectedIndex())) return;
    const FIntPoint Size=Sizes[Resolution->GetSelectedIndex()];
    Estimate->SetText(PassageVideo::Text(FString::Printf(TEXT("Approx. %d \u00d7 %d render resolution"),
        FMath::RoundToInt32(Size.X*Pct*.01),FMath::RoundToInt32(Size.Y*Pct*.01))));
}

void UWarlockStoryVideoOptions::QualityChanged(FString Item,ESelectInfo::Type How)
{
    if (bUpdating) return;
    TGuardValue<bool> Guard(bUpdating,true);
    const int32 Level=Groups[0]->GetSelectedIndex();
    for (auto* Group:Groups)
        if (Group->GetSelectedIndex()!=Level) { Preset->SetSelectedIndex(5); return; }
    Preset->SetSelectedIndex(Level);
}

void UWarlockStoryVideoOptions::PresetChanged(FString Item,ESelectInfo::Type How)
{
    if (bUpdating || Preset->GetSelectedIndex()<0) return;
    if (Preset->GetSelectedIndex()>=5) { QualityChanged({},ESelectInfo::Direct); return; }
    TGuardValue<bool> Guard(bUpdating,true);
    for (auto* Group:Groups) Group->SetSelectedIndex(Preset->GetSelectedIndex());
}

void UWarlockStoryVideoOptions::Recommended()
{
    if (bPreview) return;
    Preset->SetSelectedIndex(3);
    PresetChanged({},ESelectInfo::Direct);
    Scale->SetValue(75.f);
    UpdateScale(75.f);
    Message->SetText(PassageVideo::Text(TEXT("Balanced uses Epic quality and 75% render scale. Display mode and frame limit stay unchanged.")));
}

void UWarlockStoryVideoOptions::SetPreview(bool Active)
{
    bPreview=Active;
    // Leave the actual scene visible behind the confirmation strip.
    GetWidgetFromName(TEXT("Editors"))->SetVisibility(Active ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
    Previous->SetRenderOpacity(Active ? 0.f : 1.f);
    CastChecked<UBorder>(WidgetTree->RootWidget)->SetBrushColor(FLinearColor(.003f,.003f,.005f,Active?0.f:.96f));
    RecommendButton->SetVisibility(Active ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
    for (auto* Group:Groups) Group->SetIsEnabled(!Active);
    for (auto* C:{Mode,Limit,Sync,Preset}) C->SetIsEnabled(!Active);
    Resolution->SetIsEnabled(!Active && Sizes.Num()>1);
    Scale->SetIsEnabled(!Active);
    RecommendButton->SetIsEnabled(!Active);
    ApplyText->SetText(PassageVideo::Text(Active?TEXT("Keep changes"):TEXT("Apply")));
    BackText->SetText(PassageVideo::Text(Active?TEXT("Revert"):TEXT("Back")));
}

void UWarlockStoryVideoOptions::Apply()
{
    using namespace PassageVideo;
    auto* S=UGameUserSettings::GetGameUserSettings();
    if (bPreview)
    {
        if (FPlatformTime::Seconds()>=Deadline) { Revert(); return; }
        S->ConfirmVideoMode();
        S->SaveSettings();
        SetPreview(false);
        ReadCurrent();
        Refresh();
        Message->SetText(Text(TEXT("Display and graphics settings saved.")));
        return;
    }
    if (!Sizes.IsValidIndex(Resolution->GetSelectedIndex()) || !Caps.IsValidIndex(Limit->GetSelectedIndex())
        || Mode->GetSelectedIndex()<0) return;
    const FIntPoint Target=Sizes[Resolution->GetSelectedIndex()];
    const auto Window=Modes[Mode->GetSelectedIndex()];
    S->SetFullscreenMode(Window);
    S->SetScreenResolution(Target);
    S->SetVSyncEnabled(Sync->GetSelectedIndex()==1);
    S->SetFrameRateLimit(Caps[Limit->GetSelectedIndex()]);
    S->SetDynamicResolutionEnabled(false);
    for (int32 I=0;I<Groups.Num();++I) S->ScalabilityQuality.*QualityGroups[I].Field=Groups[I]->GetSelectedIndex();
    S->SetResolutionScaleValueEx(FMath::RoundToFloat(Scale->GetValue()));
    bChangedDisplay=Window!=OriginalMode || Target!=OriginalSize;
    SetPreview(true);
    if (bChangedDisplay) S->ApplyResolutionSettings(false);
    S->ApplyNonResolutionSettings();
    Deadline=FPlatformTime::Seconds()+15.;
    Countdown=-1;
    UpdateCountdown();
}

void UWarlockStoryVideoOptions::Restore()
{
    if (!bPreview) return;
    bPreview=false;
    if (auto* S=UGameUserSettings::GetGameUserSettings())
    {
        S->SetFullscreenMode(OriginalMode);
        S->SetScreenResolution(OriginalSize);
        S->SetFrameRateLimit(OriginalLimit);
        S->SetVSyncEnabled(bOriginalSync);
        S->SetDynamicResolutionEnabled(bOriginalDynamic);
        S->SetResolutionScaleValueEx(OriginalQuality.ResolutionQuality>0?OriginalQuality.ResolutionQuality:100.f);
        S->ScalabilityQuality=OriginalQuality;
        if (bChangedDisplay) S->ApplyResolutionSettings(false);
        S->ApplyNonResolutionSettings();
    }
}

void UWarlockStoryVideoOptions::Revert()
{
    Restore();
    SetPreview(false);
    Refresh();
    Message->SetText(PassageVideo::Text(TEXT("Previous settings restored.")));
}

void UWarlockStoryVideoOptions::UpdateCountdown()
{
    const int32 Left=FMath::CeilToInt(Deadline-FPlatformTime::Seconds());
    if (Left<=0) { Revert(); return; }
    if (Left!=Countdown)
    {
        Countdown=Left;
        const FIntPoint Size=Sizes[Resolution->GetSelectedIndex()];
        Message->SetText(PassageVideo::Text(FString::Printf(TEXT("%d \u00d7 %d   /   %.0f%% render scale     \u2014     Reverting in %d seconds"),
            Size.X,Size.Y,Scale->GetValue(),Left)));
    }
}

void UWarlockStoryVideoOptions::NativeTick(const FGeometry& Geometry,float Delta)
{
    Super::NativeTick(Geometry,Delta);
    if (bPreview) UpdateCountdown();
}

void UWarlockStoryVideoOptions::NativeDestruct()
{
    Restore();
    Super::NativeDestruct();
}

void UWarlockStoryVideoOptions::Back()
{
    if (bPreview) { Revert(); return; }
    auto* PC=GetOwningPlayer();
    RemoveFromParent();
    if (PC && Previous)
    {
        Previous->SetIsEnabled(true);
        PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Previous->TakeWidget()));
        Previous->SetKeyboardFocus();
    }
}

FReply UWarlockStoryVideoOptions::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    if (Event.GetKey()==EKeys::Escape) { Back(); return FReply::Handled(); }
    return Super::NativeOnPreviewKeyDown(Geometry,Event);
}
