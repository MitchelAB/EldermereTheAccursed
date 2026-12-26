#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryTestEnemy.h"
#include "WarlockStoryUndeadMinion.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryArenaSpellbook, "WarlockStory.ArenaSpellbook.Standalone",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryArenaSpellbook::RunTest(const FString& Parameters)
{
    UWorld* World = nullptr;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (UWorld* Candidate = Context.World(); Candidate && Candidate->WorldType == EWorldType::Game
            && Candidate->GetNetMode() == NM_Standalone && Candidate->GetMapName() == TEXT("L_ArcaneTestingGrounds"))
        {
            World = Candidate;
            break;
        }
    }
    auto* Controller = World ? Cast<AWarlockStoryPlayerController>(World->GetFirstPlayerController()) : nullptr;
    auto* Caster = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
    if (!TestNotNull(TEXT("Arena player"), Caster))
    {
        return false;
    }
    auto* Spells = Caster->GetSpellcasting();
    auto* Resources = Caster->GetResources();
    const auto& Catalogue = Spells->GetAvailableSpells();
    constexpr auto Slot = EWarlockStorySpellSlot::AbilityTwo;
    const FVector Start(0.0, -380.0, 96.0);

    struct FSpellCase
    {
        const TCHAR* Asset;
        const TCHAR* Entity;
    };
    const FSpellCase Cases[] = {
        { TEXT("EventHorizon"), TEXT("UnboundVoid") }, { TEXT("Nullification"), TEXT("UnboundVoid") },
        { TEXT("DevouringVoid"), TEXT("UnboundVoid") }, { TEXT("VoidProjectile"), TEXT("UnboundVoid") },
        { TEXT("ArmyOfTheDamned"), TEXT("WitheredKing") }, { TEXT("DeathsGrasp"), TEXT("WitheredKing") },
        { TEXT("WitheredIncarnation"), TEXT("WitheredKing") }, { TEXT("SoulRend"), TEXT("WitheredKing") },
        { TEXT("BloodDominion"), TEXT("CrimsonSovereign") }, { TEXT("CrimsonLegion"), TEXT("CrimsonSovereign") },
        { TEXT("SovereignAscension"), TEXT("CrimsonSovereign") }, { TEXT("BloodProjectile"), TEXT("CrimsonSovereign") },
        { TEXT("BloodSiphon"), TEXT("CrimsonSovereign") },
    };
    for (const FSpellCase& Entry : Cases)
    {
        Controller->Arcane(TEXT("reset"), FString());
        const FString Name = Entry.Asset;
        const FName AssetName(*(TEXT("DA_") + Name));
        const int32 Index = Catalogue.IndexOfByPredicate([AssetName](const auto& Asset)
        {
            return Asset && Asset->GetFName() == AssetName;
        });
        if (!TestTrue(Name + TEXT(" data is loaded"), Catalogue.IsValidIndex(Index)))
        {
            continue;
        }
        const auto* Spell = Catalogue[Index].Get();
        Controller->Arcane(TEXT("entity"), FCString::Strcmp(Entry.Entity, TEXT("UnboundVoid")) == 0
            ? TEXT("WitheredKing") : TEXT("UnboundVoid"));
        TestFalse(Name + TEXT(" is locked for a different entity"), Spells->CanUseSpell(Spell));
        Controller->Arcane(TEXT("entity"), Entry.Entity);
        TestTrue(Name + TEXT(" is available to its own entity"), Spells->CanUseSpell(Spell));
        Resources->RestoreMana(Resources->GetMaxMana());
        Resources->RestoreHealth(Resources->GetMaxHealth());
        Resources->RemoveHealth(40.0f);
        Spells->ResetPracticeCooldowns();
        Spells->RequestEquipSpell(Slot, Index);
        TestTrue(Name + TEXT(" equips"), Spells->GetSlotSpell(Slot) == Spell);

        Caster->SetActorLocation(Start, false, nullptr, ETeleportType::TeleportPhysics);
        const bool bSummon = Spell->Targeting == EWarlockStorySpellTargeting::Summon;
        auto* Enemy = bSummon ? nullptr : World->SpawnActor<AWarlockStoryTestEnemy>(Start + FVector(0, 260, 0), FRotator::ZeroRotator);
        if (!bSummon && !TestNotNull(TEXT("Practice enemy"), Enemy))
        {
            continue;
        }
        if (Enemy)
        {
            Enemy->BecomePracticeCaster();
        }
        const float EnemyHealth = Enemy ? Enemy->GetHealth() : 0.0f;
        const float Health = Resources->GetHealth();
        Controller->SetControlRotation(FRotator(Spell->Targeting == EWarlockStorySpellTargeting::Summon ? 0 : -8, 90, 0));
        Spells->CastSlot(Slot);
        TestTrue(Name + TEXT(" spends mana"), Resources->GetMana() < Resources->GetMaxMana());
        TestTrue(Name + TEXT(" starts cooldown"), Spells->GetSlotCooldownRemaining(Slot) > 0.0f);
        if (Enemy && Spell->Damage > 0.0f)
        {
            TestTrue(Name + TEXT(" damages the practice enemy"), Enemy->GetHealth() < EnemyHealth);
        }
        if (Name == TEXT("Nullification"))
        {
            TestTrue(TEXT("Nullification suppresses the practice caster"), Enemy->IsMagicSuppressed());
        }
        if (Name == TEXT("DeathsGrasp"))
        {
            TestTrue(TEXT("Death's Grasp roots the practice enemy"), Enemy->IsRooted());
        }
        if (Name == TEXT("DevouringVoid"))
        {
            TestTrue(TEXT("Devouring Void restores mana from damage"),
                Resources->GetMana() > Resources->GetMaxMana() - Spell->ManaCost);
        }
        if (Spell->HealthFromDamage > 0.0f)
        {
            TestTrue(Name + TEXT(" restores health from damage"), Resources->GetHealth() > Health);
        }
        if (Spell->Effect == EWarlockStorySpellEffect::Empower)
        {
            TestTrue(Name + TEXT(" sets a timed form"), Spells->GetEmpowerment() == Spell
                && Spells->GetEmpowermentRemaining() > 0.0f);
        }
        if (Spell->Targeting == EWarlockStorySpellTargeting::Summon)
        {
            int32 OwnedMinions = 0;
            for (TActorIterator<AWarlockStoryUndeadMinion> It(World); It; ++It)
            {
                OwnedMinions += It->GetSummoner() == Caster ? 1 : 0;
            }
            TestEqual(Name + TEXT(" creates three minions"), OwnedMinions, 3);
        }
        if (Enemy)
        {
            Enemy->Destroy();
        }
    }
    Controller->Arcane(TEXT("reset"), FString());
    return true;
}

namespace
{
    class FSpellbookNetworkCheck final : public IAutomationLatentCommand
    {
    public:
        FSpellbookNetworkCheck(FAutomationTestBase& InTest, UWorld& InWorld)
            : Test(InTest), World(&InWorld), Deadline(FPlatformTime::Seconds() + 65.0)
        {
        }

        bool Update() override
        {
            if (!World.IsValid() || FPlatformTime::Seconds() > Deadline)
            {
                Test.AddError(TEXT("Timed out waiting for the client's spellbook cast."));
                return true;
            }
            const auto* Controller = World->GetFirstPlayerController();
            auto* Local = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
            if (!Local)
            {
                return false;
            }
            constexpr auto Slot = EWarlockStorySpellSlot::AbilityTwo;
            const FName FormName(TEXT("DA_SovereignAscension"));
            if (World->GetNetMode() == NM_ListenServer)
            {
                for (TActorIterator<AWarlockStoryCharacter> It(World.Get()); It; ++It)
                {
                    if (*It != Local && It->IsPlayerControlled())
                    {
                        const auto* Form = It->GetSpellcasting()->GetEmpowerment();
                        if (Form && Form->GetFName() == FormName)
                        {
                            Test.TestEqual(TEXT("Remote caster paid mana on server"), It->GetResources()->GetMana(), 64.0f);
                            Test.TestNull(TEXT("Host did not receive the client's form"), Local->GetSpellcasting()->GetEmpowerment());
                            return true;
                        }
                    }
                }
                return false;
            }
            auto* Spells = Local->GetSpellcasting();
            const auto& Available = Spells->GetAvailableSpells();
            const int32 Index = Available.IndexOfByPredicate([FormName](const auto& Spell)
            {
                return Spell && Spell->GetFName() == FormName;
            });
            if (!Available.IsValidIndex(Index))
            {
                return false;
            }
            const auto* Form = Available[Index].Get();
            switch (Step)
            {
            case 0:
                Test.TestFalse(TEXT("A remote player begins with the other entity's form locked"), Spells->CanUseSpell(Form));
                CastChecked<AWarlockStoryPlayerController>(Local->GetController())->Arcane(TEXT("entity"), TEXT("CrimsonSovereign"));
                ++Step;
                break;
            case 1:
                if (Spells->CanUseSpell(Form))
                {
                    Spells->RequestEquipSpell(Slot, Index);
                    ++Step;
                }
                break;
            case 2:
                if (Spells->GetSlotSpell(Slot) == Form)
                {
                    Spells->CastSlot(Slot);
                    ++Step;
                }
                break;
            default:
                if (Spells->GetEmpowerment() == Form && Spells->GetEmpowermentRemaining() > 0.0f
                    && Local->GetResources()->GetMana() == 64.0f)
                {
                    Test.TestTrue(TEXT("Remote client sees the authoritative form and cooldown"),
                        Spells->GetSlotCooldownRemaining(Slot) > 0.0f);
                    return true;
                }
                break;
            }
            return false;
        }

    private:
        FAutomationTestBase& Test;
        TWeakObjectPtr<UWorld> World;
        double Deadline;
        int32 Step = 0;
    };

    bool QueueNetworkCheck(FAutomationTestBase& Test, ENetMode Mode)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (World && World->WorldType == EWorldType::Game && World->GetNetMode() == Mode
                && World->GetMapName() == TEXT("L_ArcaneTestingGrounds"))
            {
                ADD_LATENT_AUTOMATION_COMMAND(FSpellbookNetworkCheck(Test, *World));
                return true;
            }
        }
        Test.AddError(TEXT("Launch the Arcane Testing Grounds in the expected network mode."));
        return false;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryArenaSpellbookHost, "WarlockStory.ArenaSpellbook.Host",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryArenaSpellbookHost::RunTest(const FString& Parameters) { return QueueNetworkCheck(*this, NM_ListenServer); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryArenaSpellbookClient, "WarlockStory.ArenaSpellbook.Client",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryArenaSpellbookClient::RunTest(const FString& Parameters) { return QueueNetworkCheck(*this, NM_Client); }

#endif
