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
#include "Misc/App.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "WarlockStorySpellVisual.h"
#include "WarlockStoryHUD.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryTestEnemy.h"

namespace
{
    constexpr EWarlockStorySpellSlot CombatTestLeftSlot = EWarlockStorySpellSlot::LeftHand;
    constexpr EWarlockStorySpellSlot CombatTestAbilityTwo = EWarlockStorySpellSlot::AbilityTwo;

    void CheckCoverPath(FAutomationTestBase& Test, AWarlockStoryTestEnemy& Enemy)
    {
        UWorld* World = Enemy.GetWorld();
        const FVector Start = Enemy.GetActorLocation();
        const FVector Goal(-330.0, -850.0, Start.Z);
        FHitResult Hit;
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(EnemyFixtureCover), false, &Enemy);
        const bool bBlocked = World->LineTraceSingleByChannel(Hit, Start, Goal, ECC_Visibility, Query)
            && Hit.GetActor() && Hit.GetActor()->ActorHasTag(TEXT("TestEnemyNavigationCover"));
        Test.TestTrue(TEXT("Cover blocks the direct route"), bBlocked);

        const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
            World, Start, Goal, &Enemy);
        Test.TestTrue(TEXT("Recast finds a complete route around cover"),
            Path && Path->IsValid() && !Path->IsPartial() && Path->PathPoints.Num() > 2);
    }

    bool HasLocalCastEffect(UWorld* World)
    {
        for (TActorIterator<AWarlockStorySpellVisual> It(World); It; ++It)
        {
            if (!It->GetIsReplicated())
            {
                return true;
            }
        }
        return false;
    }

    bool IsPulseEquippedLeft(const AWarlockStoryCharacter& Character)
    {
        const auto* Spell = Character.GetSpellcasting()->GetSlotSpell(CombatTestLeftSlot);
        const auto* Other = Character.GetSpellcasting()->GetSlotSpell(CombatTestAbilityTwo);
        return Spell && Spell->GetFName() == TEXT("DA_FixturePulse")
            && Other && Other->GetFName() == TEXT("DA_FixtureBolt");
    }

    class FLocalCombatFixture final : public IAutomationLatentCommand
    {
    public:
        FLocalCombatFixture(FAutomationTestBase& InTest, APlayerController& InPlayer,
            AWarlockStoryCharacter& InPawn, AWarlockStoryTestEnemy& InEnemy)
            : Test(InTest), Player(&InPlayer), Pawn(&InPawn), Enemy(&InEnemy)
        {
            NextTime = InPawn.GetWorld()->GetTimeSeconds() + 0.4;
        }

        virtual bool Update() override
        {
            if (!Player.IsValid() || !Pawn.IsValid() || !Enemy.IsValid())
            {
                Test.AddError(TEXT("The combat fixture lost the player or enemy."));
                return true;
            }

            if (TapKey.IsValid())
            {
                SendKey(TapKey, IE_Released);
                TapKey = EKeys::Invalid;
            }

            const double Now = Pawn->GetWorld()->GetTimeSeconds();
            bObservedEffect |= HasLocalCastEffect(Pawn->GetWorld());
            if (Index == UE_ARRAY_COUNT(Steps))
            {
                return ObserveEnemy(Now);
            }
            if (Now >= NextTime)
            {
                (this->*Steps[Index].Run)();
                ++Index;
                if (Index < UE_ARRAY_COUNT(Steps))
                {
                    NextTime = Now + Steps[Index].Delay;
                }
            }
            return false;
        }

    private:
        void SendKey(const FKey& Key, EInputEvent Event) const
        {
            const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
            Player->InputKey(FInputKeyEventArgs(nullptr, Device, Key, Event, Event == IE_Pressed ? 1.0f : 0.0f,
                false, FPlatformTime::Cycles64()));
        }

        void Tap(const FKey& Key)
        {
            SendKey(Key, IE_Pressed);
            TapKey = Key;
        }

        AWarlockStoryHUD* GetHUD() const
        {
            return Cast<AWarlockStoryHUD>(Player->GetHUD());
        }

        void AimAtEnemy()
        {
            const FVector Camera = Pawn->GetFirstPersonCamera()->GetComponentLocation();
            const FVector Aim = Enemy->GetActorLocation() + FVector(0, 0, 25) - Camera;
            Player->SetControlRotation(Aim.Rotation());
        }

        void Prepare()
        {
            Home = Enemy->GetActorLocation();
            PlayerHealth = Pawn->GetResources()->GetHealth();
            Test.TestEqual(TEXT("Test enemy starts at full health"), Enemy->GetHealth(), 120.0f);
            Test.TestTrue(TEXT("The test enemy is idle outside its detection range"), Enemy->GetState() == EWarlockStoryTestEnemyState::Idle);
            if (Enemy->HasAuthority())
            {
                CheckCoverPath(Test, *Enemy);
            }
            AimAtEnemy();
        }

        void CastPulse() { Tap(EKeys::Two); }
        void CastSpark() { Tap(EKeys::One); }
        void OpenPanel() { Tap(EKeys::Tab); }
        void NextSpell() { Tap(EKeys::Right); }
        void Equip() { Tap(EKeys::Enter); }
        void ClosePanel() { Tap(EKeys::Escape); }

        void CheckResistance()
        {
            Test.TestEqual(TEXT("Fixture Pulse deals nine damage after resistance"), Enemy->GetHealth(), 111.0f);
            Test.TestEqual(TEXT("Fixture Pulse charges its normal mana cost"), Pawn->GetResources()->GetMana(), 90.0f);
            // Exercise the authority-side cooldown rule directly as well as the panel path.
            Pawn->GetSpellcasting()->RequestEquipSpell(CombatTestLeftSlot, 3);
        }

        void CheckNormalDamage()
        {
            Test.TestEqual(TEXT("Fixture Spark deals its full twelve damage"), Enemy->GetHealth(), 99.0f);
            Test.TestFalse(TEXT("Equipping a spell that is cooling down is rejected"), IsPulseEquippedLeft(*Pawn.Get()));
        }

        void CheckPanelAndTryCast()
        {
            const AWarlockStoryHUD* HUD = GetHUD();
            Test.TestTrue(TEXT("Tab opens the local spell loadout"), HUD && HUD->IsSpellLoadoutOpen());
            ManaBeforePanelInput = Pawn->GetResources()->GetMana();
            Tap(EKeys::LeftMouseButton);
        }

        void CheckPanelBlockedCastAndSelect()
        {
            Test.TestTrue(TEXT("The open loadout blocks spell input without stopping recovery"),
                Pawn->GetResources()->GetMana() >= ManaBeforePanelInput && Enemy->GetHealth() == 99.0f);
            NextSpell();
        }

        void CheckSwap()
        {
            Test.TestTrue(TEXT("Enter swaps Pulse to the left hand and Bolt to ability 2"), IsPulseEquippedLeft(*Pawn.Get()));
            Test.TestTrue(TEXT("Equipping does not spend mana"), Pawn->GetResources()->GetMana() >= ManaBeforePanelInput);
        }

        void CastReequipped()
        {
            const AWarlockStoryHUD* HUD = GetHUD();
            Test.TestTrue(TEXT("Escape closes the local spell loadout"), HUD && !HUD->IsSpellLoadoutOpen());
            AimAtEnemy();
            ManaBeforeEquippedCast = Pawn->GetResources()->GetMana();
            Tap(EKeys::LeftMouseButton);
        }

        void Approach()
        {
            if (FApp::CanEverRender())
            {
                Test.TestTrue(TEXT("Accepted spells spawn a local, nonreplicated effect"), bObservedEffect);
            }
            Test.TestEqual(TEXT("The equipped Pulse still deals resisted damage from the left hand"), Enemy->GetHealth(), 90.0f);
            const float ManaSpent = ManaBeforeEquippedCast - Pawn->GetResources()->GetMana();
            Test.TestTrue(TEXT("The equipped Pulse spends mana after recovery"),
                ManaSpent > 0.0f && ManaSpent <= 10.01f);
            AimAtEnemy();
            SendKey(EKeys::W, IE_Pressed);
            Deadline = Pawn->GetWorld()->GetTimeSeconds() + 16.0;
        }

        bool ObserveEnemy(double Now)
        {
            if (Now > Deadline)
            {
                Test.AddError(FString::Printf(TEXT("Timed out during enemy behavior step %d, state %d, player health %.1f, enemy displacement %.1f."),
                    CombatStep, static_cast<int32>(Enemy->GetState()), Pawn->GetResources()->GetHealth(),
                    FVector::Dist2D(Home, Enemy->GetActorLocation())));
                SendKey(EKeys::W, IE_Released);
                SendKey(EKeys::S, IE_Released);
                return true;
            }

            if (CombatStep == 0 && Enemy->GetState() == EWarlockStoryTestEnemyState::Pursuing)
            {
                SendKey(EKeys::W, IE_Released);
                CombatStep = 1;
            }
            if (CombatStep == 1)
            {
                // Enemy and player updates arrive on different actor channels in a listen game.
                bObservedAttack |= Enemy->GetState() == EWarlockStoryTestEnemyState::Attacking;
                bObservedEnemyMove |= FVector::Dist2D(Home, Enemy->GetActorLocation()) > 75.0;
                if (bObservedAttack && bObservedEnemyMove && Pawn->GetResources()->GetHealth() < PlayerHealth)
                {
                    SendKey(EKeys::S, IE_Pressed);
                    CombatStep = 2;
                }
            }
            if (CombatStep == 2 && Enemy->GetState() == EWarlockStoryTestEnemyState::Returning)
            {
                SendKey(EKeys::S, IE_Released);
                CombatStep = 3;
            }
            return CombatStep == 3 && Enemy->GetState() == EWarlockStoryTestEnemyState::Idle
                && FVector::Dist2D(Home, Enemy->GetActorLocation()) < 65.0;
        }

        struct FStep
        {
            double Delay;
            void (FLocalCombatFixture::*Run)();
        };

        static constexpr FStep Steps[] = {
            {0.0, &FLocalCombatFixture::Prepare},
            {0.35, &FLocalCombatFixture::CastPulse},
            {0.35, &FLocalCombatFixture::CheckResistance},
            {0.25, &FLocalCombatFixture::CastSpark},
            {0.33, &FLocalCombatFixture::CheckNormalDamage},
            {1.55, &FLocalCombatFixture::OpenPanel},
            {0.20, &FLocalCombatFixture::CheckPanelAndTryCast},
            {0.24, &FLocalCombatFixture::CheckPanelBlockedCastAndSelect},
            {0.14, &FLocalCombatFixture::NextSpell},
            {0.14, &FLocalCombatFixture::NextSpell},
            {0.14, &FLocalCombatFixture::Equip},
            {0.40, &FLocalCombatFixture::CheckSwap},
            {0.13, &FLocalCombatFixture::ClosePanel},
            {0.18, &FLocalCombatFixture::CastReequipped},
            {0.35, &FLocalCombatFixture::Approach},
        };

        FAutomationTestBase& Test;
        TWeakObjectPtr<APlayerController> Player;
        TWeakObjectPtr<AWarlockStoryCharacter> Pawn;
        TWeakObjectPtr<AWarlockStoryTestEnemy> Enemy;
        FKey TapKey;
        FVector Home = FVector::ZeroVector;
        float PlayerHealth = 0;
        float ManaBeforePanelInput = 0;
        float ManaBeforeEquippedCast = 0;
        int32 Index = 0;
        int32 CombatStep = 0;
        bool bObservedEffect = false;
        bool bObservedAttack = false;
        bool bObservedEnemyMove = false;
        double NextTime = 0;
        double Deadline = 0;
    };

    class FHostCombatFixture final : public IAutomationLatentCommand
    {
    public:
        FHostCombatFixture(FAutomationTestBase& InTest, AWarlockStoryCharacter& InHost, AWarlockStoryTestEnemy& InEnemy)
            : Test(InTest), Host(&InHost), Enemy(&InEnemy), Deadline(FPlatformTime::Seconds() + 75.0)
        {
        }

        virtual bool Update() override
        {
            if (!Host.IsValid() || !Enemy.IsValid() || FPlatformTime::Seconds() > Deadline)
            {
                Test.AddError(TEXT("The listen host did not observe the equipped cast, enemy attack, and leash return."));
                return true;
            }

            for (TActorIterator<AWarlockStoryCharacter> It(Host->GetWorld()); It; ++It)
            {
                const AWarlockStoryCharacter& Remote = **It;
                if (&Remote == Host.Get() || !IsPulseEquippedLeft(Remote))
                {
                    continue;
                }

                bObservedResistedCast |= Enemy->GetHealth() == 90.0f
                    && Remote.GetSpellcasting()->GetSlotCooldownRemaining(CombatTestLeftSlot) > 0.0f
                    && Remote.GetResources()->GetMana() < Remote.GetResources()->GetMaxMana();
                bObservedAttack |= Enemy->GetState() == EWarlockStoryTestEnemyState::Attacking
                    && Remote.GetResources()->GetHealth() < Remote.GetResources()->GetMaxHealth();
                bObservedReturn |= Enemy->GetState() == EWarlockStoryTestEnemyState::Returning;
                if (bObservedResistedCast && bObservedAttack && bObservedReturn && Enemy->GetState() == EWarlockStoryTestEnemyState::Idle)
                {
                    CheckCoverPath(Test, *Enemy);
                    if (FApp::CanEverRender())
                    {
                        Test.TestTrue(TEXT("Listen host sees a local effect from the client cast"), bObservedEffect);
                    }
                    Test.TestTrue(TEXT("Enemy and remote player gameplay ran on host authority"), Enemy->HasAuthority() && Remote.HasAuthority());
                    Test.TestEqual(TEXT("Host mana stayed unchanged"), Host->GetResources()->GetMana(), Host->GetResources()->GetMaxMana());
                    Test.AddInfo(TEXT("Host observed the remote loadout swap, resisted cast, enemy attack and return to idle."));
                    return true;
                }
            }
            bObservedEffect |= HasLocalCastEffect(Host->GetWorld());
            return false;
        }

    private:
        FAutomationTestBase& Test;
        TWeakObjectPtr<AWarlockStoryCharacter> Host;
        TWeakObjectPtr<AWarlockStoryTestEnemy> Enemy;
        double Deadline;
        bool bObservedResistedCast = false;
        bool bObservedAttack = false;
        bool bObservedReturn = false;
        bool bObservedEffect = false;
    };

    bool QueueCombatFixture(FAutomationTestBase& Test, ENetMode Mode)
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
            TActorIterator<AWarlockStoryTestEnemy> Enemy(World);
            if (Pawn && Enemy && Enemy->ActorHasTag(TEXT("TestEnemyFixture")))
            {
                if (Mode == NM_ListenServer)
                {
                    ADD_LATENT_AUTOMATION_COMMAND(FHostCombatFixture(Test, *Pawn, **Enemy));
                }
                else
                {
                    ADD_LATENT_AUTOMATION_COMMAND(FLocalCombatFixture(Test, *Player, *Pawn, **Enemy));
                }
                return true;
            }
        }

        Test.AddError(TEXT("Load L_MovementGym with the combat fixture and an active player."));
        return false;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryStandaloneCombatFixture, "WarlockStory.CombatFixture.Standalone",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryStandaloneCombatFixture::RunTest(const FString& Parameters)
{
    return QueueCombatFixture(*this, NM_Standalone);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryClientCombatFixture, "WarlockStory.CombatFixture.Client",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryClientCombatFixture::RunTest(const FString& Parameters)
{
    return QueueCombatFixture(*this, NM_Client);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryHostCombatFixture, "WarlockStory.CombatFixture.Host",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryHostCombatFixture::RunTest(const FString& Parameters)
{
    return QueueCombatFixture(*this, NM_ListenServer);
}
#endif
