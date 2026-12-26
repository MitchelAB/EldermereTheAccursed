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
#include "WarlockStoryConduit.h"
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

    EquipmentPanel = WidgetTree->ConstructWidget<UVerticalBox>();
    Layout->AddChildToVerticalBox(EquipmentPanel)->SetPadding(FMargin(0, 10, 0, 0));
    EquippedConduit = WidgetTree->ConstructWidget<UTextBlock>();
    EquippedConduit->SetWrapTextAt(560.0f);
    EquipmentPanel->AddChildToVerticalBox(EquippedConduit);
    OwnedConduits = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("OwnedConduits"));
    EquipmentPanel->AddChildToVerticalBox(OwnedConduits)->SetPadding(FMargin(0, 4, 0, 4));

    auto* Actions = WidgetTree->ConstructWidget<UHorizontalBox>();
    Layout->AddChildToVerticalBox(Actions)->SetPadding(FMargin(0, 10, 0, 0));
    auto* EquipmentActions = WidgetTree->ConstructWidget<UHorizontalBox>();
    EquipmentPanel->AddChildToVerticalBox(EquipmentActions);
    const auto AddButton = [this](UHorizontalBox& Row, FName WidgetName, FText Caption)
    {
        auto* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), WidgetName);
        auto* Label = WidgetTree->ConstructWidget<UTextBlock>();
        Label->SetText(Caption);
        Button->SetContent(Label);
        Row.AddChildToHorizontalBox(Button)->SetPadding(FMargin(0, 0, 10, 0));
        return Button;
    };
    CreateButton = AddButton(*Actions, TEXT("CreateCampaignButton"), LOCTEXT("Create", "Create and bind"));
    LoadButton = AddButton(*Actions, TEXT("LoadCampaignButton"), LOCTEXT("Load", "Load campaign"));
    SaveButton = AddButton(*Actions, TEXT("SaveCampaignButton"), LOCTEXT("Save", "Save campaign"));
    EnterButton = AddButton(*Actions, TEXT("EnterStagingButton"), LOCTEXT("Enter", "Enter staging"));
    EquipButton = AddButton(*EquipmentActions, TEXT("EquipConduitButton"), LOCTEXT("EquipConduit", "Equip conduit"));
    UnequipButton = AddButton(*EquipmentActions, TEXT("UnequipConduitButton"), LOCTEXT("UnequipConduit", "Unequip conduit"));
    CreateButton->OnClicked.AddDynamic(this, &ThisClass::CreateClicked);
    LoadButton->OnClicked.AddDynamic(this, &ThisClass::LoadClicked);
    SaveButton->OnClicked.AddDynamic(this, &ThisClass::SaveClicked);
    EnterButton->OnClicked.AddDynamic(this, &ThisClass::EnterClicked);
    EquipButton->OnClicked.AddDynamic(this, &ThisClass::EquipClicked);
    UnequipButton->OnClicked.AddDynamic(this, &ThisClass::UnequipClicked);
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
    EquipmentPanel->SetVisibility(bActive ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (bActive)
    {
        RefreshEquipment();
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
