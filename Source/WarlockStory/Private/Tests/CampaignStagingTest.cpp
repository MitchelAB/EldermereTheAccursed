#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WarlockStoryArcanePhysicsProp.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryCorruptionTrial.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryTargetDummy.h"
#include "WarlockStoryUndeadMinion.h"

namespace
{
    constexpr auto StarterAttack = EWarlockStorySpellSlot::LeftHand;
    constexpr auto StarterUtility = EWarlockStorySpellSlot::AbilityTwo;
    constexpr auto StarterNecromancyDrain = EWarlockStorySpellSlot::RightHand;

    template <typename T>
    T* FindStagingActor(UWorld& World)
    {
        TActorIterator<T> It(&World);
        return It ? *It : nullptr;
    }

    bool VerifyStarterKit(FAutomationTestBase& Test, FName EntityId, FName Attack, FName Utility)
    {
        FString Run;
        FGuid RunId;
        if (!FParse::Value(FCommandLine::Get(), TEXT("WarlockCampaignTestRun="), Run) || !FGuid::Parse(Run, RunId))
        {
            Test.AddError(TEXT("Use a fresh isolated campaign test GUID."));
            return false;
        }

        UWorld* World = nullptr;
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            if (Context.WorldType == EWorldType::Game && AWarlockStoryCampaignGameMode::IsCampaignStaging(Context.World()))
            {
                World = Context.World();
                break;
            }
        }
        auto* Controller = World ? Cast<AWarlockStoryCampaignController>(World->GetFirstPlayerController()) : nullptr;
        auto* Player = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
        if (!Test.TestNotNull(TEXT("Campaign staging player"), Player))
        {
            return false;
        }
        auto* Spells = Player->GetSpellcasting();
        auto* Resources = Player->GetResources();
        Test.TestTrue(TEXT("Unbound staging does not offer generic arena fixtures"), Spells->GetAvailableSpells().IsEmpty());
        FText Message;
        if (!Test.TestTrue(TEXT("Create the isolated campaign"), Controller->CreateCampaign(0, TEXT("Starter Practice"), EntityId, Message)))
        {
            Test.AddError(Message.ToString());
            return false;
        }
        Controller->EnterStaging();
        const auto* Left = Spells->GetSlotSpell(StarterAttack);
        const auto* Ability = Spells->GetSlotSpell(StarterUtility);
        if (!Test.TestTrue(TEXT("The bound starter attack is equipped"), Left && Left->GetFName() == Attack)
            || !Test.TestTrue(TEXT("The bound starter utility is equipped"), Ability && Ability->GetFName() == Utility))
        {
            return false;
        }

        const int32 ExpectedCount = EntityId == TEXT("WitheredKing") ? 3 : 2;
        Test.TestEqual(TEXT("The loadout offers exactly this entity's starter spells"), Spells->GetAvailableSpells().Num(), ExpectedCount);
        const auto* Generic = LoadObject<UWarlockStorySpellDefinition>(nullptr, TEXT("/Game/WarlockStory/Dev/DA_FixtureLance.DA_FixtureLance"));
        const auto* Ultimate = LoadObject<UWarlockStorySpellDefinition>(nullptr, TEXT("/Game/WarlockStory/Dev/Spellbook/DA_EventHorizon.DA_EventHorizon"));
        const auto* ForeignStarter = LoadObject<UWarlockStorySpellDefinition>(nullptr, EntityId == TEXT("CrimsonSovereign")
            ? TEXT("/Game/WarlockStory/Dev/Spellbook/DA_VoidProjectile.DA_VoidProjectile")
            : TEXT("/Game/WarlockStory/Dev/Spellbook/DA_BloodProjectile.DA_BloodProjectile"));
        if (Test.TestTrue(TEXT("Non-starter assets load for negative checks"), Generic && Ultimate && ForeignStarter))
        {
            Test.TestFalse(TEXT("Fixture Lance stays locked"), Spells->CanUseSpell(Generic));
            Test.TestFalse(TEXT("The starter kit cannot unlock an ultimate"), Spells->CanUseSpell(Ultimate));
            Test.TestFalse(TEXT("Another entity's starter stays locked"), Spells->CanUseSpell(ForeignStarter));
        }

        const int32 StarterIndex = Spells->GetAvailableSpells().IndexOfByKey(Left);
        Spells->RequestEquipSpell(EWarlockStorySpellSlot::AbilityOne, StarterIndex);
        Test.TestTrue(TEXT("A granted spell equips through the loadout action"),
            Spells->GetSlotSpell(EWarlockStorySpellSlot::AbilityOne) == Left);
        Spells->RequestEquipSpell(StarterAttack, StarterIndex);

        auto* Target = FindStagingActor<AWarlockStoryTargetDummy>(*World);
        if (!Test.TestNotNull(TEXT("The staging target is present"), Target))
        {
            return false;
        }
        const auto AimAt = [&](const FVector& Point)
        {
            Controller->SetControlRotation((Point - Player->GetFirstPersonCamera()->GetComponentLocation()).Rotation());
        };
        AimAt(Target->GetActorLocation());
        const float BeforeAttack = Target->GetHealth();
        auto* State = Player->GetPlayerState<AWarlockStoryPlayerState>();
        Test.TestEqual(TEXT("A new staging character starts without corruption"), State->GetCorruption(), 0);
        for (TActorIterator<AWarlockStoryCorruptionTrial> It(World); It; ++It)
        {
            if (It->GetActorLocation().X > -250.0)
            {
                IWarlockStoryInteractable::Execute_Interact(*It, Player);
            }
        }
        Test.TestEqual(TEXT("The staging reliquary applies its exposure event"), State->GetCorruption(), 20);
        Spells->CastSlot(StarterAttack);
        Test.TestTrue(TEXT("The starter attack damages the staging target"), Target->GetHealth() < BeforeAttack);
        Test.TestTrue(TEXT("Corruption increases eligible spell damage"),
            FMath::IsNearlyEqual(BeforeAttack - Target->GetHealth(), Left->Damage * 1.05f, 0.05f));
        Test.TestTrue(TEXT("The cast applies its own cooldown"), Spells->GetSlotCooldownRemaining(StarterAttack) > 0.0f);

        if (EntityId == TEXT("UnboundVoid"))
        {
            auto* Stone = FindStagingActor<AWarlockStoryArcanePhysicsProp>(*World);
            if (Test.TestNotNull(TEXT("Staging has a Gravity stone"), Stone))
            {
                AimAt(Stone->GetActorLocation());
                Spells->CastSlot(StarterUtility);
                Test.TestTrue(TEXT("The starter spell grabs the stone"), Stone->IsHeldBy(*Player));
                Spells->CastSlot(StarterUtility);
                Test.TestFalse(TEXT("The second cast releases the stone"), Stone->IsHeldBy(*Player));
            }
        }
        else
        {
            if (EntityId == TEXT("WitheredKing"))
            {
                AimAt(Target->GetActorLocation());
                Spells->CastSlot(StarterUtility);
                const auto* Minion = FindStagingActor<AWarlockStoryUndeadMinion>(*World);
                Test.TestTrue(TEXT("The starter summon belongs to its caster"), Minion && Minion->GetSummoner() == Player);
            }
            Resources->RemoveHealth(40.0f);
            const float BeforeHeal = Resources->GetHealth();
            AimAt(Target->GetActorLocation());
            Spells->CastSlot(EntityId == TEXT("WitheredKing") ? StarterNecromancyDrain : StarterUtility);
            Test.TestTrue(TEXT("The vitality spell heals from actual damage"), Resources->GetHealth() > BeforeHeal);
        }

        Controller->CampaignMenu();
        Controller->EnterStaging();
        Test.TestTrue(TEXT("Reopening setup does not reset spell cooldowns"), Spells->GetSlotCooldownRemaining(StarterAttack) > 0.0f);
        Test.TestFalse(TEXT("Unknown corruption events have no effect"), State->ApplyCorruptionEvent(TEXT("UnknownCorruptionEvent")));
        for (int32 Repeat = 0; Repeat < 6; ++Repeat)
        {
            Controller->CorruptionPractice(TEXT("Expose"));
        }
        Test.TestEqual(TEXT("Corruption cannot exceed its bound"), State->GetCorruption(), AWarlockStoryPlayerState::MaxCorruption);
        for (int32 Repeat = 0; Repeat < 6; ++Repeat)
        {
            Controller->CorruptionPractice(TEXT("Resist"));
        }
        Test.TestEqual(TEXT("Resistance cannot reduce corruption below zero"), State->GetCorruption(), 0);
        return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryVoidStarterKit, "WarlockStory.Staging.Void",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryVoidStarterKit::RunTest(const FString& Parameters)
{
    return VerifyStarterKit(*this, TEXT("UnboundVoid"), TEXT("DA_VoidProjectile"), TEXT("DA_FixtureGravity"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryWitheredStarterKit, "WarlockStory.Staging.Withered",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryWitheredStarterKit::RunTest(const FString& Parameters)
{
    return VerifyStarterKit(*this, TEXT("WitheredKing"), TEXT("DA_SoulRend"), TEXT("DA_FixtureNecromancySummon"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryCrimsonStarterKit, "WarlockStory.Staging.Crimson",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryCrimsonStarterKit::RunTest(const FString& Parameters)
{
    return VerifyStarterKit(*this, TEXT("CrimsonSovereign"), TEXT("DA_BloodProjectile"), TEXT("DA_BloodSiphon"));
}

#endif
