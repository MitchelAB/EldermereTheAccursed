#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Engine/Engine.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryCampaignMenu.h"
#include "WarlockStoryCampaignSave.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCampaignStore.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"

namespace
{
    const FName BoundEntity(TEXT("WitheredKing"));
    const FName TestGate(TEXT("Fixture.CampaignSave"));
    const FString CampaignFixtureName(TEXT("Avery Test"));

    AWarlockStoryCampaignController* FindController(FAutomationTestBase& Test, FGuid& RunId)
    {
        FString RunText;
        if (!FParse::Value(FCommandLine::Get(), TEXT("WarlockCampaignTestRun="), RunText)
            || !FGuid::Parse(RunText, RunId))
        {
            Test.AddError(TEXT("Run with an isolated -WarlockCampaignTestRun GUID."));
            return nullptr;
        }
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (World && World->WorldType == EWorldType::Game && World->GetNetMode() == NM_Standalone)
            {
                if (auto* Controller = Cast<AWarlockStoryCampaignController>(World->GetFirstPlayerController()))
                {
                    return Controller;
                }
            }
        }
        Test.AddError(TEXT("Launch the Campaign Setup map in standalone."));
        return nullptr;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryCampaignCreate, "WarlockStory.Campaign.Create",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryCampaignCreate::RunTest(const FString& Parameters)
{
    FGuid RunId;
    auto* Controller = FindController(*this, RunId);
    if (!Controller)
    {
        return false;
    }
    auto* State = Controller->GetPlayerState<AWarlockStoryPlayerState>();
    const auto Entities = State->GetAvailableEntities();
    TestEqual(TEXT("The creator offers all three supported entities"), Entities.Num(), 3);
    TArray<UUserWidget*> Menus;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(Controller, Menus, UWarlockStoryCampaignMenu::StaticClass(), true);
    if (!TestEqual(TEXT("Campaign setup opens the native menu"), Menus.Num(), 1))
    {
        return false;
    }
    auto* Choice = Cast<UComboBoxString>(Menus[0]->GetWidgetFromName(TEXT("CampaignEntities")));
    auto* Name = Cast<UEditableTextBox>(Menus[0]->GetWidgetFromName(TEXT("CampaignName")));
    auto* Create = Cast<UButton>(Menus[0]->GetWidgetFromName(TEXT("CreateCampaignButton")));
    if (!TestTrue(TEXT("Creator has working name, entity and create controls"), Choice && Name && Create))
    {
        return false;
    }
    TestFalse(TEXT("The UI requires an explicit entity choice"), Create->GetIsEnabled());

    FText Message;
    TestFalse(TEXT("Blank names are rejected"), Controller->CreateCampaign(0, TEXT("  "), BoundEntity, Message));
    TestFalse(TEXT("Unknown bindings are rejected"), Controller->CreateCampaign(0, CampaignFixtureName, TEXT("Unknown"), Message));
    Name->SetText(FText::FromString(CampaignFixtureName));
    const FString EntityOption = State->FindEntity(BoundEntity)->DisplayName.ToString();
    Choice->SetSelectedOption(EntityOption);
    Choice->OnSelectionChanged.Broadcast(EntityOption, ESelectInfo::OnMouseClick);
    TestTrue(TEXT("Choosing an entity enables creation"), Create->GetIsEnabled());
    Create->OnClicked.Broadcast();
    if (!TestTrue(TEXT("The create button starts the campaign and saves it"), Controller->HasCampaign()))
    {
        return false;
    }
    TestTrue(TEXT("Creation uses the permanent binding"), State->GetAncientEntity() && State->GetAncientEntity()->EntityId == BoundEntity);
    TestFalse(TEXT("A second binding is rejected"), State->BindAncientEntity(TEXT("UnboundVoid")));
    TestFalse(TEXT("An active campaign cannot load another slot"), Controller->LoadCampaign(1, Message));
    State->SetStoryGate(TestGate, true);
    Controller->CorruptionPractice(TEXT("Expose"));
    TestEqual(TEXT("Staging exposure applies the configured corruption"), State->GetCorruption(), 20);
    TestTrue(TEXT("Story progress saves to the active slot"), Controller->SaveCampaign());
    TestTrue(TEXT("A second write creates a backup with the same story progress"), Controller->SaveCampaign());

    UWarlockStoryCampaignSave* Record = nullptr;
    TestTrue(TEXT("The versioned slot can be read"), WarlockStoryCampaignStore::Read(0, Record) == EWarlockStoryCampaignSlot::Ready);
    if (TestNotNull(TEXT("Stored record"), Record))
    {
        TestEqual(TEXT("Schema version"), Record->Version, UWarlockStoryCampaignSave::CurrentVersion);
        Record->EntityId = TEXT("UnboundVoid");
        TestFalse(TEXT("Saving cannot replace an existing entity"), WarlockStoryCampaignStore::Write(0, *Record, false));
        TestFalse(TEXT("Create cannot overwrite an occupied slot"), WarlockStoryCampaignStore::Write(0, *Record, true));
    }
    Controller->EnterStaging();
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(Controller, Menus, UWarlockStoryCampaignMenu::StaticClass(), true);
    TestEqual(TEXT("Entering staging dismisses the setup menu"), Menus.Num(), 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryCampaignLoad, "WarlockStory.Campaign.Load",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryCampaignLoad::RunTest(const FString& Parameters)
{
    FGuid RunId;
    auto* Controller = FindController(*this, RunId);
    if (!Controller)
    {
        return false;
    }
    auto* State = Controller->GetPlayerState<AWarlockStoryPlayerState>();
    TestNull(TEXT("A fresh game process has no binding before load"), State->GetAncientEntity());
    FText Message;
    TestFalse(TEXT("An empty slot cannot be loaded"), Controller->LoadCampaign(1, Message));
    if (!TestTrue(TEXT("The saved campaign loads after restarting Unreal"), Controller->LoadCampaign(0, Message)))
    {
        AddError(Message.ToString());
        return false;
    }
    TestEqual(TEXT("Load restores the character name"), State->GetPlayerName(), CampaignFixtureName);
    TestTrue(TEXT("Load restores the permanent entity"), State->GetAncientEntity() && State->GetAncientEntity()->EntityId == BoundEntity);
    TestTrue(TEXT("Load restores story gate state"), State->HasStoryGate(TestGate));
    TestEqual(TEXT("Load restores campaign corruption"), State->GetCorruption(), 20);
    TestFalse(TEXT("The loaded entity stays permanent"), State->BindAncientEntity(TEXT("CrimsonSovereign")));
    Controller->EnterStaging();
    const auto* StagingPawn = Cast<AWarlockStoryCharacter>(Controller->GetPawn());
    const auto* StartingSpell = StagingPawn ? StagingPawn->GetSpellcasting()->GetPrimarySpell() : nullptr;
    TestTrue(TEXT("Entering staging after a restart grants the saved entity's starting attack"),
        StartingSpell && StartingSpell->CatalogueId == TEXT("ShadowLash"));

    const FString Folder = FPaths::ProjectSavedDir() / TEXT("Automation/CampaignProfiles") / RunId.ToString();
    const FString Primary = Folder / TEXT("Campaign1.sav");
    TestTrue(TEXT("Damage only the isolated test snapshot"), FFileHelper::SaveStringToFile(TEXT("Damaged test record"), *Primary));
    UWarlockStoryCampaignSave* Recovered = nullptr;
    TestTrue(TEXT("The backup recovers an unreadable primary"), WarlockStoryCampaignStore::Read(0, Recovered)
        == EWarlockStoryCampaignSlot::Ready && Recovered && Recovered->StoryGates.Contains(TestGate)
        && Recovered->Corruption == 20);
    TestTrue(TEXT("Saving restores a healthy primary from a recovered campaign"), Controller->SaveCampaign());

    const FString FuturePath = Folder / TEXT("Campaign2.sav");
    const FString Future = FString::Printf(TEXT("{\"version\":%d}"), UWarlockStoryCampaignSave::CurrentVersion + 1);
    TestTrue(TEXT("Write a future-version fixture in the isolated test directory"),
        FFileHelper::SaveStringToFile(Future, *FuturePath));
    UWarlockStoryCampaignSave* FutureRecord = nullptr;
    TestTrue(TEXT("A future save is recognized and left in place"), WarlockStoryCampaignStore::Read(1, FutureRecord)
        == EWarlockStoryCampaignSlot::Unsupported && !FutureRecord);
    TestTrue(TEXT("Creation does not replace a future save"), Recovered && !WarlockStoryCampaignStore::Write(1, *Recovered, true));

    const FString LegacyPath = Folder / TEXT("Campaign3.sav");
    const FString Legacy = FString::Printf(TEXT("{\"version\":1,\"campaignId\":\"%s\",\"characterName\":\"Legacy Witch\","
        "\"entityId\":\"UnboundVoid\",\"storyGates\":[\"Legacy.Step\"]}"), *FGuid::NewGuid().ToString());
    TestTrue(TEXT("Write an isolated version-1 fixture"), FFileHelper::SaveStringToFile(Legacy, *LegacyPath));
    UWarlockStoryCampaignSave* Migrated = nullptr;
    if (TestTrue(TEXT("Version-1 saves remain readable"), WarlockStoryCampaignStore::Read(2, Migrated)
        == EWarlockStoryCampaignSlot::Ready && Migrated))
    {
        TestEqual(TEXT("Version-1 corruption defaults to zero"), Migrated->Corruption, 0);
        TestTrue(TEXT("Older identity and story gates are preserved"),
            Migrated->EntityId == TEXT("UnboundVoid") && Migrated->StoryGates.Contains(TEXT("Legacy.Step")));
        Migrated->Corruption = 40;
        TestTrue(TEXT("The legacy slot upgrades on save"), WarlockStoryCampaignStore::Write(2, *Migrated, false));
        UWarlockStoryCampaignSave* Upgraded = nullptr;
        TestTrue(TEXT("The upgraded file persists its corruption"), WarlockStoryCampaignStore::Read(2, Upgraded)
            == EWarlockStoryCampaignSlot::Ready && Upgraded && Upgraded->Corruption == 40);
    }
    return true;
}

#endif
