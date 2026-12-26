#include "WarlockStoryCharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EnhancedInputDeveloperSettings.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "WarlockStoryInputBindings.h"

namespace
{
    class FDodgeAndBindingsSequence final : public IAutomationLatentCommand
    {
    public:
        FDodgeAndBindingsSequence(FAutomationTestBase& InTest, APlayerController& InPlayer,
            AWarlockStoryCharacter& InPawn)
            : Test(InTest), Player(&InPlayer), Pawn(&InPawn)
        {
            NextTime = InPawn.GetWorld()->GetTimeSeconds() + 0.35;
        }

        virtual bool Update() override
        {
            if (!Player.IsValid() || !Pawn.IsValid())
            {
                Test.AddError(TEXT("The local player or pawn was lost during the dodge test."));
                return true;
            }

            const double Now = Pawn->GetWorld()->GetTimeSeconds();
            if (Now < NextTime)
            {
                return false;
            }

            (this->*Steps[Index].Run)();
            ++Index;
            if (Index == UE_ARRAY_COUNT(Steps))
            {
                return true;
            }

            NextTime = Now + Steps[Index].Delay;
            return false;
        }

    private:
        void SendKey(const FKey& Key, EInputEvent Event) const
        {
            const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
            const float Value = Event == IE_Pressed ? 1.0f : 0.0f;
            Player->InputKey(FInputKeyEventArgs(nullptr, Device, Key, Event, Value, false, FPlatformTime::Cycles64()));
        }

        void PressDefault()
        {
            Test.TestTrue(TEXT("The default Dodge key is Q"),
                UWarlockStoryInputBindings::GetBoundKey(Player.Get(), DodgeMapping) == EKeys::Q);
            Test.TestTrue(TEXT("Movement directions have separate default bindings"),
                UWarlockStoryInputBindings::GetBoundKey(Player.Get(), TEXT("MoveForward")) == EKeys::W
                && UWarlockStoryInputBindings::GetBoundKey(Player.Get(), TEXT("MoveBackward")) == EKeys::S
                && UWarlockStoryInputBindings::GetBoundKey(Player.Get(), TEXT("MoveLeft")) == EKeys::A
                && UWarlockStoryInputBindings::GetBoundKey(Player.Get(), TEXT("MoveRight")) == EKeys::D);
            Player->SetControlRotation(FRotator(0.0, 180.0, 0.0));
            Start = Pawn->GetActorLocation();
            SendKey(EKeys::Q, IE_Pressed);
        }

        void CheckDefault()
        {
            const FVector Delta = Pawn->GetActorLocation() - Start;
            Test.TestTrue(TEXT("The default dodge moves forward from rest"),
                Delta.X < -150.0 && FMath::Abs(Delta.Y) < 50.0);
            SendKey(EKeys::Q, IE_Released);
        }

        void TryDuringCooldown()
        {
            Start = Pawn->GetActorLocation();
            SendKey(EKeys::Q, IE_Pressed);
        }

        void Rebind()
        {
            Test.TestTrue(TEXT("Another dodge is blocked by the cooldown"), FVector::Dist2D(Start, Pawn->GetActorLocation()) < 35.0);
            SendKey(EKeys::Q, IE_Released);

            Test.TestFalse(TEXT("Duplicate input is rejected"), UWarlockStoryInputBindings::RebindKey(Player.Get(), DodgeMapping, EKeys::E));
            Test.TestFalse(TEXT("An unknown mapping is rejected"), UWarlockStoryInputBindings::RebindKey(Player.Get(), TEXT("UnknownMapping"), EKeys::F));
            Test.TestFalse(TEXT("An analog axis is rejected"), UWarlockStoryInputBindings::RebindKey(Player.Get(), DodgeMapping, EKeys::MouseX));
            Test.TestTrue(TEXT("Dodge can be rebound to F"), UWarlockStoryInputBindings::RebindKey(Player.Get(), DodgeMapping, EKeys::F));
            Test.TestTrue(TEXT("The profile exposes the new Dodge key"),
                UWarlockStoryInputBindings::GetBoundKey(Player.Get(), DodgeMapping) == EKeys::F);

            const FString& Slot = GetDefault<UEnhancedInputDeveloperSettings>()->InputSettingsSaveSlotName;
            if (Slot.StartsWith(TEXT("WarlockStoryTest_")))
            {
                UWarlockStoryInputBindings::SaveBindings(Player.Get());
                const auto* Loaded = Cast<UEnhancedInputUserSettings>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
                const auto* Profile = Loaded ? Loaded->GetActiveKeyProfile() : nullptr;
                bool bSaved = false;
                const FKeyMappingRow* Row = Profile ? Profile->GetPlayerMappingRows().Find(DodgeMapping) : nullptr;
                if (Row)
                {
                    for (const FPlayerKeyMapping& Entry : Row->Mappings)
                    {
                        bSaved |= Entry.GetCurrentKey() == EKeys::F;
                    }
                }
                Test.TestTrue(TEXT("A separate disk read restores the rebound key"), bSaved);
            }
            else
            {
                Test.AddError(TEXT("Run against an isolated WarlockStoryTest_ Enhanced Input save slot."));
            }
        }

        void PressOldKey()
        {
            Start = Pawn->GetActorLocation();
            SendKey(EKeys::Q, IE_Pressed);
        }

        void CheckOldKey()
        {
            Test.TestTrue(TEXT("The old key no longer dodges when the cooldown is ready"),
                FVector::Dist2D(Start, Pawn->GetActorLocation()) < 35.0);
            SendKey(EKeys::Q, IE_Released);
            // Strafe toward the open middle lane, away from the refill station.
            SendKey(EKeys::D, IE_Pressed);
        }

        void PressNewKey()
        {
            Start = Pawn->GetActorLocation();
            SendKey(EKeys::F, IE_Pressed);
        }

        void ReleaseNewKey()
        {
            SendKey(EKeys::D, IE_Released);
            SendKey(EKeys::F, IE_Released);
        }

        void CheckNewKey()
        {
            const FVector Delta = Pawn->GetActorLocation() - Start;
            Test.TestTrue(FString::Printf(TEXT("Rebound F dodges in the held strafe direction (delta %s)"), *Delta.ToCompactString()),
                Delta.Y < -150.0 && FMath::Abs(Delta.X) < 65.0);
            Test.TestTrue(TEXT("Reset restores the default key"), UWarlockStoryInputBindings::ResetKey(Player.Get(), DodgeMapping));
            Test.TestTrue(TEXT("Dodge reads as Q again"), UWarlockStoryInputBindings::GetBoundKey(Player.Get(), DodgeMapping) == EKeys::Q);
        }

        struct FStep
        {
            double Delay;
            void (FDodgeAndBindingsSequence::*Run)();
        };

        static constexpr FStep Steps[] = {
            {0.0, &FDodgeAndBindingsSequence::PressDefault},
            {0.36, &FDodgeAndBindingsSequence::CheckDefault},
            {0.07, &FDodgeAndBindingsSequence::TryDuringCooldown},
            {0.27, &FDodgeAndBindingsSequence::Rebind},
            {0.40, &FDodgeAndBindingsSequence::PressOldKey},
            {0.30, &FDodgeAndBindingsSequence::CheckOldKey},
            {0.13, &FDodgeAndBindingsSequence::PressNewKey},
            {0.05, &FDodgeAndBindingsSequence::ReleaseNewKey},
            {0.40, &FDodgeAndBindingsSequence::CheckNewKey},
        };

        FAutomationTestBase& Test;
        TWeakObjectPtr<APlayerController> Player;
        TWeakObjectPtr<AWarlockStoryCharacter> Pawn;
        const FName DodgeMapping = UWarlockStoryInputBindings::DodgeMapping;
        FVector Start = FVector::ZeroVector;
        int32 Index = 0;
        double NextTime = 0.0;
    };

    bool QueueDodgeTest(FAutomationTestBase& Test, ENetMode NetMode)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (World && World->WorldType == EWorldType::Game && World->GetNetMode() == NetMode
                && World->GetMapName() == TEXT("L_MovementGym"))
            {
                APlayerController* Player = World->GetFirstPlayerController();
                auto* Pawn = Player ? Cast<AWarlockStoryCharacter>(Player->GetPawn()) : nullptr;
                if (Pawn)
                {
                    ADD_LATENT_AUTOMATION_COMMAND(FDodgeAndBindingsSequence(Test, *Player, *Pawn));
                    return true;
                }
            }
        }

        Test.AddError(TEXT("Load L_MovementGym with a possessed player in the test's network mode."));
        return false;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryStandaloneDodgeTest, "WarlockStory.Standalone.PlayerDodgeAndBindings",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryStandaloneDodgeTest::RunTest(const FString& Parameters)
{
    return QueueDodgeTest(*this, NM_Standalone);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryClientDodgeTest, "WarlockStory.ListenServer.PlayerDodgeAndBindings",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryClientDodgeTest::RunTest(const FString& Parameters)
{
    return QueueDodgeTest(*this, NM_Client);
}

#endif
