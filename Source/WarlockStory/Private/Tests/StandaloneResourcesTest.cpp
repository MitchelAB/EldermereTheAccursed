#include "WarlockStoryCharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "WarlockStoryHUD.h"
#include "WarlockStoryInteractable.h"
#include "WarlockStoryResourceStation.h"
#include "WarlockStoryResourcesComponent.h"

namespace
{
    class FResourceStationSequence final : public IAutomationLatentCommand
    {
    public:
        FResourceStationSequence(FAutomationTestBase& InTest, APlayerController& InPlayer,
            AWarlockStoryCharacter& InCharacter, AActor& InDrain, AActor& InRefill)
            : Test(InTest), Player(&InPlayer), Character(&InCharacter), Drain(&InDrain), Refill(&InRefill)
        {
            NextTime = InCharacter.GetWorld()->GetTimeSeconds() + 0.35;
        }

        virtual bool Update() override
        {
            if (!Player.IsValid() || !Character.IsValid() || !Drain.IsValid() || !Refill.IsValid())
            {
                Test.AddError(TEXT("The player or resource stations were lost during the test."));
                return true;
            }

            const double Now = Character->GetWorld()->GetTimeSeconds();
            if (Now < NextTime)
            {
                return false;
            }

            const auto RunStep = Steps[StepIndex];
            (this->*RunStep)();
            ++StepIndex;
            NextTime = Now + 0.25;
            return StepIndex == UE_ARRAY_COUNT(Steps);
        }

    private:
        void SendInteract(EInputEvent Event)
        {
            const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
            const float Amount = Event == IE_Pressed ? 1.0f : 0.0f;
            Player->InputKey(FInputKeyEventArgs(nullptr, Device, EKeys::E, Event, Amount, false, FPlatformTime::Cycles64()));
        }

        void AimAt(const AActor& Target)
        {
            Player->SetControlRotation((Target.GetActorLocation() - Character->GetPawnViewLocation()).Rotation());
        }

        void StandNear(const AActor& Target)
        {
            FVector Position = Target.GetActorLocation() - FVector(170.0, 0.0, 0.0);
            Position.Z = 94.0;
            Test.TestTrue(TEXT("Player can stand next to the station"), Character->TeleportTo(Position, FRotator::ZeroRotator));
        }

        void CheckResources(const TCHAR* HealthDescription, const TCHAR* ManaDescription, float Health, float Mana)
        {
            Test.TestEqual(HealthDescription, Character->GetResources()->GetHealth(), Health);
            Test.TestEqual(ManaDescription, Character->GetResources()->GetMana(), Mana);
        }

        void PressOutOfRange()
        {
            Test.TestTrue(TEXT("The resource HUD is assigned to the player"), Player->GetHUD()->IsA<AWarlockStoryHUD>());
            AimAt(*Drain.Get());
            Test.TestNull(TEXT("Distant stations are not interaction targets"), Character->FindInteractionTarget());
            SendInteract(IE_Pressed);
        }

        void ReleaseOutOfRange()
        {
            CheckResources(TEXT("Health starts full and remains full out of range"),
                TEXT("Mana starts full and remains full out of range"), 100.0f, 100.0f);
            SendInteract(IE_Released);
        }

        void PressWhileFacingAway()
        {
            StandNear(*Drain.Get());
            Player->SetControlRotation(FRotator(0.0, 180.0, 0.0));
            Test.TestNull(TEXT("The nearby station is not targeted while facing away"), Character->FindInteractionTarget());
            SendInteract(IE_Pressed);
        }

        void ReleaseWhileFacingAway()
        {
            CheckResources(TEXT("Facing away preserves health"), TEXT("Facing away preserves mana"), 100.0f, 100.0f);
            SendInteract(IE_Released);
        }

        void PressDrain()
        {
            AimAt(*Drain.Get());
            Test.TestTrue(TEXT("The close, visible station is the interaction target"),
                Character->FindInteractionTarget() == Drain.Get());
            Test.TestFalse(TEXT("The targeted station supplies a prompt"),
                IWarlockStoryInteractable::Execute_GetInteractionPrompt(Drain.Get()).IsEmpty());
            SendInteract(IE_Pressed);
        }

        void ReleaseDrain()
        {
            CheckResources(TEXT("Holding E applies health damage once"), TEXT("Holding E spends mana once"), 75.0f, 80.0f);
            SendInteract(IE_Released);

            UWarlockStoryResourcesComponent* Resources = Character->GetResources();
            Test.TestTrue(TEXT("An affordable mana spend succeeds"), Resources->TrySpendMana(75.0f));
            Test.TestFalse(TEXT("An unaffordable mana spend is rejected"), Resources->TrySpendMana(20.0f));
            Test.TestEqual(TEXT("Rejected mana spend preserves the remaining balance"), Resources->GetMana(), 5.0f);
            Test.TestTrue(TEXT("The exact remaining mana can be spent"), Resources->TrySpendMana(5.0f));
            UGameplayStatics::ApplyDamage(Character.Get(), 100.0f, Player.Get(), Drain.Get(), nullptr);
            CheckResources(TEXT("Damage is clamped at zero health"), TEXT("Mana can be spent down to zero"), 0.0f, 0.0f);
        }

        void PressRefill()
        {
            StandNear(*Refill.Get());
            AimAt(*Refill.Get());
            Test.TestTrue(TEXT("The refill station can be targeted"), Character->FindInteractionTarget() == Refill.Get());
            SendInteract(IE_Pressed);
        }

        void ReleaseRefill()
        {
            CheckResources(TEXT("Refill restores maximum health"), TEXT("Refill restores maximum mana"), 100.0f, 100.0f);
            SendInteract(IE_Released);
            Character->TeleportTo(FVector(0.0, 0.0, 94.0), FRotator::ZeroRotator);
            Player->SetControlRotation(FRotator::ZeroRotator);
        }

        using FStep = void (FResourceStationSequence::*)();
        static constexpr FStep Steps[] = {
            &FResourceStationSequence::PressOutOfRange,
            &FResourceStationSequence::ReleaseOutOfRange,
            &FResourceStationSequence::PressWhileFacingAway,
            &FResourceStationSequence::ReleaseWhileFacingAway,
            &FResourceStationSequence::PressDrain,
            &FResourceStationSequence::ReleaseDrain,
            &FResourceStationSequence::PressRefill,
            &FResourceStationSequence::ReleaseRefill,
        };

        FAutomationTestBase& Test;
        TWeakObjectPtr<APlayerController> Player;
        TWeakObjectPtr<AWarlockStoryCharacter> Character;
        TWeakObjectPtr<AActor> Drain;
        TWeakObjectPtr<AActor> Refill;
        int32 StepIndex = 0;
        double NextTime = 0.0;
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryStandaloneResourcesTest, "WarlockStory.Standalone.InteractionAndResources",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryStandaloneResourcesTest::RunTest(const FString& Parameters)
{
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (!World || World->WorldType != EWorldType::Game || World->GetNetMode() != NM_Standalone
            || World->GetMapName() != TEXT("L_MovementGym"))
        {
            continue;
        }

        APlayerController* Player = World->GetFirstPlayerController();
        AWarlockStoryCharacter* Character = Player ? Cast<AWarlockStoryCharacter>(Player->GetPawn()) : nullptr;
        AActor* Drain = nullptr;
        AActor* Refill = nullptr;
        for (TActorIterator<AWarlockStoryResourceStation> Station(World); Station; ++Station)
        {
            if (Station->ActorHasTag(TEXT("ResourceDrain")))
            {
                Drain = *Station;
            }
            else if (Station->ActorHasTag(TEXT("ResourceRefill")))
            {
                Refill = *Station;
            }
        }

        if (Character && Player->GetHUD() && Drain && Refill)
        {
            ADD_LATENT_AUTOMATION_COMMAND(FResourceStationSequence(*this, *Player, *Character, *Drain, *Refill));
            return true;
        }
    }

    AddError(TEXT("Launch L_MovementGym in standalone with the player HUD and both resource stations."));
    return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryArcaneRitualRefillTest, "WarlockStory.Arcane.RitualRefill",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryArcaneRitualRefillTest::RunTest(const FString& Parameters)
{
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (!World || Context.WorldType != EWorldType::Game || World->GetNetMode() != NM_Standalone
            || World->GetMapName() != TEXT("L_ArcaneTestingGrounds"))
        {
            continue;
        }
        auto* Player = World->GetFirstPlayerController();
        auto* Character = Player ? Cast<AWarlockStoryCharacter>(Player->GetPawn()) : nullptr;
        for (AWarlockStoryResourceStation* Altar : TActorRange<AWarlockStoryResourceStation>(World))
        {
            if (!Character || !Altar->ActorHasTag(TEXT("ArcaneRitualRefill")))
            {
                continue;
            }

            FVector ViewTarget;
            FVector Extent;
            Altar->GetActorBounds(true, ViewTarget, Extent);
            FVector Position = ViewTarget - FVector(170.0, 0.0, 0.0);
            Position.Z = 94.0;
            if (!TestTrue(TEXT("The player can stand in front of the altar"), Character->TeleportTo(Position, FRotator::ZeroRotator)))
            {
                return false;
            }
            Player->SetControlRotation((ViewTarget - Character->GetPawnViewLocation()).Rotation());
            if (!TestTrue(TEXT("Aiming at the altar shows its normal interaction target"),
                Character->FindInteractionTarget() == Altar))
            {
                return false;
            }
            auto* Resources = Character->GetResources();
            UGameplayStatics::ApplyDamage(Character, 23.0f, Player, Altar, nullptr);
            Resources->TrySpendMana(17.0f);
            TestTrue(TEXT("The player has resources to recover"), Resources->GetHealth() < Resources->GetMaxHealth()
                && Resources->GetMana() < Resources->GetMaxMana());
            IWarlockStoryInteractable::Execute_Interact(Altar, Character);
            TestEqual(TEXT("The altar refills health"), Resources->GetHealth(), Resources->GetMaxHealth());
            TestEqual(TEXT("The altar refills mana"), Resources->GetMana(), Resources->GetMaxMana());
            return true;
        }
    }
    AddError(TEXT("Launch the Arcane Testing Grounds in standalone with the tagged ritual refill altar."));
    return false;
}

#endif
