#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "WarlockStoryCampaignSave.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCampaignStore.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryConduitPickup.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryTargetDummy.h"

namespace
{
    const FName VoidConduitFixtureId(TEXT("PracticeVoidConduit"));
    const FName BloodConduitFixtureId(TEXT("PracticeBloodConduit"));
    constexpr auto ConduitFixtureSlot = EWarlockStorySpellSlot::AbilityOne;

    AWarlockStoryCampaignController* FindConduitFixtureController(FAutomationTestBase& Test, FGuid& TestRun)
    {
        FString Run;
        if (!FParse::Value(FCommandLine::Get(), TEXT("WarlockCampaignTestRun="), Run) || !FGuid::Parse(Run, TestRun))
        {
            Test.AddError(TEXT("Use a fresh isolated campaign test GUID."));
            return nullptr;
        }
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            if (Context.WorldType == EWorldType::Game && AWarlockStoryCampaignGameMode::IsCampaignStaging(Context.World()))
            {
                return Cast<AWarlockStoryCampaignController>(Context.World()->GetFirstPlayerController());
            }
        }
        Test.AddError(TEXT("Open Campaign Setup in standalone."));
        return nullptr;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryConduitCreate, "WarlockStory.Conduit.Create",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryConduitCreate::RunTest(const FString& Parameters)
{
    FGuid TestRun;
    auto* Controller = FindConduitFixtureController(*this, TestRun);
    auto* Pawn = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
    auto* State = Controller ? Controller->GetPlayerState<AWarlockStoryPlayerState>() : nullptr;
    if (!TestTrue(TEXT("Campaign player is available"), Pawn && State))
    {
        return false;
    }

    FText Failure;
    if (!TestTrue(TEXT("Create a campaign for conduit practice"), Controller->CreateCampaign(0, TEXT("Conduit Test"), TEXT("UnboundVoid"), Failure)))
    {
        AddError(Failure.ToString());
        return false;
    }
    Controller->EnterStaging();

    auto* Spells = Pawn->GetSpellcasting();
    const auto* Definition = State->FindConduitDefinition(VoidConduitFixtureId);
    auto* Rune = Definition ? Definition->GrantedSpell.LoadSynchronous() : nullptr;
    if (!TestNotNull(TEXT("The Void conduit has an authored rune spell"), Rune))
    {
        return false;
    }
    TestFalse(TEXT("A rune is locked before equipping its conduit"), Spells->CanUseSpell(Rune));

    int32 Displays = 0;
    for (TActorIterator<AWarlockStoryConduitPickup> It(Pawn->GetWorld()); It; ++It)
    {
        IWarlockStoryInteractable::Execute_Interact(*It, Pawn);
        IWarlockStoryInteractable::Execute_Interact(*It, Pawn);
        ++Displays;
    }
    TestEqual(TEXT("Both conduit pickups are authored on the staging map"), Displays, 2);
    TestEqual(TEXT("Repeated interaction grants one item per display"), State->GetConduits().Num(), 2);
    const auto* Void = State->GetConduits().FindByPredicate([](const auto& Item) { return Item.DefinitionId == VoidConduitFixtureId; });
    const auto* Blood = State->GetConduits().FindByPredicate([](const auto& Item) { return Item.DefinitionId == BloodConduitFixtureId; });
    if (!TestTrue(TEXT("The inventory holds both definitions"), Void && Blood))
    {
        return false;
    }
    TestFalse(TEXT("A different affinity cannot equip its conduit"), State->EquipConduit(Blood->InstanceId));
    TestFalse(TEXT("An unowned GUID cannot be equipped"), State->EquipConduit(FGuid::NewGuid()));
    TestTrue(TEXT("The owned and compatible conduit can be equipped"), State->EquipConduit(Void->InstanceId));
    TestTrue(TEXT("The equipped rune enters the spell loadout"), Spells->CanUseSpell(Rune));
    TestTrue(TEXT("Unequipping removes the grant"), State->EquipConduit(FGuid()));
    TestFalse(TEXT("The unequipped rune is unavailable"), Spells->CanUseSpell(Rune));
    TestTrue(TEXT("The same owned conduit can be re-equipped"), State->EquipConduit(Void->InstanceId));

    const int32 Index = Spells->GetAvailableSpells().IndexOfByKey(Rune);
    Spells->RequestEquipSpell(ConduitFixtureSlot, Index);
    TestTrue(TEXT("The real loadout accepts the rune"), Spells->GetSlotSpell(ConduitFixtureSlot) == Rune);
    TActorIterator<AWarlockStoryTargetDummy> Targets(Pawn->GetWorld());
    if (Targets)
    {
        auto* Target = *Targets;
        const FVector Aim = Target->GetActorLocation() - Pawn->GetFirstPersonCamera()->GetComponentLocation();
        Controller->SetControlRotation(Aim.Rotation());
        const float Before = Target->GetHealth();
        Spells->CastSlot(ConduitFixtureSlot);
        TestEqual(TEXT("The equipped rune damages a target"), Before - Target->GetHealth(), Rune->Damage);
        TestFalse(TEXT("Swapping the conduit cannot bypass the rune cooldown"), State->EquipConduit(FGuid()));
    }
    else
    {
        AddError(TEXT("The staging target is missing."));
    }
    TestTrue(TEXT("Save the owned and equipped conduit IDs"), Controller->SaveCampaign());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryConduitLoad, "WarlockStory.Conduit.Load",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryConduitLoad::RunTest(const FString& Parameters)
{
    FGuid TestRun;
    auto* Controller = FindConduitFixtureController(*this, TestRun);
    if (!TestNotNull(TEXT("Campaign controller"), Controller))
    {
        return false;
    }
    UWarlockStoryCampaignSave* Record = nullptr;
    if (!TestTrue(TEXT("Equipment was saved by the first process"),
        WarlockStoryCampaignStore::Read(0, Record) == EWarlockStoryCampaignSlot::Ready
        && Record && Record->EquippedConduitId.IsValid()))
    {
        return false;
    }
    FText Failure;
    if (!TestTrue(TEXT("Load the version-3 campaign"), Controller->LoadCampaign(0, Failure)))
    {
        AddError(Failure.ToString());
        return false;
    }
    Controller->EnterStaging();
    auto* Pawn = Cast<AWarlockStoryCharacter>(Controller->GetPawn());
    auto* State = Controller->GetPlayerState<AWarlockStoryPlayerState>();
    TestEqual(TEXT("Both owned instances survive restart"), State->GetConduits().Num(), 2);
    TestTrue(TEXT("The exact equipped instance survives restart"), State->GetEquippedConduitId() == Record->EquippedConduitId);
    const auto* Rune = State->GetEquippedConduitSpell();
    TestTrue(TEXT("The loaded conduit restores the rune to the available list"),
        Pawn && Rune && Pawn->GetSpellcasting()->GetAvailableSpells().Contains(Rune));
    const FString Directory = FPaths::ProjectSavedDir() / TEXT("Automation/CampaignProfiles") / TestRun.ToString();
    const FString Legacy = FString::Printf(TEXT("{\"version\":2,\"campaignId\":\"%s\","
        "\"characterName\":\"Legacy\",\"entityId\":\"UnboundVoid\",\"storyGates\":[],\"corruption\":35}"),
        *FGuid::NewGuid().ToString());
    TestTrue(TEXT("Write a version-2 fixture"), FFileHelper::SaveStringToFile(Legacy, *(Directory / TEXT("Campaign2.sav"))));
    UWarlockStoryCampaignSave* Migrated = nullptr;
    TestTrue(TEXT("Version-2 records retain corruption and start with empty equipment"),
        WarlockStoryCampaignStore::Read(1, Migrated) == EWarlockStoryCampaignSlot::Ready && Migrated
        && Migrated->Corruption == 35 && Migrated->Conduits.IsEmpty() && !Migrated->EquippedConduitId.IsValid());
    const FWarlockStoryOwnedConduit Duplicate = Record->Conduits[0];
    Record->Conduits.Add(Duplicate);
    TestFalse(TEXT("Duplicate owned instance IDs cannot be saved"), WarlockStoryCampaignStore::Write(0, *Record, false));
    return true;
}

#endif
