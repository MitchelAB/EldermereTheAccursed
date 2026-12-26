#include "WarlockStoryCampaignSetup.h"

#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryCampaignMenu.h"
#include "WarlockStoryCampaignSave.h"
#include "WarlockStoryCampaignStore.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStorySpellcastingComponent.h"

#define LOCTEXT_NAMESPACE "CampaignSetup"

AWarlockStoryCampaignGameMode::AWarlockStoryCampaignGameMode()
{
    PlayerControllerClass = AWarlockStoryCampaignController::StaticClass();
}

bool AWarlockStoryCampaignGameMode::IsCampaignStaging(const UObject* Context)
{
    const auto* World = Context ? Context->GetWorld() : nullptr;
    return World && World->GetNetMode() == NM_Standalone
        && World->GetAuthGameMode<AWarlockStoryCampaignGameMode>() != nullptr;
}

void AWarlockStoryCampaignGameMode::PreLogin(const FString& Options, const FString& Address,
    const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
    Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
    if (GetNetMode() != NM_Standalone)
    {
        ErrorMessage = TEXT("Campaign setup occurs before co-op is available.");
    }
}

void AWarlockStoryCampaignController::BeginPlayingState()
{
    Super::BeginPlayingState();
    if (!HasCampaign())
    {
        CampaignMenu();
    }
}

bool AWarlockStoryCampaignController::CanManageCampaign() const
{
    return HasAuthority() && IsLocalController() && AWarlockStoryCampaignGameMode::IsCampaignStaging(this);
}

void AWarlockStoryCampaignController::CampaignMenu()
{
    if (!CanManageCampaign() || IsValid(Menu))
    {
        return;
    }

    Menu = CreateWidget<UWarlockStoryCampaignMenu>(this, UWarlockStoryCampaignMenu::StaticClass());
    if (Menu)
    {
        Menu->SetIsFocusable(true);
        Menu->AddToPlayerScreen(100);
        FInputModeUIOnly InputMode;
        InputMode.SetWidgetToFocus(Menu->TakeWidget());
        SetInputMode(InputMode);
        bShowMouseCursor = true;
    }
}

bool AWarlockStoryCampaignController::ApplyCampaign(int32 Slot, UWarlockStoryCampaignSave& Record)
{
    auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    if (!State || !State->BindAncientEntity(Record.EntityId))
    {
        return false;
    }
    State->SetPlayerName(Record.CharacterName);
    State->RestoreCampaignCorruption(Record.Corruption);
    State->RestoreCampaignEquipment(Record.Conduits, Record.EquippedConduitId);
    for (const FName Gate : Record.StoryGates)
    {
        State->SetStoryGate(Gate, true);
    }
    ActiveCampaign = &Record;
    ActiveSlot = Slot;
    return true;
}

bool AWarlockStoryCampaignController::CreateCampaign(int32 Slot, const FString& CharacterName, FName EntityId, FText& Message)
{
    auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    if (!CanManageCampaign() || !State || HasCampaign() || State->GetAncientEntity())
    {
        Message = LOCTEXT("CreationUnavailable", "Start a new campaign setup session to choose another binding.");
        return false;
    }

    const FString Name = CharacterName.TrimStartAndEnd();
    if (!UWarlockStoryCampaignSave::IsValidName(Name) || !State->FindEntity(EntityId))
    {
        Message = LOCTEXT("MissingChoices", "Enter a name of 1–32 characters and select an ancient entity.");
        return false;
    }

    auto* Record = NewObject<UWarlockStoryCampaignSave>(this);
    Record->Version = UWarlockStoryCampaignSave::CurrentVersion;
    Record->CampaignId = FGuid::NewGuid();
    Record->CharacterName = Name;
    Record->EntityId = EntityId;
    if (!WarlockStoryCampaignStore::Write(Slot, *Record, true))
    {
        Message = LOCTEXT("CreateFailed", "Could not create the campaign. Check that the slot is empty and writable.");
        return false;
    }
    if (!ApplyCampaign(Slot, *Record))
    {
        Message = LOCTEXT("StoredButNotApplied", "The campaign was saved. Reopen campaign setup to load it.");
        return false;
    }

    Message = LOCTEXT("CampaignCreated", "Campaign created. Your entity binding has been saved.");
    return true;
}

bool AWarlockStoryCampaignController::LoadCampaign(int32 Slot, FText& Message)
{
    auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    if (!CanManageCampaign() || !State || HasCampaign() || State->GetAncientEntity())
    {
        Message = LOCTEXT("LoadUnavailable", "Restart campaign setup to load a different campaign.");
        return false;
    }

    UWarlockStoryCampaignSave* Record = nullptr;
    switch (WarlockStoryCampaignStore::Read(Slot, Record))
    {
    case EWarlockStoryCampaignSlot::Ready:
        if (ApplyCampaign(Slot, *Record))
        {
            Message = LOCTEXT("CampaignLoaded", "Campaign loaded with its permanent binding.");
            return true;
        }
        Message = LOCTEXT("EntityUnavailable", "The saved entity is unavailable in this build.");
        return false;
    case EWarlockStoryCampaignSlot::Unsupported:
        Message = LOCTEXT("Unsupported", "This campaign uses a different save version.");
        return false;
    case EWarlockStoryCampaignSlot::Empty:
        Message = LOCTEXT("Empty", "This save slot is empty.");
        return false;
    default:
        Message = LOCTEXT("Unreadable", "This save slot cannot be read.");
        return false;
    }
}

bool AWarlockStoryCampaignController::SaveCampaign()
{
    const auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    if (!CanManageCampaign() || !ActiveCampaign || !State)
    {
        return false;
    }
    ActiveCampaign->StoryGates = State->GetStoryGates();
    ActiveCampaign->Corruption = State->GetCorruption();
    ActiveCampaign->Conduits = State->GetConduits();
    ActiveCampaign->EquippedConduitId = State->GetEquippedConduitId();
    return WarlockStoryCampaignStore::Write(ActiveSlot, *ActiveCampaign, false);
}

void AWarlockStoryCampaignController::EnterStaging()
{
    if (HasCampaign() && IsValid(Menu))
    {
        if (auto* StagingPawn = Cast<AWarlockStoryCharacter>(GetPawn()))
        {
            StagingPawn->GetSpellcasting()->GrantStagingSpells();
            if (const auto* State = GetPlayerState<AWarlockStoryPlayerState>())
            {
                StagingPawn->GetSpellcasting()->SetEquipmentSpell(State->GetEquippedConduitSpell());
            }
        }
        Menu->RemoveFromParent();
        Menu = nullptr;
        SetInputMode(FInputModeGameOnly());
        bShowMouseCursor = false;
    }
}

#undef LOCTEXT_NAMESPACE
