#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"
#include "WarlockStoryArcanePhysicsProp.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryTargetDummy.h"
#include "WarlockStoryTestEnemy.h"

namespace
{
    UWorld* ArcaneTestWorld(const TCHAR* Map, ENetMode Mode)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (World && World->WorldType == EWorldType::Game && World->GetNetMode() == Mode && World->GetMapName() == Map)
            {
                return World;
            }
        }
        return nullptr;
    }

    class FArcaneMapCheck final : public IAutomationLatentCommand
    {
    public:
        FArcaneMapCheck(FAutomationTestBase& InTest, AWarlockStoryPlayerController& InPlayer)
            : Test(InTest), Player(&InPlayer), WarmupEnds(FPlatformTime::Seconds() + 1.0)
        {
            for (TActorIterator<AWarlockStoryTargetDummy> It(InPlayer.GetWorld()); It; ++It)
            {
                Positions.Add(*It, It->GetActorLocation());
            }
            Test.TestEqual(TEXT("Four combat targets"), Positions.Num(), 4);
        }

        bool Update() override
        {
            if (!Player.IsValid() || !Player->GetPawn())
            {
                Test.AddError(TEXT("The Arcane map lost its player."));
                return true;
            }
            const double Now = FPlatformTime::Seconds();
            if (Now < WarmupEnds)
            {
                return false;
            }
            for (const auto& Pair : Positions)
            {
                bMoved |= Pair.Key.IsValid() && FVector::DistSquared(Pair.Key->GetActorLocation(), Pair.Value) > FMath::Square(20.0);
            }
            if (PreviousFrame > 0.0)
            {
                FrameTimes.Add((Now - PreviousFrame) * 1000.0);
            }
            PreviousFrame = Now;
            if (Now < WarmupEnds + 3.0)
            {
                return false;
            }
            Test.TestTrue(TEXT("The moving target changes position"), bMoved);
            Test.TestTrue(TEXT("The player stands above the courtyard floor"), Player->GetPawn()->GetActorLocation().Z > 50.0);
            if (FrameTimes.IsEmpty())
            {
                Test.AddError(TEXT("No frames were available for the Arcane sample."));
                return true;
            }
            FrameTimes.Sort();
            double Total = 0.0;
            for (double FrameMs : FrameTimes)
            {
                Total += FrameMs;
            }
            Test.AddInfo(FString::Printf(TEXT("Arcane frame sample: %d frames, mean %.2f ms (%.1f FPS), p95 %.2f ms."),
                FrameTimes.Num(), Total / FrameTimes.Num(), 1000.0 * FrameTimes.Num() / Total,
                FrameTimes[FMath::FloorToInt((FrameTimes.Num() - 1) * 0.95)]));

            if (Player->HasAuthority())
            {
                auto* Character = CastChecked<AWarlockStoryCharacter>(Player->GetPawn());
                auto* State = Player->GetPlayerState<AWarlockStoryPlayerState>();
                TActorIterator<AWarlockStoryArcanePhysicsProp> Prop(Player->GetWorld());
                Test.TestTrue(TEXT("Physics props replicate"), Prop && Prop->GetIsReplicated());
                Test.TestTrue(TEXT("Practice entity can be changed twice"),
                    State && State->SetPracticeEntity(TEXT("UnboundVoid")) && State->SetPracticeEntity(TEXT("CrimsonSovereign")));
                Test.TestTrue(TEXT("Practice changes leave the campaign binding empty"), State && !State->GetAncientEntity());
                Character->GetResources()->TrySpendMana(25.0f);
                Player->Arcane(TEXT("restore"), FString());
                Test.TestEqual(TEXT("Restore replenishes mana"), Character->GetResources()->GetMana(), 100.0f);
                Player->Arcane(TEXT("invulnerable"), FString());
                Test.TestFalse(TEXT("Practice invulnerability toggles damage off"), Character->CanBeDamaged());
                Player->Arcane(TEXT("spawn"), FString());
                Test.TestTrue(TEXT("A test enemy spawns at a marker"), !!TActorIterator<AWarlockStoryTestEnemy>(Player->GetWorld()));
                Player->Arcane(TEXT("reset"), FString());
                Test.TestTrue(TEXT("Reset clears the spawned enemy"), !TActorIterator<AWarlockStoryTestEnemy>(Player->GetWorld()));
            }
            return true;
        }

    private:
        FAutomationTestBase& Test;
        TWeakObjectPtr<AWarlockStoryPlayerController> Player;
        TMap<TWeakObjectPtr<AWarlockStoryTargetDummy>, FVector> Positions;
        TArray<double> FrameTimes;
        double WarmupEnds;
        double PreviousFrame = 0.0;
        bool bMoved = false;
    };

    bool QueueArcaneMap(FAutomationTestBase& Test, ENetMode Mode)
    {
        UWorld* World = ArcaneTestWorld(TEXT("L_ArcaneTestingGrounds"), Mode);
        auto* Controller = World ? Cast<AWarlockStoryPlayerController>(World->GetFirstPlayerController()) : nullptr;
        if (!Controller || !Controller->GetPawn())
        {
            Test.AddError(TEXT("Launch L_ArcaneTestingGrounds with a possessed player."));
            return false;
        }
        ADD_LATENT_AUTOMATION_COMMAND(FArcaneMapCheck(Test, *Controller));
        return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryEntityRules, "WarlockStory.EntityRules.Standalone",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryEntityRules::RunTest(const FString& Parameters)
{
    UWorld* World = ArcaneTestWorld(TEXT("L_MovementGym"), NM_Standalone);
    if (!TestNotNull(TEXT("Movement gym world"), World))
    {
        return false;
    }
    using School = EWarlockStoryMagicSchool;
    struct FEntityExpectation { const TCHAR* Id; School Primary; School Secondary; const TCHAR* Ultimate; };
    const FEntityExpectation Roster[] = {
        {TEXT("UnboundVoid"), School::Void, School::Gravity, TEXT("EventHorizon")},
        {TEXT("WitheredKing"), School::Necromancy, School::Shadow, TEXT("ArmyOfTheDamned")},
        {TEXT("CrimsonSovereign"), School::Blood, School::Gravity, TEXT("BloodDominion")},
    };
    auto* Spell = NewObject<UWarlockStorySpellDefinition>();
    for (const FEntityExpectation& Entry : Roster)
    {
        auto* State = World->SpawnActor<AWarlockStoryPlayerState>();
        Spell->School = School::Fixture;
        TestTrue(TEXT("Unbound gym players can use fixtures"), State->CanUseSpell(Spell));
        TestFalse(TEXT("An unknown entity is rejected"), State->BindAncientEntity(TEXT("Unknown")));
        TestFalse(TEXT("Practice switching is unavailable outside the arena"), State->SetPracticeEntity(Entry.Id));
        if (TestTrue(Entry.Id, State->BindAncientEntity(Entry.Id)))
        {
            TestEqual(TEXT("Three exclusive ultimate IDs"), State->GetAncientEntity()->UltimateIds.Num(), 3);
            TestFalse(TEXT("A second binding is rejected"), State->BindAncientEntity(TEXT("CrimsonSovereign")));
            TestEqual(TEXT("The permanent binding stays selected"), State->GetAncientEntity()->EntityId, FName(Entry.Id));
            for (int32 Index = static_cast<int32>(School::Fixture); Index <= static_cast<int32>(School::Nature); ++Index)
            {
                Spell->School = static_cast<School>(Index);
                TestEqual(FString::Printf(TEXT("%s access for school %d"), Entry.Id, Index), State->CanUseSpell(Spell),
                    Spell->School == Entry.Primary || Spell->School == Entry.Secondary || Spell->School == School::Soul);
            }
            Spell->School = School::Soul;
            Spell->bRequiresPrimaryAffinity = true;
            TestFalse(TEXT("A secondary school cannot use a primary-only spell"), State->CanUseSpell(Spell));
            Spell->bRequiresPrimaryAffinity = false;
            Spell->UltimateId = Entry.Ultimate;
            TestTrue(TEXT("Own ultimate can pass access validation"), State->CanUseSpell(Spell));
            Spell->UltimateId = TEXT("ForeignUltimate");
            TestFalse(TEXT("A foreign ultimate cannot use a shared school to pass validation"), State->CanUseSpell(Spell));
            Spell->UltimateId = NAME_None;
        }
        State->Destroy();
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryArcaneStandalone, "WarlockStory.ArcaneFixture.Standalone",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryArcaneStandalone::RunTest(const FString& Parameters) { return QueueArcaneMap(*this, NM_Standalone); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryArcaneHost, "WarlockStory.ArcaneFixture.Host",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryArcaneHost::RunTest(const FString& Parameters) { return QueueArcaneMap(*this, NM_ListenServer); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryArcaneClient, "WarlockStory.ArcaneFixture.Client",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryArcaneClient::RunTest(const FString& Parameters) { return QueueArcaneMap(*this, NM_Client); }

#endif
