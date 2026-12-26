#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryTestEnemy.h"
#include "WarlockStoryUndeadMinion.h"

namespace
{
    constexpr EWarlockStorySpellSlot SummonSlot = EWarlockStorySpellSlot::AbilityTwo;
    const FName SummonFixtureName(TEXT("DA_FixtureNecromancySummon"));
    const FVector SummonCasterStart(0.0, -380.0, 96.0);
    const FVector SummonFollowGoal(450.0, -380.0, 96.0);
    const FVector SummonEnemyStart(450.0, 70.0, 96.0);

    class FSummonFixtureSequence final : public IAutomationLatentCommand
    {
    public:
        FSummonFixtureSequence(FAutomationTestBase& InTest, AWarlockStoryCharacter& InPawn)
            : Test(InTest), Pawn(&InPawn), Deadline(FPlatformTime::Seconds()
                + (InPawn.GetNetMode() == NM_ListenServer ? 85.0 : 28.0))
        {
        }

        bool Update() override
        {
            if (!Pawn.IsValid() || FPlatformTime::Seconds() > Deadline)
            {
                Test.AddError(FString::Printf(TEXT("Summon fixture timed out at step %d."), Step));
                return true;
            }
            if (Pawn->GetNetMode() == NM_ListenServer)
            {
                return ObserveHost();
            }
            return PlayLocal();
        }

    private:
        static AWarlockStoryUndeadMinion* FindMinion(AWarlockStoryCharacter& Caster)
        {
            for (TActorIterator<AWarlockStoryUndeadMinion> It(Caster.GetWorld()); It; ++It)
            {
                if (It->GetSummoner() == &Caster)
                {
                    return *It;
                }
            }
            return nullptr;
        }

        static void PlaceCaster(AWarlockStoryCharacter& Caster, const FVector& Location)
        {
            Caster.SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
            if (auto* Controller = Cast<APlayerController>(Caster.GetController()))
            {
                Controller->SetControlRotation(FRotator(0, 90, 0));
                if (!Caster.IsLocallyControlled())
                {
                    Controller->ClientSetLocation(Location, FRotator(0, 90, 0));
                }
            }
        }

        bool PlayLocal()
        {
            auto* Controller = Cast<AWarlockStoryPlayerController>(Pawn->GetController());
            auto* Spells = Pawn->GetSpellcasting();
            const auto& Available = Spells->GetAvailableSpells();
            const int32 FixtureIndex = Available.IndexOfByPredicate([](const auto& Definition)
            {
                return Definition && Definition->GetFName() == SummonFixtureName;
            });
            if (!Controller || !Available.IsValidIndex(FixtureIndex))
            {
                return false;
            }
            const auto* Fixture = Available[FixtureIndex].Get();
            if (Step == 0)
            {
                Test.TestFalse(TEXT("Unbound Void cannot cast the Necromancy fixture"), Spells->CanUseSpell(Fixture));
                if (Pawn->HasAuthority())
                {
                    PlaceCaster(*Pawn.Get(), SummonCasterStart);
                }
                Controller->Arcane(TEXT("entity"), TEXT("WitheredKing"));
                ++Step;
            }
            if (Step == 1 && Spells->CanUseSpell(Fixture))
            {
                Spells->RequestEquipSpell(SummonSlot, FixtureIndex);
                ++Step;
            }
            if (Step == 2 && Spells->GetSlotSpell(SummonSlot) == Fixture
                && FVector::DistSquared2D(Pawn->GetActorLocation(), SummonCasterStart) < FMath::Square(30.0))
            {
                Spells->CastSlot(SummonSlot);
                ++Step;
            }
            auto* Minion = FindMinion(*Pawn.Get());
            if (Step == 3 && Minion && Pawn->GetResources()->GetMana() == 75.0f)
            {
                Test.TestTrue(TEXT("The summoned actor belongs to the caster"), Minion->GetSummoner() == Pawn.Get());
                Test.TestEqual(TEXT("Death's Servant raises undead maximum health"), Minion->GetMaxHealth(), 90.0f);
                if (Pawn->HasAuthority())
                {
                    PlaceCaster(*Pawn.Get(), SummonFollowGoal);
                }
                ++Step;
            }
            if (Step == 4 && Minion && Minion->GetActorLocation().X > 240.0
                && FVector::DistSquared2D(Minion->GetActorLocation(), SummonFollowGoal) < FMath::Square(285.0))
            {
                Test.AddInfo(TEXT("The summon followed the caster across the courtyard."));
                if (Pawn->HasAuthority())
                {
                    Pawn->GetWorld()->SpawnActor<AWarlockStoryTestEnemy>(SummonEnemyStart, FRotator::ZeroRotator);
                }
                ++Step;
            }
            if (Step == 5 && Minion)
            {
                for (TActorIterator<AWarlockStoryTestEnemy> It(Pawn->GetWorld()); It; ++It)
                {
                    if (!bCheckedFirstHit && It->GetHealth() > 0.0f && It->GetHealth() < 120.0f)
                    {
                        Test.TestEqual(TEXT("Death's Servant boosts the minion's first strike"), It->GetHealth(), 102.5f);
                        bCheckedFirstHit = true;
                    }
                    if (It->GetHealth() > 0.0f && It->GetHealth() <= 102.5f
                        && Minion->GetHealth() > 0.0f && Minion->GetHealth() < Minion->GetMaxHealth())
                    {
                        Test.AddInfo(TEXT("The minion dealt buffed damage and the enemy retaliated."));
                        if (Pawn->HasAuthority())
                        {
                            const float HealthBeforeFriendlyHit = Minion->GetHealth();
                            UGameplayStatics::ApplyDamage(Minion, 5.0f, Controller, Pawn.Get(), nullptr);
                            Test.TestEqual(TEXT("Friendly damage leaves the undead unharmed"), Minion->GetHealth(), HealthBeforeFriendlyHit);
                            const float ManaBeforeRecast = Pawn->GetResources()->GetMana();
                            Spells->ResetPracticeCooldowns();
                            Spells->CastSlot(SummonSlot);
                            Test.TestEqual(TEXT("A living summon prevents another summon and cost"),
                                Pawn->GetResources()->GetMana(), ManaBeforeRecast);
                            UGameplayStatics::ApplyDamage(Minion, 1000.0f, It->GetController(), *It, nullptr);
                            Test.TestNull(TEXT("Lethal enemy damage removes the summon"), FindMinion(*Pawn.Get()));
                            Controller->Arcane(TEXT("reset"), FString());
                        }
                        return true;
                    }
                }
            }
            return false;
        }

        bool ObserveHost()
        {
            for (TActorIterator<AWarlockStoryCharacter> It(Pawn->GetWorld()); It; ++It)
            {
                auto* Remote = *It;
                if (Remote == Pawn.Get() || !Remote->IsPlayerControlled())
                {
                    continue;
                }
                if (Step == 0)
                {
                    PlaceCaster(*Remote, SummonCasterStart);
                    ++Step;
                }
                auto* Minion = FindMinion(*Remote);
                if (Step == 1 && Minion)
                {
                    Test.TestTrue(TEXT("The server spawned the client-owned summon"), Minion->HasAuthority());
                    Test.TestEqual(TEXT("The client paid the summon cost on the server"), Remote->GetResources()->GetMana(), 75.0f);
                    PlaceCaster(*Remote, SummonFollowGoal);
                    ++Step;
                }
                if (Step == 2 && Minion && Minion->GetActorLocation().X > 240.0
                    && FVector::DistSquared2D(Minion->GetActorLocation(), SummonFollowGoal) < FMath::Square(285.0))
                {
                    Enemy = Pawn->GetWorld()->SpawnActor<AWarlockStoryTestEnemy>(SummonEnemyStart, FRotator::ZeroRotator);
                    ++Step;
                }
                if (Step == 3 && Enemy.IsValid() && Enemy->GetHealth() <= 102.5f
                    && Minion && Minion->GetHealth() < Minion->GetMaxHealth())
                {
                    Test.TestEqual(TEXT("The host paid no mana for the client's summon"), Pawn->GetResources()->GetMana(), 100.0f);
                    Test.TestNull(TEXT("The host does not own the client's summon"), FindMinion(*Pawn.Get()));
                    return true;
                }
            }
            return false;
        }

        FAutomationTestBase& Test;
        TWeakObjectPtr<AWarlockStoryCharacter> Pawn;
        TWeakObjectPtr<AWarlockStoryTestEnemy> Enemy;
        double Deadline;
        int32 Step = 0;
        bool bCheckedFirstHit = false;
    };

    bool QueueSummon(FAutomationTestBase& Test, ENetMode Mode)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (!World || World->WorldType != EWorldType::Game || World->GetNetMode() != Mode
                || World->GetMapName() != TEXT("L_ArcaneTestingGrounds"))
            {
                continue;
            }
            const auto* Controller = World->GetFirstPlayerController();
            auto* Pawn = Controller ? Cast<AWarlockStoryCharacter>(Controller->GetPawn()) : nullptr;
            if (Pawn)
            {
                ADD_LATENT_AUTOMATION_COMMAND(FSummonFixtureSequence(Test, *Pawn));
                return true;
            }
        }
        Test.AddError(TEXT("Launch the Arcane Testing Grounds with a possessed pawn."));
        return false;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStorySummonStandalone, "WarlockStory.SummonFixture.Standalone",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStorySummonStandalone::RunTest(const FString& Parameters) { return QueueSummon(*this, NM_Standalone); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStorySummonHost, "WarlockStory.SummonFixture.Host",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStorySummonHost::RunTest(const FString& Parameters) { return QueueSummon(*this, NM_ListenServer); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStorySummonClient, "WarlockStory.SummonFixture.Client",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStorySummonClient::RunTest(const FString& Parameters) { return QueueSummon(*this, NM_Client); }

#endif
