#include "WarlockStoryCampaignSetup.h"

#include "Blueprint/UserWidget.h"
#include "VillageRoute.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryCampaignMenu.h"
#include "WarlockStoryCampaignSave.h"
#include "WarlockStoryCampaignStore.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"

#define LOCTEXT_NAMESPACE "CampaignSetup"

namespace
{
    constexpr TCHAR FirstPassage[] = TEXT("/Game/WarlockStory/Campaign/L_FirstPassage");
    constexpr TCHAR AwakeningMap[] = TEXT("/Game/WarlockStory/Dev/Opening/L_Awakening");
    const FName AwakeningGate(TEXT("RehearsalAwakened"));
    constexpr TCHAR DungeonRehearsalMap[] = TEXT("/Game/WarlockStory/Dev/Dungeon/L_DungeonBlockout");
    constexpr TCHAR RehearsalSlotOption[] = TEXT("DungeonRehearsalSlot");
    constexpr TCHAR RecoverySlotOption[] = TEXT("DungeonRecoverySlot");

    bool IsDungeonRehearsalEnabled()
    {
        FGuid RunId;
        return FParse::Param(FCommandLine::Get(), TEXT("WarlockChapterRehearsal"))
            && (WarlockStoryCampaignStore::TryGetIsolatedProfile(RunId) || WarlockStoryCampaignStore::IsLocalChapterProfile());
    }
}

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
    if (!HasCampaign() && !TryResumeDungeonRehearsal())
    {
        CampaignMenu();
    }
}

void AWarlockStoryCampaignController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    if (auto* DungeonPawn = Cast<AWarlockStoryCharacter>(InPawn); DungeonPawn && IsDungeonBlockout())
    {
        // Load the rehearsal rig before first sight of the boss so its material
        // permutations can finish compiling during the introductory lesson.
        if (IsLocalController() && !CreaturePreload)
            CreaturePreload=UAssetManager::GetStreamableManager().RequestAsyncLoad(
                TArray<FSoftObjectPath>{
                    FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/Highland/SK_Stag.SK_Stag")),
                    FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/Highland/SK_Ram.SK_Ram")),
                    FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/Highland/SK_Spider.SK_Spider"))});
        DungeonPawn->GetResources()->OnHealthDepleted.RemoveAll(this);
        DungeonPawn->GetResources()->OnHealthDepleted.AddUObject(this, &ThisClass::OnDungeonHealthDepleted);
    }
}

void AWarlockStoryCampaignController::OnUnPossess()
{
    if (auto* DungeonPawn = Cast<AWarlockStoryCharacter>(GetPawn()))
    {
        DungeonPawn->GetResources()->OnHealthDepleted.RemoveAll(this);
    }
    Super::OnUnPossess();
}

bool AWarlockStoryCampaignController::CanManageCampaign() const
{
    return HasAuthority() && IsLocalController() && !bDungeonRecoveryPending
        && AWarlockStoryCampaignGameMode::IsCampaignStaging(this);
}

void AWarlockStoryCampaignController::CampaignMenu()
{
    if (!CanManageCampaign() || IsValid(Menu) || (IsAwakening() && HasCampaign()))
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
    PendingStarterId = Record.SelectedSpellId;
    ActiveSlot = Slot;
    PrepareStarterSpells();
    return true;
}

bool AWarlockStoryCampaignController::CreateCampaign(int32 Slot, const FString& CharacterName, FName EntityId, FText& Message, FName Profession)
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
    if (!Profession.IsNone())
    {
        const auto* Route=FVillageRoute::Find(Profession);
        if (!Route) { Message=LOCTEXT("BadProfession","Choose a valid profession."); return false; }
        Record->StoryGates.Add(Route->Gate());
    }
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

    bNewCharacter = true;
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
    if (const auto* CampaignPawn = Cast<AWarlockStoryCharacter>(GetPawn()))
    {
        if (const auto* Equipped = CampaignPawn->GetSpellcasting()->GetPrimarySpell())
        {
            ActiveCampaign->SelectedSpellId = Equipped->CatalogueId;
        }
    }
    ActiveCampaign->StoryGates = State->GetStoryGates();
    ActiveCampaign->Corruption = State->GetCorruption();
    ActiveCampaign->Conduits = State->GetConduits();
    ActiveCampaign->EquippedConduitId = State->GetEquippedConduitId();
    return WarlockStoryCampaignStore::Write(ActiveSlot, *ActiveCampaign, false);
}

void AWarlockStoryCampaignController::PrepareStarterSpells()
{
    if (FVillageRoute::InVillage(GetWorld())) return;
    auto* CampaignPawn = Cast<AWarlockStoryCharacter>(GetPawn());
    auto* Casting = CampaignPawn ? CampaignPawn->GetSpellcasting() : nullptr;
    if (!Casting || !Casting->HasBegunPlay() || !ActiveCampaign)
    {
        return;
    }
    Casting->GrantStagingSpells();
    if (const auto* State = GetPlayerState<AWarlockStoryPlayerState>())
    {
        Casting->SetEquipmentSpell(State->GetEquippedConduitSpell());
    }
    if (!PendingStarterId.IsNone())
    {
        const int32 Index = Casting->GetAvailableSpells().IndexOfByPredicate([this](const auto& Spell)
        {
            return Spell && Spell->CatalogueId == PendingStarterId;
        });
        if (Index != INDEX_NONE)
        {
            Casting->RequestEquipSpell(EWarlockStorySpellSlot::LeftHand, Index);
        }
        PendingStarterId = NAME_None;
    }
}

void AWarlockStoryCampaignController::EnterStaging()
{
    if (!HasCampaign())
    {
        return;
    }
    PrepareStarterSpells();
    if (IsValid(Menu))
    {
        Menu->RemoveFromParent();
        Menu = nullptr;
    }
    SetInputMode(FInputModeGameOnly());
    bShowMouseCursor = false;
}

bool AWarlockStoryCampaignController::CanEnterDungeonRehearsal() const
{
    return CanManageCampaign() && IsDungeonRehearsalEnabled() && HasCampaign() && !bDungeonTravelRequested
        && GetWorld()->GetMapName() == TEXT("L_CampaignSetup");
}

bool AWarlockStoryCampaignController::EnterDungeonRehearsal(FText& Message)
{
    const auto* Route=FVillageRoute::Find(ProfessionName());
    if ((NeedsAwakening() && !FPackageName::DoesPackageExist(Route ? Route->Map() : FString(AwakeningMap))) || !CanEnterDungeonRehearsal() || !FPackageName::DoesPackageExist(Route ? FirstPassage : DungeonRehearsalMap))
    {
        Message = LOCTEXT("RehearsalUnavailable", "Dungeon rehearsal is unavailable.");
        return false;
    }
    if (!SaveCampaign())
    {
        Message = LOCTEXT("RehearsalSaveFailed", "Save failed. Retry before entering the dungeon rehearsal.");
        return false;
    }

    if (bNewCharacter && NeedsAwakening() && Route)
    {
        bDungeonTravelRequested = true;
        UGameplayStatics::OpenLevel(this, TEXT("/Game/WarlockStory/Campaign/Opening/L_BlackDawnOpening"),
            true, FString::Printf(TEXT("PrologueSlot=%d"), ActiveSlot));
        return true;
    }
    OpenRehearsalMap(NeedsAwakening());
    return true;
}

FName AWarlockStoryCampaignController::ProfessionName() const
{
    if (ActiveCampaign)
        for (const auto& Route:FVillageRoute::All())
            if (ActiveCampaign->StoryGates.Contains(Route.Gate())) return Route.Profession;
    return NAME_None;
}

FName AWarlockStoryCampaignController::VillageName() const
{
    const auto* Route=FVillageRoute::Find(ProfessionName());
    return Route ? Route->Village : NAME_None;
}

bool AWarlockStoryCampaignController::NeedsAwakening() const
{
    return (HasVillageRoute() || FParse::Param(FCommandLine::Get(), TEXT("WarlockAwakening")))
        && ActiveCampaign && !ActiveCampaign->StoryGates.Contains(AwakeningGate)
        && !ActiveCampaign->StoryGates.Contains(TutorialStartedGate);
}

void AWarlockStoryCampaignController::OpenRehearsalMap(bool bOpening)
{
    bDungeonTravelRequested = true;
    const auto* Route=FVillageRoute::Find(ProfessionName());
    const FName Target=bOpening && Route ? FName(*Route->Map()) : FName(bOpening ? AwakeningMap : (Route ? FirstPassage : DungeonRehearsalMap));
    UGameplayStatics::OpenLevel(this, Target, true,
        FString::Printf(TEXT("%s=%d%s"), RehearsalSlotOption, ActiveSlot,
            !bOpening && IsAwakening() ? TEXT("?FromAwakening") : TEXT("")));
}

bool AWarlockStoryCampaignController::TryResumeDungeonRehearsal()
{
    if (!CanManageCampaign() || (!IsDungeonBlockout() && !IsAwakening()))
    {
        return false;
    }

    const FString& Options = GetWorld()->GetAuthGameMode()->OptionsString;
    const bool bRecovery = UGameplayStatics::HasOption(Options, RecoverySlotOption);
    if (!bRecovery && !IsDungeonRehearsalEnabled())
    {
        return false;
    }
    const FString Option = UGameplayStatics::ParseOption(Options, bRecovery ? RecoverySlotOption : RehearsalSlotOption);
    int32 Slot = INDEX_NONE;
    FText Message;
    if (Option.IsEmpty() || !LexTryParseString(Slot, *Option) || Slot < 0 || Slot >= UWarlockStoryCampaignSave::SlotCount
        || !LoadCampaign(Slot, Message))
    {
        return false;
    }

    // The controller starts playing before the streamed-in pawn starts its components.
    GetWorldTimerManager().SetTimerForNextTick([thisWeak = TWeakObjectPtr<AWarlockStoryCampaignController>(this)] {
        if (auto* PC = thisWeak.Get())
        {
            PC->EnterStaging();
            if (PC->GetWorld()->GetMapName()==TEXT("L_FirstPassage"))
            {
                PC->BeginTutorialTrial();
                PC->PreparePassage();
            }
            if (PC->IsDungeonBlockout() && UGameplayStatics::HasOption(PC->GetWorld()->GetAuthGameMode()->OptionsString, TEXT("FromAwakening")))
            {
                PC->PlayerCameraManager->StartCameraFade(1,0,1.3f,FLinearColor::Black);
                PC->GetPlayerState<AWarlockStoryPlayerState>()->SetStoryGate(AwakeningGate, true);
                if (!PC->SaveCampaign())
                    UE_LOG(LogTemp, Warning, TEXT("Awakening checkpoint failed. The previous setup save remains available."));
            }
        }
    });
    return true;
}

bool AWarlockStoryCampaignController::IsDungeonBlockout() const
{
    return AWarlockStoryCampaignGameMode::IsCampaignStaging(this) && FVillageRoute::InDungeon(GetWorld());
}

void AWarlockStoryCampaignController::OnDungeonHealthDepleted()
{
    auto* DungeonPawn = Cast<AWarlockStoryCharacter>(GetPawn());
    if (!DungeonPawn || !IsDungeonBlockout() || !CanManageCampaign() || !HasCampaign())
    {
        return;
    }

    bDungeonRecoveryPending = true;
    DungeonPawn->DisableInput(this);
    DungeonPawn->GetCharacterMovement()->StopMovementImmediately();
    DungeonPawn->GetCharacterMovement()->DisableMovement();
    GetWorldTimerManager().SetTimer(DungeonRecoveryTimer, this, &ThisClass::ReloadDungeonCheckpoint, 1.25f, false);
}

void AWarlockStoryCampaignController::ReloadDungeonCheckpoint()
{
    UGameplayStatics::OpenLevel(this, FName(GetWorld()->GetMapName()==TEXT("L_FirstPassage") ? FirstPassage : DungeonRehearsalMap), true,
        FString::Printf(TEXT("%s=%d"), RecoverySlotOption, ActiveSlot));
}

#undef LOCTEXT_NAMESPACE
