#include "WarlockStoryCharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "NiagaraFixtureChecks.h"
#include "WarlockStoryInputBindings.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryTargetDummy.h"

namespace
{
    constexpr EWarlockStorySpellHand SpellTestLeftHand = EWarlockStorySpellHand::Left;
    constexpr EWarlockStorySpellHand SpellTestRightHand = EWarlockStorySpellHand::Right;
    constexpr EWarlockStorySpellSlot SpellTestAbilityOne = EWarlockStorySpellSlot::AbilityOne;
    constexpr EWarlockStorySpellSlot SpellTestAbilityTwo = EWarlockStorySpellSlot::AbilityTwo;

    class FLocalSpellSequence final : public IAutomationLatentCommand
    {
    public:
        FLocalSpellSequence(FAutomationTestBase& InTest, APlayerController& InPlayer,
            AWarlockStoryCharacter& InPawn, AWarlockStoryTargetDummy& InDummy,
            const UWarlockStorySpellDefinition& LeftSpell, const UWarlockStorySpellDefinition& RightSpell,
            const UWarlockStorySpellDefinition& OneSpell, const UWarlockStorySpellDefinition& TwoSpell)
            : Test(InTest), Player(&InPlayer), Pawn(&InPawn), Dummy(&InDummy),
              LeftCost(LeftSpell.ManaCost), RightCost(RightSpell.ManaCost),
              LeftDamage(LeftSpell.Damage), RightDamage(RightSpell.Damage),
              OneCost(OneSpell.ManaCost), TwoCost(TwoSpell.ManaCost),
              OneDamage(OneSpell.Damage), TwoDamage(TwoSpell.Damage)
        {
            const double WaitForCooldown = FMath::Max(
                FMath::Max(LeftSpell.CooldownSeconds, RightSpell.CooldownSeconds),
                FMath::Max(OneSpell.CooldownSeconds, TwoSpell.CooldownSeconds)) + 0.25;
            Steps = {
                {0.35, &FLocalSpellSequence::AimAtDummy},
                {0.35, &FLocalSpellSequence::PressLeft},
                {0.26, &FLocalSpellSequence::CheckLeftHit},
                {0.08, &FLocalSpellSequence::PressRight},
                {0.26, &FLocalSpellSequence::CheckRightHit},
                {0.08, &FLocalSpellSequence::PressBoth},
                {0.22, &FLocalSpellSequence::CheckHandRejectionAndPressOne},
                {0.21, &FLocalSpellSequence::CheckAbilityOne},
                {0.08, &FLocalSpellSequence::PressTwo},
                {0.21, &FLocalSpellSequence::CheckAbilityTwo},
                {0.07, &FLocalSpellSequence::PressAbilities},
                {0.23, &FLocalSpellSequence::CheckAbilityRejection},
                {0.12, &FLocalSpellSequence::PressRight},
                {0.23, &FLocalSpellSequence::CheckRightRecastAndAimAway},
                {0.10, &FLocalSpellSequence::PressAbilityMiss},
                {0.26, &FLocalSpellSequence::CheckMissAndAimBack},
                {WaitForCooldown, &FLocalSpellSequence::PressAll},
                {0.30, &FLocalSpellSequence::CheckLowManaRejection},
            };
            NextTime = InPawn.GetWorld()->GetTimeSeconds() + Steps[0].Delay;
        }

        virtual bool Update() override
        {
            if (!Player.IsValid() || !Pawn.IsValid() || !Dummy.IsValid())
            {
                Test.AddError(TEXT("The player or target dummy was lost during the spell test."));
                return true;
            }

            const double Now = Pawn->GetWorld()->GetTimeSeconds();
            NiagaraFixtureChecks::ActiveSystems(Pawn->GetWorld(), ObservedFx);
            if (Now < NextTime)
            {
                return false;
            }

            (this->*Steps[Index].Run)();
            ++Index;
            if (Index == Steps.Num())
            {
                if (NiagaraFixtureChecks::ExpectsRendering())
                {
                    for (const TCHAR* Name : { TEXT("NS_VoidRift"), TEXT("NS_ShadowSmoke"), TEXT("NS_SoulWisps"), TEXT("NS_NecromancyMist") })
                    {
                        Test.TestTrue(FString::Printf(TEXT("The cast ran %s"), Name), ObservedFx.Contains(Name));
                    }
                }
                return true;
            }
            NextTime = Now + Steps[Index].Delay;
            return false;
        }

    private:
        void SendKey(const FKey& Key, EInputEvent Event) const
        {
            const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
            const float Amount = Event == IE_Pressed ? 1.0f : 0.0f;
            Player->InputKey(FInputKeyEventArgs(nullptr, Device, Key, Event, Amount, false,
                FPlatformTime::Cycles64()));
        }

        void SendCast(EWarlockStorySpellHand Hand, EInputEvent Event) const
        {
            SendKey(Hand == SpellTestLeftHand ? EKeys::LeftMouseButton : EKeys::RightMouseButton, Event);
        }

        void FaceDummy() const
        {
            const FVector Origin = Pawn->GetFirstPersonCamera()->GetComponentLocation();
            // The resource stations can occlude the lower target from the movement lane.
            const FVector UpperBody = Dummy->GetActorLocation() + FVector(0.0, 0.0, 60.0);
            Player->SetControlRotation((UpperBody - Origin).Rotation());
        }

        void CheckState(const TCHAR* Stage, float ManaSpent, float DamageTaken)
        {
            Test.TestEqual(FString::Printf(TEXT("%s: mana"), Stage), Pawn->GetResources()->GetMana(),
                StartingMana - ManaSpent);
            Test.TestEqual(FString::Printf(TEXT("%s: target health"), Stage), Dummy->GetHealth(),
                StartingHealth - DamageTaken);
        }

        float Cooldown(EWarlockStorySpellHand Hand) const
        {
            return Pawn->GetSpellcasting()->GetHandCooldownRemaining(Hand);
        }

        float AbilityCooldown(EWarlockStorySpellSlot Slot) const
        {
            return Pawn->GetSpellcasting()->GetSlotCooldownRemaining(Slot);
        }

        float AllSlotsCost() const { return LeftCost + RightCost + OneCost + TwoCost; }
        float AllSlotsDamage() const { return LeftDamage + RightDamage + OneDamage + TwoDamage; }

        void AimAtDummy()
        {
            StartingMana = Pawn->GetResources()->GetMana();
            StartingHealth = Dummy->GetHealth();
            OriginalView = Player->GetControlRotation();
            Test.TestEqual(TEXT("The caster starts with a full mana pool"), StartingMana, Pawn->GetResources()->GetMaxMana());
            Test.TestEqual(TEXT("The dummy starts at full health"), StartingHealth, Dummy->GetMaxHealth());
            const float Remaining = StartingMana - (AllSlotsCost() + RightCost + OneCost);
            Test.TestTrue(TEXT("The planned casts leave too little mana for any slot"),
                Remaining >= 0.0f && Remaining < FMath::Min(FMath::Min(LeftCost, RightCost), FMath::Min(OneCost, TwoCost)));
            Test.TestTrue(TEXT("The left-hand spell keeps the existing left-mouse binding"),
                UWarlockStoryInputBindings::GetBoundKey(Player.Get(), UWarlockStoryInputBindings::CastPrimaryMapping)
                == EKeys::LeftMouseButton);
            Test.TestTrue(TEXT("The right-hand spell is bound to right mouse"),
                UWarlockStoryInputBindings::GetBoundKey(Player.Get(), UWarlockStoryInputBindings::CastRightHandMapping)
                == EKeys::RightMouseButton);
            Test.TestTrue(TEXT("The keybound abilities are independently mapped to 1 and 2"),
                UWarlockStoryInputBindings::GetBoundKey(Player.Get(), UWarlockStoryInputBindings::CastAbilityOneMapping) == EKeys::One
                && UWarlockStoryInputBindings::GetBoundKey(Player.Get(), UWarlockStoryInputBindings::CastAbilityTwoMapping) == EKeys::Two);
            FaceDummy();
        }

        void PressLeft()
        {
            SendCast(SpellTestLeftHand, IE_Pressed);
        }

        void PressRight()
        {
            SendCast(SpellTestRightHand, IE_Pressed);
        }

        void PressBoth()
        {
            PressLeft();
            PressRight();
        }

        void CheckLeftHit()
        {
            CheckState(TEXT("SpellTestLeftHand-hand hit"), LeftCost, LeftDamage);
            Test.TestTrue(TEXT("Casting left starts only the left cooldown"), Cooldown(SpellTestLeftHand) > 0.0f && Cooldown(SpellTestRightHand) == 0.0f);
            SendCast(SpellTestLeftHand, IE_Released);
        }

        void CheckRightHit()
        {
            CheckState(TEXT("SpellTestRightHand-hand hit during the left cooldown"), LeftCost + RightCost, LeftDamage + RightDamage);
            Test.TestTrue(TEXT("Both cooldowns are independently active"), Cooldown(SpellTestLeftHand) > 0.0f && Cooldown(SpellTestRightHand) > 0.0f);
            SendCast(SpellTestRightHand, IE_Released);
        }

        void CheckHandRejectionAndPressOne()
        {
            CheckState(TEXT("Both recasts during cooldown were rejected"), LeftCost + RightCost, LeftDamage + RightDamage);
            SendCast(SpellTestLeftHand, IE_Released);
            SendCast(SpellTestRightHand, IE_Released);
            Test.TestTrue(TEXT("Ability 1 can start while the left hand is cooling"),
                Cooldown(SpellTestLeftHand) > 0.0f && AbilityCooldown(SpellTestAbilityOne) == 0.0f);
            SendKey(EKeys::One, IE_Pressed);
        }

        void CheckAbilityOne()
        {
            CheckState(TEXT("Ability 1 hit"), LeftCost + RightCost + OneCost, LeftDamage + RightDamage + OneDamage);
            Test.TestTrue(TEXT("Ability 1 starts its own cooldown"), AbilityCooldown(SpellTestAbilityOne) > 0.0f && AbilityCooldown(SpellTestAbilityTwo) == 0.0f);
            SendKey(EKeys::One, IE_Released);
        }

        void PressTwo()
        {
            Test.TestTrue(TEXT("Ability 2 is ready while ability 1 is cooling"), AbilityCooldown(SpellTestAbilityOne) > 0.0f
                && AbilityCooldown(SpellTestAbilityTwo) == 0.0f);
            SendKey(EKeys::Two, IE_Pressed);
        }

        void CheckAbilityTwo()
        {
            CheckState(TEXT("Ability 2 hit while ability 1 cools"), AllSlotsCost(), AllSlotsDamage());
            Test.TestTrue(TEXT("Both keybound cooldowns are active"), AbilityCooldown(SpellTestAbilityOne) > 0.0f && AbilityCooldown(SpellTestAbilityTwo) > 0.0f);
            SendKey(EKeys::Two, IE_Released);
        }

        void PressAbilities()
        {
            SendKey(EKeys::One, IE_Pressed);
            SendKey(EKeys::Two, IE_Pressed);
        }

        void CheckAbilityRejection()
        {
            CheckState(TEXT("Both keybound recasts on cooldown were rejected"), AllSlotsCost(), AllSlotsDamage());
            SendKey(EKeys::One, IE_Released);
            SendKey(EKeys::Two, IE_Released);
        }

        void CheckRightRecastAndAimAway()
        {
            CheckState(TEXT("SpellTestRightHand-hand hit during the ability 2 cooldown"), AllSlotsCost() + RightCost, AllSlotsDamage() + RightDamage);
            Test.TestTrue(TEXT("Ability 2 stays on cooldown without blocking the hand"), AbilityCooldown(SpellTestAbilityTwo) > 0.0f);
            SendCast(SpellTestRightHand, IE_Released);
            Player->SetControlRotation(FRotator(70.0, Player->GetControlRotation().Yaw, 0.0));
        }

        void PressAbilityMiss()
        {
            Test.TestTrue(TEXT("Ability 1 recovers before ability 2"), AbilityCooldown(SpellTestAbilityOne) == 0.0f
                && AbilityCooldown(SpellTestAbilityTwo) > 0.0f);
            SendKey(EKeys::One, IE_Pressed);
        }

        void CheckMissAndAimBack()
        {
            CheckState(TEXT("Ability 1 miss consumes mana without damage"),
                AllSlotsCost() + RightCost + OneCost, AllSlotsDamage() + RightDamage);
            SendKey(EKeys::One, IE_Released);
            FaceDummy();
        }

        void PressAll()
        {
            PressBoth();
            PressAbilities();
        }

        void CheckLowManaRejection()
        {
            CheckState(TEXT("Low-mana attempts on all slots were rejected"),
                AllSlotsCost() + RightCost + OneCost, AllSlotsDamage() + RightDamage);
            Test.TestTrue(TEXT("Low-mana rejections do not restart cooldowns"), Cooldown(SpellTestLeftHand) == 0.0f
                && Cooldown(SpellTestRightHand) == 0.0f && AbilityCooldown(SpellTestAbilityOne) == 0.0f && AbilityCooldown(SpellTestAbilityTwo) == 0.0f);
            SendCast(SpellTestLeftHand, IE_Released);
            SendCast(SpellTestRightHand, IE_Released);
            SendKey(EKeys::One, IE_Released);
            SendKey(EKeys::Two, IE_Released);
            Player->SetControlRotation(OriginalView);
        }

        struct FStep
        {
            double Delay;
            void (FLocalSpellSequence::*Run)();
        };

        FAutomationTestBase& Test;
        TWeakObjectPtr<APlayerController> Player;
        TWeakObjectPtr<AWarlockStoryCharacter> Pawn;
        TWeakObjectPtr<AWarlockStoryTargetDummy> Dummy;
        const float LeftCost;
        const float RightCost;
        const float LeftDamage;
        const float RightDamage;
        const float OneCost;
        const float TwoCost;
        const float OneDamage;
        const float TwoDamage;
        TArray<FStep> Steps;
        TSet<FName> ObservedFx;
        int32 Index = 0;
        double NextTime = 0.0;
        float StartingMana = 0.0f;
        float StartingHealth = 0.0f;
        FRotator OriginalView = FRotator::ZeroRotator;
    };

    class FHostSpellSequence final : public IAutomationLatentCommand
    {
    public:
        FHostSpellSequence(FAutomationTestBase& InTest, AWarlockStoryCharacter& InHost, AWarlockStoryTargetDummy& InDummy)
            : Test(InTest), Host(&InHost), Dummy(&InDummy), Deadline(FPlatformTime::Seconds() + 75.0)
        {
        }

        virtual bool Update() override
        {
            if (!Host.IsValid() || !Dummy.IsValid() || FPlatformTime::Seconds() > Deadline)
            {
                Test.AddError(TEXT("Host did not observe the remote spell sequence on the target dummy."));
                return true;
            }

            for (TActorIterator<AWarlockStoryCharacter> It(Host->GetWorld()); It; ++It)
            {
                AWarlockStoryCharacter* Caster = *It;
                const auto* Spells = Caster->GetSpellcasting();
                const auto* LeftSpell = Spells->GetHandSpell(SpellTestLeftHand);
                const auto* RightSpell = Spells->GetHandSpell(SpellTestRightHand);
                const auto* OneSpell = Spells->GetSlotSpell(SpellTestAbilityOne);
                const auto* TwoSpell = Spells->GetSlotSpell(SpellTestAbilityTwo);
                if (Caster == Host.Get() || !LeftSpell || !RightSpell || !OneSpell || !TwoSpell)
                {
                    continue;
                }

                const auto* Resources = Caster->GetResources();
                const float ManaSpent = Resources->GetMaxMana() - Resources->GetMana();
                const float DamageTaken = Dummy->GetMaxHealth() - Dummy->GetHealth();
                if (!bObservedBoth && ManaSpent == LeftSpell->ManaCost + RightSpell->ManaCost
                    && DamageTaken == LeftSpell->Damage + RightSpell->Damage)
                {
                    Test.TestTrue(TEXT("The host accepted both remote casts with separate active cooldowns"),
                        Caster->HasAuthority() && Spells->GetHandCooldownRemaining(SpellTestLeftHand) > 0.0f
                        && Spells->GetHandCooldownRemaining(SpellTestRightHand) > 0.0f);
                    bObservedBoth = true;
                }
                const float AllSlotsCost = LeftSpell->ManaCost + RightSpell->ManaCost + OneSpell->ManaCost + TwoSpell->ManaCost;
                const float AllSlotsDamage = LeftSpell->Damage + RightSpell->Damage + OneSpell->Damage + TwoSpell->Damage;
                if (!bObservedAbilities && ManaSpent == AllSlotsCost && DamageTaken == AllSlotsDamage)
                {
                    Test.TestTrue(TEXT("The host accepted both numbered abilities with separate active cooldowns"),
                        Spells->GetSlotCooldownRemaining(SpellTestAbilityOne) > 0.0f && Spells->GetSlotCooldownRemaining(SpellTestAbilityTwo) > 0.0f);
                    bObservedAbilities = true;
                }
                if (bObservedBoth && bObservedAbilities && ManaSpent == AllSlotsCost + RightSpell->ManaCost + OneSpell->ManaCost
                    && DamageTaken == AllSlotsDamage + RightSpell->Damage)
                {
                    Test.TestEqual(TEXT("The host did not spend its own mana on the client's cast"),
                        Host->GetResources()->GetMana(), Host->GetResources()->GetMaxMana());
                    Test.AddInfo(TEXT("The host confirmed hits from all four slots, a right-hand recast, and a paid ability 1 miss."));
                    return true;
                }
            }
            return false;
        }

    private:
        FAutomationTestBase& Test;
        TWeakObjectPtr<AWarlockStoryCharacter> Host;
        TWeakObjectPtr<AWarlockStoryTargetDummy> Dummy;
        double Deadline;
        bool bObservedBoth = false;
        bool bObservedAbilities = false;
    };

    bool QueueSpellTest(FAutomationTestBase& Test, ENetMode Mode)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (!World || World->WorldType != EWorldType::Game || World->GetNetMode() != Mode
                || World->GetMapName() != TEXT("L_MovementGym"))
            {
                continue;
            }

            APlayerController* Player = World->GetFirstPlayerController();
            auto* Pawn = Player ? Cast<AWarlockStoryCharacter>(Player->GetPawn()) : nullptr;
            TActorIterator<AWarlockStoryTargetDummy> Dummy(World);
            while (Dummy && !Dummy->ActorHasTag(TEXT("SpellTargetFixture")))
            {
                ++Dummy;
            }
            const auto* Spells = Pawn ? Pawn->GetSpellcasting() : nullptr;
            const auto* LeftSpell = Spells ? Spells->GetHandSpell(SpellTestLeftHand) : nullptr;
            const auto* RightSpell = Spells ? Spells->GetHandSpell(SpellTestRightHand) : nullptr;
            const auto* OneSpell = Spells ? Spells->GetSlotSpell(SpellTestAbilityOne) : nullptr;
            const auto* TwoSpell = Spells ? Spells->GetSlotSpell(SpellTestAbilityTwo) : nullptr;
            if (LeftSpell && RightSpell && OneSpell && TwoSpell && Dummy)
            {
                if (Mode == NM_ListenServer)
                {
                    ADD_LATENT_AUTOMATION_COMMAND(FHostSpellSequence(Test, *Pawn, **Dummy));
                }
                else
                {
                    ADD_LATENT_AUTOMATION_COMMAND(FLocalSpellSequence(Test, *Player, *Pawn, **Dummy,
                        *LeftSpell, *RightSpell, *OneSpell, *TwoSpell));
                }
                return true;
            }
        }

        Test.AddError(TEXT("Load L_MovementGym with all four spell data assets and the target fixture."));
        return false;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryStandaloneSpellTest, "WarlockStory.Standalone.Spellcasting",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryStandaloneSpellTest::RunTest(const FString& Parameters)
{
    return QueueSpellTest(*this, NM_Standalone);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryListenClientSpellTest, "WarlockStory.ListenServer.Spellcasting",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryListenClientSpellTest::RunTest(const FString& Parameters)
{
    return QueueSpellTest(*this, NM_Client);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryListenHostSpellTest, "WarlockStory.ListenHost.Spellcasting",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryListenHostSpellTest::RunTest(const FString& Parameters)
{
    return QueueSpellTest(*this, NM_ListenServer);
}

#endif
