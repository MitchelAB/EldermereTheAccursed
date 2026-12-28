#include "WarlockStoryCampaignMenu.h"
#include "VillageRoute.h"
#include "Misc/CommandLine.h"
#include "WarlockStoryTypography.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/PointLightComponent.h"
#include "Components/ScaleBox.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SizeBox.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/PointLight.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryCampaignSave.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCampaignStore.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryConduit.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"

#define LOCTEXT_NAMESPACE "CampaignMenu"

namespace
{
    const FLinearColor Brass(0.88f, 0.68f, 0.41f);
    const FLinearColor Parchment(0.86f, 0.84f, 0.80f);
    const FLinearColor Ash(0.61f, 0.59f, 0.57f);
    FSlateBrush MakeButtonSurface(const TCHAR* AssetName, FLinearColor Tint, const FSlateBrush& Fallback)
    {
        const FString Package = FString::Printf(TEXT("/Game/WarlockStory/UI/CampaignSetup/%s"), AssetName);
        if (FPackageName::DoesPackageExist(Package))
        {
            if (auto* Texture = LoadObject<UTexture2D>(nullptr, *(Package + TEXT(".") + AssetName)))
            {
                FSlateBrush Surface;
                Surface.SetResourceObject(Texture);
                Surface.ImageSize = FVector2D(240, 42);
                Surface.DrawAs = ESlateBrushDrawType::Box;
                Surface.ImageType = ESlateBrushImageType::FullColor;
                Surface.Margin = FMargin(0.065f, 0.26f);
                Surface.TintColor = FSlateColor(Tint);
                return Surface;
            }
        }
        return Fallback;
    }

    FButtonStyle MakeCampaignButtonStyle(bool bPrimary)
    {
        const FLinearColor Fill = bPrimary ? FLinearColor(0.37f, 0.22f, 0.095f) : FLinearColor(0.082f, 0.071f, 0.065f);
        const FLinearColor Edge = bPrimary ? FLinearColor(0.6f, 0.42f, 0.23f) : FLinearColor(0.22f, 0.18f, 0.15f);
        const TCHAR* Normal = bPrimary ? TEXT("T_SetupButton_Primary") : TEXT("T_SetupButton_Secondary");
        const TCHAR* Hover = bPrimary ? TEXT("T_SetupButton_PrimaryHover") : TEXT("T_SetupButton_SecondaryHover");
        FButtonStyle Style;
        Style.SetNormal(MakeButtonSurface(Normal, FLinearColor::White,
            FSlateRoundedBoxBrush(FSlateColor(Fill), 3.0f, FSlateColor(Edge), 1.0f)));
        Style.SetHovered(MakeButtonSurface(Hover, FLinearColor::White,
            FSlateRoundedBoxBrush(FSlateColor(Fill * 1.27f), 3.0f, FSlateColor(Brass), 1.0f)));
        Style.SetPressed(MakeButtonSurface(Normal, FLinearColor(0.75f, 0.75f, 0.75f),
            FSlateRoundedBoxBrush(FSlateColor(Fill * 0.75f), 3.0f, FSlateColor(Edge), 1.0f)));
        Style.SetDisabled(MakeButtonSurface(Normal, FLinearColor(0.36f, 0.36f, 0.36f),
            FSlateRoundedBoxBrush(FSlateColor(FLinearColor(0.042f, 0.039f, 0.038f)), 3.0f)));
        Style.SetNormalPadding(FMargin(13, 10));
        Style.SetPressedPadding(FMargin(13, 10));
        return Style;
    }
}

TSharedRef<SWidget> UWarlockStoryCampaignMenu::RebuildWidget()
{
    if (WidgetTree->RootWidget)
    {
        return Super::RebuildWidget();
    }

    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget = Canvas;
    auto* Backdrop = WidgetTree->ConstructWidget<UBorder>();
    Backdrop->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,TEXT("/Game/WarlockStory/Campaign/Opening/T_BlackDawnNight.T_BlackDawnNight")));
    Backdrop->SetBrushColor(FLinearColor(.34f,.34f,.39f));
    auto* BackdropSlot = Canvas->AddChildToCanvas(Backdrop);
    BackdropSlot->SetAnchors(FAnchors(0, 0, 1, 1));
    BackdropSlot->SetOffsets(FMargin(0));

    for (int32 Side = 0; Side < 2; ++Side)
    {
        auto* Haze = WidgetTree->ConstructWidget<UImage>();
        Haze->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,
            TEXT("/Game/WarlockStory/UI/CampaignSetup/T_DawnVeil.T_DawnVeil")));
        Haze->SetColorAndOpacity(Side ? FLinearColor(.29f,.15f,.07f,.46f) : FLinearColor(.09f,.15f,.22f,.55f));
        Haze->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto* FogSlot = Canvas->AddChildToCanvas(Haze);
        FogSlot->SetAnchors(Side ? FAnchors(.35f,.12f,1,1) : FAnchors(0,0,.76f,.92f));
        FogSlot->SetOffsets(FMargin(0));
    }
    auto* Scale = WidgetTree->ConstructWidget<UScaleBox>();
    Scale->SetStretch(EStretch::ScaleToFit);
    Scale->SetStretchDirection(EStretchDirection::DownOnly);
    auto* ScaleSlot = Canvas->AddChildToCanvas(Scale);
    ScaleSlot->SetAnchors(FAnchors(0.035f, 0.04f, 0.965f, 0.96f));
    ScaleSlot->SetOffsets(FMargin(0));
    auto* Frame = WidgetTree->ConstructWidget<USizeBox>();
    Frame->SetWidthOverride(1340.0f);
    Frame->SetHeightOverride(924.0f);
    Scale->SetContent(Frame);
    auto* Layout = WidgetTree->ConstructWidget<UVerticalBox>();
    Frame->SetContent(Layout);

    const auto AddText = [this](UVerticalBox& Column, FText Text, int32 Size, FLinearColor Color,
        bool bBold = false, FName Name = NAME_None)
    {
        auto* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
        FSlateFontInfo Font = Label->GetFont();
        Font.Size = Size;
        if (bBold)
        {
            Font.TypefaceFontName = TEXT("Bold");
        }
        Label->SetFont(bBold ? WarlockStoryTypography::Display(Font, Size, 36) : Font);
        Label->SetText(Text);
        Label->SetColorAndOpacity(FSlateColor(Color));
        Label->SetAutoWrapText(true);
        Column.AddChildToVerticalBox(Label)->SetPadding(FMargin(0, 1, 0, 9));
        return Label;
    };
    const FButtonStyle PrimaryButtons = MakeCampaignButtonStyle(true);
    const FButtonStyle SecondaryButtons = MakeCampaignButtonStyle(false);
    const auto AddButton = [this, &PrimaryButtons, &SecondaryButtons](UPanelWidget& Parent, FName WidgetName,
        FText Caption, bool bPrimary = false)
    {
        auto* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), WidgetName);
        auto* Label = WidgetTree->ConstructWidget<UTextBlock>();
        Label->SetColorAndOpacity(FSlateColor(Parchment));
        FSlateFontInfo Font = Label->GetFont();
        Font = WarlockStoryTypography::Display(Font, 17, 28);
        Label->SetFont(Font);
        Label->SetText(Caption);
        Button->SetContent(Label);
        Button->SetStyle(bPrimary ? PrimaryButtons : SecondaryButtons);
        if (auto* Row = Cast<UHorizontalBox>(&Parent))
        {
            Row->AddChildToHorizontalBox(Button)->SetPadding(FMargin(0, 0, 8, 0));
        }
        else if (auto* Column = Cast<UVerticalBox>(&Parent))
        {
            Column->AddChildToVerticalBox(Button)->SetPadding(FMargin(0, 0, 0, 7));
        }
        return Button;
    };
    const auto AddImage = [this](UVerticalBox& Column, FName Name, float Height)
    {
        auto* Size = WidgetTree->ConstructWidget<USizeBox>();
        Size->SetHeightOverride(Height);
        auto* Fit = WidgetTree->ConstructWidget<UScaleBox>();
        Fit->SetStretch(EStretch::ScaleToFit);
        Size->SetContent(Fit);
        auto* Image = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), Name);
        Fit->SetContent(Image);
        Column.AddChildToVerticalBox(Size)->SetPadding(FMargin(0, 2, 0, 9));
        return Image;
    };

    AddImage(*Layout, TEXT("CampaignCrest"), 50)->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,
        TEXT("/Game/WarlockStory/UI/CampaignSetup/T_TitleCrest.T_TitleCrest")), true);
    AddText(*Layout, LOCTEXT("Title", "The Accursed"), 32, Brass, true)->SetJustification(ETextJustify::Center);
    AddText(*Layout, LOCTEXT("Subtitle", "Choose your origin and the ancient entity that will bind you."), 15, Ash)->SetJustification(ETextJustify::Center);
    auto* Panels = WidgetTree->ConstructWidget<UHorizontalBox>();
    Layout->AddChildToVerticalBox(Panels)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    const auto AddPanel = [this, Panels](float Width, bool bLast = false)
    {
        auto* Size = WidgetTree->ConstructWidget<USizeBox>();
        Size->SetWidthOverride(Width);
        auto* Border = WidgetTree->ConstructWidget<UBorder>();
        FSlateBrush Frame = MakeButtonSurface(TEXT("T_SetupPanelBacking"), FLinearColor::White, FSlateBrush());
        Frame.ImageSize = FVector2D(1024, 640);
        Frame.Margin = FMargin(0.0293f, 0.0469f);
        Border->SetBrush(Frame);
        Border->SetBrushColor(FLinearColor(.44f, .40f, .36f, .90f));
        Border->SetPadding(FMargin(28, 25));
        auto* Panel = WidgetTree->ConstructWidget<UVerticalBox>();
        Border->SetContent(Panel);
        Size->SetContent(Border);
        Panels->AddChildToHorizontalBox(Size)->SetPadding(FMargin(0, 0, bLast ? 0 : 16, 0));
        return Panel;
    };
    auto* Setup = AddPanel(420);
    auto* Preview = AddPanel(414);
    auto* Binding = AddPanel(474, true);

    AddText(*Setup, LOCTEXT("Character", "Character"), 23, Brass, true)->SetJustification(ETextJustify::Center);
    AddText(*Setup, LOCTEXT("SaveSlot", "Save slot"), 13, Ash);
    Slots = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("CampaignSlots"));
    Setup->AddChildToVerticalBox(Slots)->SetPadding(FMargin(0, 0, 0, 13));
    int32 InitialSlot=0;
    for (int32 I=0; I<UWarlockStoryCampaignSave::SlotCount; ++I)
    {
        UWarlockStoryCampaignSave* Existing=nullptr;
        if (WarlockStoryCampaignStore::Read(I,Existing)==EWarlockStoryCampaignSlot::Empty) { InitialSlot=I; break; }
    }
    RefreshSlots(InitialSlot);
    AddText(*Setup, LOCTEXT("CharacterName", "Character name"), 13, Ash);
    NameInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("CampaignName"));
    const FLinearColor Ink(.009f, .010f, .014f);
    const FSlateRoundedBoxBrush Rest(Ink, 3.f, FLinearColor(.29f,.20f,.105f), 1.f);
    const FSlateRoundedBoxBrush Focus(Ink, 3.f, Brass, 1.5f);
    FEditableTextBoxStyle Entry = NameInput->GetWidgetStyle();
    FTextBlockStyle EntryText = Entry.TextStyle;
    EntryText.Font.Size = 16;
    EntryText.SetColorAndOpacity(FSlateColor(Parchment));
    Entry.SetTextStyle(EntryText).SetPadding(FMargin(13, 9)).SetBackgroundColor(FSlateColor(FLinearColor::White))
        .SetBackgroundImageNormal(Rest).SetBackgroundImageHovered(Focus)
        .SetBackgroundImageFocused(Focus).SetBackgroundImageReadOnly(Rest)
        .SetForegroundColor(FSlateColor(Parchment)).SetFocusedForegroundColor(FSlateColor(FLinearColor::White))
        .SetReadOnlyForegroundColor(FSlateColor(Parchment));
    NameInput->SetWidgetStyle(Entry);
    NameInput->SetForegroundColor(Parchment);
    NameInput->SetHintText(LOCTEXT("NameHint", "Enter a character name"));
    NameInput->OnTextChanged.AddDynamic(this, &ThisClass::UpdatePreviewName);
    Setup->AddChildToVerticalBox(NameInput)->SetPadding(FMargin(0, 0, 0, 16));

    if (FParse::Param(FCommandLine::Get(),TEXT("WarlockVillages")))
    {
        VillageArt=AddImage(*Setup,TEXT("VillagePreview"),136);
        Professions=WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(),TEXT("CampaignProfession"));
        for (const auto& Row:FVillageRoute::All()) Professions->AddOption(Row.Profession.ToString());
        Professions->SetSelectedIndex(0);
        Setup->AddChildToVerticalBox(Professions);
        Professions->SetVisibility(ESlateVisibility::Collapsed);
        OriginControls=WidgetTree->ConstructWidget<UHorizontalBox>();
        Setup->AddChildToVerticalBox(OriginControls)->SetPadding(FMargin(0,0,0,16));
        auto* Prev=AddButton(*OriginControls,TEXT("PreviousOrigin"),FText::FromString(TEXT(" < ")));
        Prev->OnClicked.AddDynamic(this,&ThisClass::PreviousOrigin);
        auto* Middle=WidgetTree->ConstructWidget<UVerticalBox>();
        auto* Cell=OriginControls->AddChildToHorizontalBox(Middle);
        Cell->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        Cell->SetVerticalAlignment(VAlign_Center);
        OriginName=AddText(*Middle,FText::GetEmpty(),15,Brass,true);
        OriginName->SetJustification(ETextJustify::Center);
        auto* Next=AddButton(*OriginControls,TEXT("NextOrigin"),FText::FromString(TEXT(" > ")));
        Next->OnClicked.AddDynamic(this,&ThisClass::NextOrigin);
        MoveOrigin(0);
    }
    DungeonRehearsalButton = AddButton(*Setup, TEXT("EnterDungeonRehearsalButton"),
        LOCTEXT("DungeonRehearsal", "Enter the dungeon"), true);
    CreateButton = AddButton(*Setup, TEXT("CreateCampaignButton"), LOCTEXT("Create", "Bind character"), true);
    LoadButton = AddButton(*Setup, TEXT("LoadCampaignButton"), LOCTEXT("Load", "Load campaign"));
    EnterButton = AddButton(*Setup, TEXT("EnterStagingButton"), LOCTEXT("Enter", "Practice room"));
    SaveButton = AddButton(*Setup, TEXT("SaveCampaignButton"), LOCTEXT("Save", "Save campaign"));
    Status = AddText(*Setup, FText::GetEmpty(), 14, Parchment, false, TEXT("CampaignStatus"));
    Status->SetAutoWrapText(false);
    Status->SetWrapTextAt(318.0f);

    EquipmentPanel = WidgetTree->ConstructWidget<UVerticalBox>();
    Setup->AddChildToVerticalBox(EquipmentPanel)->SetPadding(FMargin(0, 11, 0, 0));
    AddText(*EquipmentPanel, LOCTEXT("ConduitsHeading", "Conduits"), 19, Brass, true);
    EquippedConduit = AddText(*EquipmentPanel, FText::GetEmpty(), 13, Parchment);
    OwnedConduits = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("OwnedConduits"));
    EquipmentPanel->AddChildToVerticalBox(OwnedConduits)->SetPadding(FMargin(0, 4, 0, 8));
    auto* EquipmentActions = WidgetTree->ConstructWidget<UHorizontalBox>();
    EquipmentPanel->AddChildToVerticalBox(EquipmentActions);
    EquipButton = AddButton(*EquipmentActions, TEXT("EquipConduitButton"), LOCTEXT("EquipConduit", "Equip"));
    UnequipButton = AddButton(*EquipmentActions, TEXT("UnequipConduitButton"), LOCTEXT("UnequipConduit", "Unequip"));

    CharacterPreviewName = AddText(*Preview, LOCTEXT("Unnamed", "Character preview"), 22, Brass, true,
        TEXT("CharacterPreviewName"));
    CharacterPreviewName->SetJustification(ETextJustify::Center);
    CharacterPreviewName->SetAutoWrapText(false);
    CharacterPreviewName->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
    auto* Portrait = AddImage(*Preview, TEXT("CharacterPreview"), 452);
    Portrait->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,
        TEXT("/Game/WarlockStory/UI/CampaignSetup/T_AccursedPortrait.T_AccursedPortrait")), true);

    SpellPanel = WidgetTree->ConstructWidget<UVerticalBox>();
    Preview->AddChildToVerticalBox(SpellPanel)->SetPadding(FMargin(0, 12, 0, 0));
    AddText(*SpellPanel, LOCTEXT("Spells", "Active spell"), 18, Brass, true);
    AssignedSpells = AddText(*SpellPanel, FText::GetEmpty(), 13, Parchment);
    SpellChoice = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("CampaignSpellChoice"));
    SpellPanel->AddChildToVerticalBox(SpellChoice)->SetPadding(FMargin(0, 0, 0, 6));
    EquipSpellButton = AddButton(*SpellPanel, TEXT("EquipCampaignSpellButton"), LOCTEXT("EquipSpell", "Assign spell"));
    EquipSpellButton->OnClicked.AddDynamic(this, &ThisClass::EquipSpellClicked);

    AddText(*Binding, LOCTEXT("Entity", "Ancient entity"), 23, Brass, true)->SetJustification(ETextJustify::Center);
    Entities = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("CampaignEntities"));
    Binding->AddChildToVerticalBox(Entities)->SetPadding(FMargin(0, 0, 0, 12));
    Entities->AddOption(LOCTEXT("ChooseEntity", "Choose an ancient entity").ToString());
    EntityIds.Add(NAME_None);
    if (const auto* State = GetOwningPlayerState<AWarlockStoryPlayerState>())
    {
        for (const auto* Entity : State->GetAvailableEntities())
        {
            EntityIds.Add(Entity->EntityId);
            Entities->AddOption(Entity->DisplayName.ToString());
        }
    }
    Entities->SetSelectedIndex(0);
    Entities->SetVisibility(ESlateVisibility::Collapsed);
    for (UComboBoxString* Picker : {Slots.Get(), Professions.Get(), Entities.Get(), OwnedConduits.Get(), SpellChoice.Get()})
    {
        if (!Picker) continue;
        FComboBoxStyle Style = Picker->GetWidgetStyle();
        Style.ComboButtonStyle.ButtonStyle
            .SetNormal(FSlateRoundedBoxBrush(FLinearColor(.52f,.416f,.299f), 3.f, Brass, 1.f))
            .SetHovered(FSlateRoundedBoxBrush(Brass, 3.f))
            .SetPressed(FSlateRoundedBoxBrush(Parchment, 3.f));
        Picker->SetWidgetStyle(Style);
        Picker->SetContentPadding(FMargin(12, 6));
    }
    BondChoices = WidgetTree->ConstructWidget<UVerticalBox>();
    Binding->AddChildToVerticalBox(BondChoices);
    const auto* PreviewState = GetOwningPlayerState<AWarlockStoryPlayerState>();
    for (int32 Index = 1; PreviewState && Index < EntityIds.Num() && Index <= 3; ++Index)
    {
        const auto* Option = PreviewState->FindEntity(EntityIds[Index]);
        if (!Option) continue;
        auto* Pick = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),
            FName(*FString::Printf(TEXT("BondChoice%d"), Index)));
        FButtonStyle Card;
        Card.SetNormal(Rest).SetHovered(Focus).SetPressed(Focus);
        Pick->SetStyle(Card);
        Cards.Add(Pick);
        auto* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
        Pick->SetContent(Row);
        CastChecked<UButtonSlot>(Row->Slot)->SetHorizontalAlignment(HAlign_Fill);
        auto* Art = WidgetTree->ConstructWidget<UVerticalBox>();
        auto* Thumb = WidgetTree->ConstructWidget<USizeBox>();
        Thumb->SetWidthOverride(109);
        Thumb->SetContent(Art);
        Row->AddChildToHorizontalBox(Thumb)->SetPadding(FMargin(6, 5, 14, 0));
        AddImage(*Art, NAME_None, 112)->SetBrushFromTexture(Option->PreviewPortrait.Get(), true);
        auto* Words = WidgetTree->ConstructWidget<UVerticalBox>();
        auto* WordsSlot = Row->AddChildToHorizontalBox(Words);
        WordsSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        WordsSlot->SetVerticalAlignment(VAlign_Center);
        AddText(*Words, Option->DisplayName, 16, Brass, true);
        AddText(*Words, StaticEnum<EWarlockStoryMagicSchool>()->GetDisplayNameTextByValue(
            static_cast<int64>(Option->PrimarySchool)), 13, Ash);
        if (Index == 1) Pick->OnClicked.AddDynamic(this, &ThisClass::ChooseFirst);
        if (Index == 2) Pick->OnClicked.AddDynamic(this, &ThisClass::ChooseSecond);
        if (Index == 3) Pick->OnClicked.AddDynamic(this, &ThisClass::ChooseThird);
        BondChoices->AddChildToVerticalBox(Pick)->SetPadding(FMargin(0, 2, 0, 10));
    }
    EntityPortrait = AddImage(*Binding, TEXT("AncientEntityPortrait"), 307);
    EntityName = AddText(*Binding, FText::GetEmpty(), 19, Brass, true);
    EntityDetails = AddText(*Binding, FText::GetEmpty(), 14, Parchment, false, TEXT("CampaignEntityDetails"));
    EntityDetails->SetAutoWrapText(false);
    EntityDetails->SetWrapTextAt(364.0f);
    AddText(*Binding, LOCTEXT("Permanent", "This binding is permanent for the campaign."), 13, Ash);

    CreateButton->OnClicked.AddDynamic(this, &ThisClass::CreateClicked);
    LoadButton->OnClicked.AddDynamic(this, &ThisClass::LoadClicked);
    SaveButton->OnClicked.AddDynamic(this, &ThisClass::SaveClicked);
    EnterButton->OnClicked.AddDynamic(this, &ThisClass::EnterClicked);
    DungeonRehearsalButton->OnClicked.AddDynamic(this, &ThisClass::DungeonRehearsalClicked);
    EquipButton->OnClicked.AddDynamic(this, &ThisClass::EquipClicked);
    UnequipButton->OnClicked.AddDynamic(this, &ThisClass::UnequipClicked);
    Slots->OnSelectionChanged.AddDynamic(this, &ThisClass::SelectionChanged);
    Entities->OnSelectionChanged.AddDynamic(this, &ThisClass::SelectionChanged);
    Refresh();

    return Super::RebuildWidget();
}
void UWarlockStoryCampaignMenu::EntitiesSelect(int32 Index)
{
    if (Entities && Entities->GetIsEnabled() && EntityIds.IsValidIndex(Index))
    {
        Entities->SetSelectedIndex(Index);
        Status->SetText(FText::GetEmpty());
        Refresh();
    }
}

void UWarlockStoryCampaignMenu::MoveOrigin(int32 Direction)
{
    if (!Professions || !Professions->GetOptionCount()) return;
    const int32 Count=Professions->GetOptionCount();
    Professions->SetSelectedIndex((Professions->GetSelectedIndex()+Direction+Count)%Count);
    const auto* Route=FVillageRoute::Find(FName(*Professions->GetSelectedOption()));
    if (!Route) return;
    OriginName->SetText(FText::FromString(Route->Profession.ToString()+TEXT("\n")+Route->Village.ToString()));
    const FString Path=TEXT("/Game/WarlockStory/UI/CampaignSetup/T_Origin_")+Route->Village.ToString();
    FSlateBrush Art;
    Art.SetResourceObject(LoadObject<UTexture2D>(nullptr,*Path));
    Art.ImageSize=FVector2D(364,136);
    Art.SetUVRegion(FBox2f(FVector2f(0,.04f),FVector2f(1,.70f)));
    VillageArt->SetBrush(Art);
}

void UWarlockStoryCampaignMenu::UpdatePreviewName(const FText& Name)
{
    if (CharacterPreviewName)
    {
        CharacterPreviewName->SetText(Name.IsEmptyOrWhitespace() ? LOCTEXT("Unnamed", "Character preview") : Name);
    }
}

void UWarlockStoryCampaignMenu::RefreshSlots(int32 SelectedSlot)
{
    Slots->ClearOptions();
    for (int32 SlotIndex = 0; SlotIndex < UWarlockStoryCampaignSave::SlotCount; ++SlotIndex)
    {
        UWarlockStoryCampaignSave* Record = nullptr;
        const auto Result = WarlockStoryCampaignStore::Read(SlotIndex, Record);
        const FText Contents = Record ? FText::FromString(Record->CharacterName)
            : (Result == EWarlockStoryCampaignSlot::Empty ? LOCTEXT("EmptySlot", "Empty")
                : LOCTEXT("UnavailableSlot", "Unavailable"));
        Slots->AddOption(FText::Format(LOCTEXT("SlotDetails", "Slot {0}   ·   {1}"), SlotIndex + 1, Contents).ToString());
    }
    Slots->SetSelectedIndex(SelectedSlot);
}

int32 UWarlockStoryCampaignMenu::GetSlot() const
{
    return Slots->GetSelectedIndex();
}

void UWarlockStoryCampaignMenu::Refresh()
{
    const auto* State = GetOwningPlayerState<AWarlockStoryPlayerState>();
    const auto* Controller = GetOwningPlayer<AWarlockStoryCampaignController>();
    const bool bActive = Controller && Controller->HasCampaign();
    if (State && bActive)
    {
        Slots->SetSelectedIndex(Controller->GetActiveSlot());
        NameInput->SetText(FText::FromString(State->GetPlayerName()));
        UpdatePreviewName(NameInput->GetText());
        if (const auto* Bound = State->GetAncientEntity())
        {
            Entities->SetSelectedIndex(EntityIds.IndexOfByKey(Bound->EntityId));
        }
    }

    const int32 Choice = Entities->GetSelectedIndex();
    const auto* Entity = State && EntityIds.IsValidIndex(Choice) ? State->FindEntity(EntityIds[Choice]) : nullptr;
    BondChoices->SetVisibility(bActive ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    for (int32 I=0; I<Cards.Num(); ++I)
    {
        FButtonStyle Style=Cards[I]->GetStyle();
        const bool Selected=Choice==I+1;
        Style.SetNormal(FSlateRoundedBoxBrush(Selected ? FLinearColor(.095f,.052f,.024f) : FLinearColor(.009f,.010f,.014f),
            3.f,Selected ? Brass : FLinearColor(.20f,.14f,.08f),Selected ? 2.f : 1.f));
        Cards[I]->SetStyle(Style);
    }
    EntityPortrait->GetParent()->GetParent()->SetVisibility(bActive && Entity ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    EntityName->SetJustification(ETextJustify::Center);
    EntityName->SetText(Entity ? Entity->DisplayName : LOCTEXT("NoEntity", "Select an entity"));
    EntityPortrait->SetBrushFromTexture(Entity ? Entity->PreviewPortrait.Get() : nullptr, true);
    EntityPortrait->SetVisibility(Entity && Entity->PreviewPortrait ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
    if (Entity)
    {
        FText Schools = StaticEnum<EWarlockStoryMagicSchool>()->GetDisplayNameTextByValue(static_cast<int64>(Entity->PrimarySchool));
        for (const auto School : Entity->SecondarySchools)
        {
            Schools = FText::Format(LOCTEXT("AppendSchool", "{0}  ·  {1}"), Schools,
                StaticEnum<EWarlockStoryMagicSchool>()->GetDisplayNameTextByValue(static_cast<int64>(School)));
        }
        EntityDetails->SetText(FText::Format(LOCTEXT("BindingDetails", "{0}\n\n{1}"), Schools, Entity->Description));
    }
    else
    {
        EntityDetails->SetText(FText::GetEmpty());
    }

    UWarlockStoryCampaignSave* Record = nullptr;
    const auto SlotStatus = WarlockStoryCampaignStore::Read(GetSlot(), Record);
    const bool bCreating = !bActive && SlotStatus == EWarlockStoryCampaignSlot::Empty;
    Slots->SetIsEnabled(!bActive);
    NameInput->SetIsEnabled(bCreating);
    if (Professions)
    {
        Professions->SetIsEnabled(bCreating);
        OriginControls->SetIsEnabled(bCreating);
        if (bActive && Controller->HasVillageRoute())
            Professions->SetSelectedOption(Controller->ProfessionName().ToString());
        MoveOrigin(0);
    }
    if (!bActive && Status->GetText().IsEmpty())
    {
        if (bCreating && !Entity) Status->SetText(LOCTEXT("PickCard","Select an entity portrait to unlock binding."));
        else if (!bCreating) Status->SetText(LOCTEXT("Existing","Load this character or choose an empty slot to create another."));
    }
    Entities->SetIsEnabled(bCreating);
    BondChoices->SetIsEnabled(bCreating);
    CreateButton->SetVisibility(!bCreating ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    LoadButton->SetVisibility(bActive || bCreating ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    CreateButton->SetIsEnabled(bCreating && Entity);
    LoadButton->SetIsEnabled(!bActive && SlotStatus == EWarlockStoryCampaignSlot::Ready);
    SaveButton->SetVisibility(bActive ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    EnterButton->SetVisibility(bActive ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (auto* Caption = Cast<UTextBlock>(DungeonRehearsalButton->GetContent()))
        Caption->SetText(Controller && Controller->NeedsAwakening()
            ? (Controller->HasVillageRoute() ? FText::FromString(TEXT("Start campaign  /  ")+Controller->VillageName().ToString()) : LOCTEXT("Awaken", "Begin awakening")) : LOCTEXT("EnterDungeon", "Enter the dungeon"));
    DungeonRehearsalButton->SetVisibility(Controller && Controller->CanEnterDungeonRehearsal()
        ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    EquipmentPanel->SetVisibility(bActive && State && !State->GetConduits().IsEmpty() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    SpellPanel->SetVisibility(bActive ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (bActive)
    {
        RefreshEquipment();
        RefreshSpellChoices();
    }
}

void UWarlockStoryCampaignMenu::RefreshEquipment()
{
    const auto* State = GetOwningPlayerState<AWarlockStoryPlayerState>();
    if (!State)
    {
        return;
    }
    const int32 PriorChoice = OwnedConduits->GetSelectedIndex();
    ConduitIds.Reset();
    OwnedConduits->ClearOptions();
    FText Active = LOCTEXT("NoConduit", "No conduit equipped");
    for (const auto& Item : State->GetConduits())
    {
        const auto* Definition = State->FindConduitDefinition(Item.DefinitionId);
        if (!Definition)
        {
            continue;
        }
        ConduitIds.Add(Item.InstanceId);
        OwnedConduits->AddOption(FText::Format(LOCTEXT("InventoryEntry", "{0}. {1}"),
            ConduitIds.Num(), Definition->DisplayName).ToString());
        if (State->GetEquippedConduitId() == Item.InstanceId)
        {
            Active = FText::Format(LOCTEXT("EquippedDetail", "Equipped · {0}\n{1}"),
                Definition->DisplayName, Definition->RuneDescription);
        }
    }
    if (ConduitIds.IsEmpty())
    {
        OwnedConduits->AddOption(LOCTEXT("EmptyEquipment", "No conduits collected").ToString());
    }
    OwnedConduits->SetSelectedIndex(FMath::Clamp(PriorChoice, 0, FMath::Max(0, ConduitIds.Num() - 1)));
    OwnedConduits->SetIsEnabled(!ConduitIds.IsEmpty());
    EquippedConduit->SetText(Active);
    EquipButton->SetIsEnabled(!ConduitIds.IsEmpty());
    UnequipButton->SetIsEnabled(State->GetEquippedConduitId().IsValid());
}

void UWarlockStoryCampaignMenu::RefreshSpellChoices()
{
    const auto* Pawn = Cast<AWarlockStoryCharacter>(GetOwningPlayerPawn());
    const auto* Casting = Pawn ? Pawn->GetSpellcasting() : nullptr;
    if (!Casting)
    {
        return;
    }

    const FString PriorSpell = SpellChoice->GetSelectedOption();
    SpellIndices.Reset();
    SpellChoice->ClearOptions();
    const auto& Available = Casting->GetAvailableSpells();
    for (int32 Index = 0; Index < Available.Num(); ++Index)
    {
        const auto* Spell = Available[Index].Get();
        if (Spell && Casting->CanUseSpell(Spell))
        {
            SpellIndices.Add(Index);
            SpellChoice->AddOption(Spell->DisplayName.ToString());
        }
    }
    if (!SpellIndices.IsEmpty())
    {
        SpellChoice->SetSelectedIndex(FMath::Max(0, SpellChoice->FindOptionIndex(PriorSpell)));
    }
    EquipSpellButton->SetIsEnabled(!SpellIndices.IsEmpty());

    const auto* Equipped = Casting->GetPrimarySpell();
    AssignedSpells->SetText(FText::Format(LOCTEXT("TwoHands", "Both hands   /   {0}"),
        Equipped ? Equipped->DisplayName : LOCTEXT("EmptySpellSlot", "Empty")));
}

void UWarlockStoryCampaignMenu::EquipSpellClicked()
{
    auto* Pawn = Cast<AWarlockStoryCharacter>(GetOwningPlayerPawn());
    const int32 Choice = SpellChoice->GetSelectedIndex();
    if (Pawn && SpellIndices.IsValidIndex(Choice))
    {
        Pawn->GetSpellcasting()->RequestEquipSpell(EWarlockStorySpellSlot::LeftHand, SpellIndices[Choice]);
        RefreshSpellChoices();
    }
}

void UWarlockStoryCampaignMenu::EquipClicked()
{
    auto* State = GetOwningPlayerState<AWarlockStoryPlayerState>();
    const int32 Selected = OwnedConduits->GetSelectedIndex();
    if (State && ConduitIds.IsValidIndex(Selected))
    {
        Status->SetText(State->EquipConduit(ConduitIds[Selected])
            ? LOCTEXT("Equipped", "Conduit equipped. Its rune is available in the spell loadout.")
            : LOCTEXT("EquipFailed", "Conduit unavailable for your binding, already equipped, or cooling down."));
        RefreshEquipment();
        RefreshSpellChoices();
    }
}

void UWarlockStoryCampaignMenu::UnequipClicked()
{
    if (auto* State = GetOwningPlayerState<AWarlockStoryPlayerState>())
    {
        Status->SetText(State->EquipConduit(FGuid())
            ? LOCTEXT("Unequipped", "Conduit unequipped.")
            : LOCTEXT("UnequipFailed", "Wait for the conduit spell to finish cooling down."));
        RefreshEquipment();
        RefreshSpellChoices();
    }
}

void UWarlockStoryCampaignMenu::SelectionChanged(FString Item, ESelectInfo::Type Method)
{
    if (Method != ESelectInfo::Direct)
    {
        Status->SetText(FText::GetEmpty());
        Refresh();
    }
}

void UWarlockStoryCampaignMenu::CreateClicked()
{
    if (auto* Controller = GetOwningPlayer<AWarlockStoryCampaignController>())
    {
        FText Message;
        const int32 Choice = Entities->GetSelectedIndex();
        const int32 SlotIndex = GetSlot();
        if (Controller->CreateCampaign(SlotIndex, NameInput->GetText().ToString(),
            EntityIds.IsValidIndex(Choice) ? EntityIds[Choice] : NAME_None, Message, Professions ? FName(*Professions->GetSelectedOption()) : NAME_None))
        {
            RefreshSlots(SlotIndex);
        }
        Status->SetText(Message);
        Refresh();
    }
}

void UWarlockStoryCampaignMenu::LoadClicked()
{
    if (auto* Controller = GetOwningPlayer<AWarlockStoryCampaignController>())
    {
        FText Message;
        Controller->LoadCampaign(GetSlot(), Message);
        Status->SetText(Message);
        Refresh();
    }
}

void UWarlockStoryCampaignMenu::SaveClicked()
{
    if (auto* Controller = GetOwningPlayer<AWarlockStoryCampaignController>())
    {
        Status->SetText(Controller->SaveCampaign()
            ? LOCTEXT("Saved", "Campaign saved.") : LOCTEXT("SaveFailed", "Unable to save the campaign."));
    }
}

void UWarlockStoryCampaignMenu::EnterClicked()
{
    if (auto* Controller = GetOwningPlayer<AWarlockStoryCampaignController>())
    {
        Controller->EnterStaging();
    }
}

void UWarlockStoryCampaignMenu::DungeonRehearsalClicked()
{
    if (auto* Controller = GetOwningPlayer<AWarlockStoryCampaignController>())
    {
        FText Message;
        if (!Controller->EnterDungeonRehearsal(Message))
        {
            Status->SetText(Message);
        }
    }
}

#undef LOCTEXT_NAMESPACE
