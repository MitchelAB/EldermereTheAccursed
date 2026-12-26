#include "WarlockStoryCampaignMenu.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryCampaignSave.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCampaignStore.h"
#include "WarlockStoryPlayerState.h"

#define LOCTEXT_NAMESPACE "CampaignMenu"

TSharedRef<SWidget> UWarlockStoryCampaignMenu::RebuildWidget()
{
    if (WidgetTree->RootWidget)
    {
        return Super::RebuildWidget();
    }

    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget = Canvas;
    auto* Backdrop = WidgetTree->ConstructWidget<UBorder>();
    Backdrop->SetBrushColor(FLinearColor(0.018f, 0.014f, 0.025f, 0.97f));
    auto* BackdropSlot = Canvas->AddChildToCanvas(Backdrop);
    BackdropSlot->SetAnchors(FAnchors(0, 0, 1, 1));
    BackdropSlot->SetOffsets(FMargin(0));

    auto* Panel = WidgetTree->ConstructWidget<UBorder>();
    Panel->SetBrushColor(FLinearColor(0.055f, 0.041f, 0.070f, 1.0f));
    Panel->SetPadding(FMargin(24));
    auto* PanelSlot = Canvas->AddChildToCanvas(Panel);
    PanelSlot->SetAnchors(FAnchors(0.5, 0.5));
    PanelSlot->SetAlignment(FVector2D(0.5, 0.5));
    PanelSlot->SetOffsets(FMargin(0, 0, 620, 0));
    PanelSlot->SetAutoSize(true);
    auto* Layout = WidgetTree->ConstructWidget<UVerticalBox>();
    Panel->SetContent(Layout);

    const auto AddText = [this, Layout](FText Text, int32 Size, FLinearColor Color)
    {
        auto* Label = WidgetTree->ConstructWidget<UTextBlock>();
        FSlateFontInfo Font = Label->GetFont();
        Font.Size = Size;
        Label->SetFont(Font);
        Label->SetText(Text);
        Label->SetColorAndOpacity(FSlateColor(Color));
        Label->SetWrapTextAt(560.0f);
        Layout->AddChildToVerticalBox(Label)->SetPadding(FMargin(0, 3, 0, 6));
        return Label;
    };
    const FLinearColor Gold(0.84f, 0.67f, 0.42f);
    const FLinearColor Ink(0.86f, 0.82f, 0.91f);
    AddText(LOCTEXT("Title", "WarlockStory"), 35, Gold);
    AddText(LOCTEXT("Subtitle", "Campaign setup"), 19, Ink);
    AddText(LOCTEXT("SaveSlot", "Save slot"), 12, Gold);
    Slots = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("CampaignSlots"));
    Layout->AddChildToVerticalBox(Slots)->SetPadding(FMargin(0, 0, 0, 10));
    RefreshSlots(0);

    AddText(LOCTEXT("CharacterName", "Character name"), 12, Gold);
    NameInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("CampaignName"));
    NameInput->SetHintText(LOCTEXT("NameHint", "Enter a character name"));
    Layout->AddChildToVerticalBox(NameInput)->SetPadding(FMargin(0, 0, 0, 10));

    AddText(LOCTEXT("Entity", "Ancient entity"), 12, Gold);
    Entities = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("CampaignEntities"));
    Layout->AddChildToVerticalBox(Entities)->SetPadding(FMargin(0, 0, 0, 4));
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
    EntityDetails = AddText(FText::GetEmpty(), 13, Ink);
    AddText(LOCTEXT("Permanent", "This binding is permanent for the campaign."), 12, Gold);
    Status = AddText(FText::GetEmpty(), 13, Ink);

    auto* Actions = WidgetTree->ConstructWidget<UHorizontalBox>();
    Layout->AddChildToVerticalBox(Actions)->SetPadding(FMargin(0, 10, 0, 0));
    const auto AddButton = [this, Actions](FName WidgetName, FText Caption)
    {
        auto* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), WidgetName);
        auto* Label = WidgetTree->ConstructWidget<UTextBlock>();
        Label->SetText(Caption);
        Button->SetContent(Label);
        Actions->AddChildToHorizontalBox(Button)->SetPadding(FMargin(0, 0, 10, 0));
        return Button;
    };
    CreateButton = AddButton(TEXT("CreateCampaignButton"), LOCTEXT("Create", "Create and bind"));
    LoadButton = AddButton(TEXT("LoadCampaignButton"), LOCTEXT("Load", "Load campaign"));
    SaveButton = AddButton(TEXT("SaveCampaignButton"), LOCTEXT("Save", "Save campaign"));
    EnterButton = AddButton(TEXT("EnterStagingButton"), LOCTEXT("Enter", "Enter staging"));
    CreateButton->OnClicked.AddDynamic(this, &ThisClass::CreateClicked);
    LoadButton->OnClicked.AddDynamic(this, &ThisClass::LoadClicked);
    SaveButton->OnClicked.AddDynamic(this, &ThisClass::SaveClicked);
    EnterButton->OnClicked.AddDynamic(this, &ThisClass::EnterClicked);
    Slots->OnSelectionChanged.AddDynamic(this, &ThisClass::SelectionChanged);
    Entities->OnSelectionChanged.AddDynamic(this, &ThisClass::SelectionChanged);
    Refresh();

    return Super::RebuildWidget();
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
        if (const auto* Bound = State->GetAncientEntity())
        {
            Entities->SetSelectedIndex(EntityIds.IndexOfByKey(Bound->EntityId));
        }
    }

    const int32 Choice = Entities->GetSelectedIndex();
    const auto* Entity = State && EntityIds.IsValidIndex(Choice) ? State->FindEntity(EntityIds[Choice]) : nullptr;
    EntityDetails->SetText(Entity ? Entity->Description : FText::GetEmpty());

    UWarlockStoryCampaignSave* Record = nullptr;
    const auto SlotStatus = WarlockStoryCampaignStore::Read(GetSlot(), Record);
    const bool bCreating = !bActive && SlotStatus == EWarlockStoryCampaignSlot::Empty;
    Slots->SetIsEnabled(!bActive);
    NameInput->SetIsEnabled(bCreating);
    Entities->SetIsEnabled(bCreating);
    CreateButton->SetVisibility(bActive ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    LoadButton->SetVisibility(bActive ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    CreateButton->SetIsEnabled(bCreating && Entity);
    LoadButton->SetIsEnabled(!bActive && SlotStatus == EWarlockStoryCampaignSlot::Ready);
    SaveButton->SetVisibility(bActive ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    EnterButton->SetVisibility(bActive ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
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
            EntityIds.IsValidIndex(Choice) ? EntityIds[Choice] : NAME_None, Message))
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

#undef LOCTEXT_NAMESPACE
