#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "NiagaraFixtureChecks.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryTargetDummy.h"

namespace
{
    constexpr EWarlockStorySpellSlot BurstAbilitySlot = EWarlockStorySpellSlot::AbilityOne;
    const FName BurstName(TEXT("DA_FixtureBurst"));

    struct FTargets
    {
        TWeakObjectPtr<AWarlockStoryTargetDummy> Left;
        TWeakObjectPtr<AWarlockStoryTargetDummy> Right;
        TWeakObjectPtr<AWarlockStoryTargetDummy> Covered;
        TWeakObjectPtr<AWarlockStoryTargetDummy> Far;

        explicit FTargets(UWorld* World)
        {
            for (TActorIterator<AWarlockStoryTargetDummy> It(World); It; ++It)
            {
                if (It->ActorHasTag(TEXT("BurstNearLeft"))) { Left = *It; }
                if (It->ActorHasTag(TEXT("BurstNearRight"))) { Right = *It; }
                if (It->ActorHasTag(TEXT("BurstBehindCover"))) { Covered = *It; }
                if (It->ActorHasTag(TEXT("BurstOutsideRadius"))) { Far = *It; }
            }
        }

        bool IsValid() const { return Left.IsValid() && Right.IsValid() && Covered.IsValid() && Far.IsValid(); }
        bool BothDamaged() const
        {
            return Left->GetHealth() < Left->GetMaxHealth() && Right->GetHealth() < Right->GetMaxHealth();
        }

        void Check(FAutomationTestBase& Test, float Damage) const
        {
            Test.TestEqual(TEXT("Left target takes one application of damage"), Left->GetHealth(), Left->GetMaxHealth() - Damage);
            Test.TestEqual(TEXT("Right target takes one application of damage"), Right->GetHealth(), Right->GetMaxHealth() - Damage);
            Test.TestEqual(TEXT("Cover protects the target inside the radius"), Covered->GetHealth(), Covered->GetMaxHealth());
            Test.TestEqual(TEXT("The target outside the radius is untouched"), Far->GetHealth(), Far->GetMaxHealth());
        }
    };

    class FBurstSequence final : public IAutomationLatentCommand
    {
    public:
        FBurstSequence(FAutomationTestBase& InTest, AWarlockStoryCharacter& InPawn, FTargets InTargets)
            : Test(InTest), Pawn(&InPawn), Targets(InTargets),
              Deadline(FPlatformTime::Seconds() + (InPawn.GetNetMode() == NM_ListenServer ? 100.0 : 18.0))
        {
        }

        bool Update() override
        {
            if (!Pawn.IsValid() || !Targets.IsValid() || FPlatformTime::Seconds() > Deadline)
            {
                if (Targets.IsValid())
                {
                    Targets.Check(Test, 24.0f);
                }
                Test.AddError(FString::Printf(TEXT("Burst did not complete step %d."), Step));
                return true;
            }

            NiagaraFixtureChecks::ActiveSystems(Pawn->GetWorld(), ObservedFx);
            if (Pawn->GetNetMode() == NM_ListenServer)
            {
                for (TActorIterator<AWarlockStoryCharacter> It(Pawn->GetWorld()); It; ++It)
                {
                    const auto* Spell = It->GetSpellcasting()->GetSlotSpell(BurstAbilitySlot);
                    if (*It != Pawn.Get() && Spell && Spell->GetFName() == BurstName
                        && It->GetResources()->GetMana() == 50.0f)
                    {
                        Targets.Check(Test, Spell->Damage);
                        Test.TestEqual(TEXT("The host's mana is unaffected"), Pawn->GetResources()->GetMana(), 100.0f);
                        return true;
                    }
                }
                return false;
            }

            auto* Spells = Pawn->GetSpellcasting();
            const auto* Equipped = Spells->GetSlotSpell(BurstAbilitySlot);
            auto* Controller = Cast<APlayerController>(Pawn->GetController());
            if (!Equipped || !Controller)
            {
                return false;
            }

            switch (Step)
            {
            case 0:
            {
                const auto& Available = Spells->GetAvailableSpells();
                const int32 Index = Available.IndexOfByPredicate([](const auto& Spell) { return Spell && Spell->GetFName() == BurstName; });
                if (!Test.TestTrue(TEXT("Burst is available through the loadout"), Index != INDEX_NONE))
                {
                    return true;
                }
                Test.TestEqual(TEXT("The starting ability remains Spark"), Equipped->GetFName(), FName(TEXT("DA_FixtureSpark")));
                Test.TestTrue(TEXT("The asset specifies impact area targeting and a positive radius"),
                    Available[Index]->Targeting == EWarlockStorySpellTargeting::ImpactArea && Available[Index]->AreaRadius > 0.0f);
                Spells->RequestEquipSpell(BurstAbilitySlot, Index);
                ++Step;
                break;
            }
            case 1:
                if (Equipped->GetFName() == BurstName)
                {
                    const FVector Start = Pawn->GetFirstPersonCamera()->GetComponentLocation();
                    Controller->SetControlRotation((FVector(0.0, 950.0, 0.0) - Start).Rotation());
                    Spells->CastSlot(BurstAbilitySlot);
                    ++Step;
                }
                break;
            case 2:
                if (Targets.BothDamaged() && Pawn->GetResources()->GetMana() == 75.0f
                    && Spells->GetSlotCooldownRemaining(BurstAbilitySlot) > 0.0f)
                {
                    Targets.Check(Test, Equipped->Damage);
                    Spells->CastSlot(BurstAbilitySlot);
                    ++Step;
                }
                break;
            case 3:
                if (Spells->GetSlotCooldownRemaining(BurstAbilitySlot) <= 0.0f)
                {
                    Targets.Check(Test, Equipped->Damage);
                    Test.TestEqual(TEXT("The cooldown rejection spends no extra mana"), Pawn->GetResources()->GetMana(), 75.0f);
                    Controller->SetControlRotation(FRotator(80.0, 90.0, 0.0));
                    Spells->CastSlot(BurstAbilitySlot);
                    ++Step;
                }
                break;
            case 4:
                if (Pawn->GetResources()->GetMana() == 50.0f && Spells->GetSlotCooldownRemaining(BurstAbilitySlot) > 0.0f)
                {
                    if (NiagaraFixtureChecks::ExpectsRendering())
                    {
                        Test.TestTrue(TEXT("The area cast ran Blood tendrils"), ObservedFx.Contains(TEXT("NS_BloodTendrils")));
                    }
                    Targets.Check(Test, Equipped->Damage);
                    Test.TestEqual(TEXT("Caster health stays full"), Pawn->GetResources()->GetHealth(), 100.0f);
                    return true;
                }
                break;
            }
            return false;
        }

    private:
        FAutomationTestBase& Test;
        TWeakObjectPtr<AWarlockStoryCharacter> Pawn;
        FTargets Targets;
        double Deadline;
        int32 Step = 0;
        TSet<FName> ObservedFx;
    };

    bool QueueBurst(FAutomationTestBase& Test, ENetMode Mode)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (!World || World->WorldType != EWorldType::Game || World->GetNetMode() != Mode
                || World->GetMapName() != TEXT("L_MovementGym"))
            {
                continue;
            }
            const APlayerController* Player = World->GetFirstPlayerController();
            auto* Pawn = Player ? Cast<AWarlockStoryCharacter>(Player->GetPawn()) : nullptr;
            FTargets Targets(World);
            if (Pawn && Targets.IsValid())
            {
                ADD_LATENT_AUTOMATION_COMMAND(FBurstSequence(Test, *Pawn, Targets));
                return true;
            }
        }
        Test.AddError(TEXT("Load L_MovementGym with the four Burst fixture targets and an active player."));
        return false;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryStandaloneBurst, "WarlockStory.BurstFixture.Standalone",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryStandaloneBurst::RunTest(const FString& Parameters) { return QueueBurst(*this, NM_Standalone); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryClientBurst, "WarlockStory.BurstFixture.Client",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryClientBurst::RunTest(const FString& Parameters) { return QueueBurst(*this, NM_Client); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryHostBurst, "WarlockStory.BurstFixture.Host",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryHostBurst::RunTest(const FString& Parameters) { return QueueBurst(*this, NM_ListenServer); }

#endif
