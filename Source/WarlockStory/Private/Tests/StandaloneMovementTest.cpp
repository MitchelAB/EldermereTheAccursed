#include "WarlockStoryCharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"

namespace
{
    void SendKey(APlayerController* Player, const FKey& Key, EInputEvent Event, float Value = 1.0f)
    {
        const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
        const FInputKeyEventArgs Args(nullptr, Device, Key, Event, Value, false, FPlatformTime::Cycles64());
        Player->InputKey(Args);
    }

    class FMovementSequence final : public IAutomationLatentCommand
    {
    public:
        FMovementSequence(FAutomationTestBase& InTest, APlayerController& InPlayer, AWarlockStoryCharacter& InCharacter)
            : Test(InTest), Player(&InPlayer), Character(&InCharacter)
        {
            Steps = {
                {0.35, &FMovementSequence::StartWalking},
                {0.55, &FMovementSequence::StartSprinting},
                {0.55, &FMovementSequence::StopSprinting},
                {0.55, &FMovementSequence::StartStrafing},
                {0.30, &FMovementSequence::StartCrouching},
                {0.20, &FMovementSequence::StopCrouching},
                {0.20, &FMovementSequence::StartJumping},
                {0.20, &FMovementSequence::StopJumping},
                {0.95, &FMovementSequence::LookAround},
                {0.20, &FMovementSequence::CheckLook},
            };
            NextTime = InCharacter.GetWorld()->GetTimeSeconds() + Steps[0].Delay;
        }

        virtual bool Update() override
        {
            if (!Player.IsValid() || !Character.IsValid())
            {
                Test.AddError(TEXT("The standalone player or pawn was lost during the movement test."));
                return true;
            }

            const double Now = Character->GetWorld()->GetTimeSeconds();
            if (Now < NextTime)
            {
                return false;
            }

            (this->*Steps[StepIndex].Run)();
            ++StepIndex;
            if (StepIndex == Steps.Num())
            {
                return true;
            }

            NextTime = Now + Steps[StepIndex].Delay;
            return false;
        }

    private:
        void StartWalking()
        {
            Test.TestTrue(TEXT("Pawn starts on the test floor"), Character->GetCharacterMovement()->IsMovingOnGround());
            Position = Character->GetActorLocation();
            SendKey(Player.Get(), EKeys::W, IE_Pressed);
        }

        void StartSprinting()
        {
            Test.TestTrue(TEXT("W walks forward"), Character->GetActorLocation().X - Position.X > 80.0);
            WalkSpeed = Character->GetVelocity().Size2D();
            SendKey(Player.Get(), EKeys::LeftShift, IE_Pressed);
        }

        void StopSprinting()
        {
            Test.TestTrue(TEXT("Holding Shift increases actual ground speed"), Character->GetVelocity().Size2D() > WalkSpeed + 100.0);
            SendKey(Player.Get(), EKeys::LeftShift, IE_Released, 0.0f);
        }

        void StartStrafing()
        {
            Test.TestTrue(TEXT("Releasing Shift restores walking speed"), FMath::IsNearlyEqual(Character->GetVelocity().Size2D(), WalkSpeed, 20.0));
            SendKey(Player.Get(), EKeys::W, IE_Released, 0.0f);
            Position = Character->GetActorLocation();
            SendKey(Player.Get(), EKeys::D, IE_Pressed);
        }

        void StartCrouching()
        {
            Test.TestTrue(TEXT("D strafes right"), Character->GetActorLocation().Y - Position.Y > 30.0);
            SendKey(Player.Get(), EKeys::D, IE_Released, 0.0f);
            CameraHeight = Player->PlayerCameraManager->GetCameraLocation().Z;
            SendKey(Player.Get(), EKeys::LeftControl, IE_Pressed);
        }

        void StopCrouching()
        {
            Test.TestTrue(TEXT("Holding Ctrl crouches"), Character->bIsCrouched);
            Test.TestTrue(TEXT("Crouch lowers the first-person camera"), Player->PlayerCameraManager->GetCameraLocation().Z < CameraHeight - 20.0);
            SendKey(Player.Get(), EKeys::LeftControl, IE_Released, 0.0f);
        }

        void StartJumping()
        {
            Test.TestFalse(TEXT("Releasing Ctrl stands up"), Character->bIsCrouched);
            Position = Character->GetActorLocation();
            SendKey(Player.Get(), EKeys::SpaceBar, IE_Pressed);
        }

        void StopJumping()
        {
            Test.TestTrue(TEXT("Space jumps above the floor"), Character->GetActorLocation().Z - Position.Z > 35.0);
            SendKey(Player.Get(), EKeys::SpaceBar, IE_Released, 0.0f);
        }

        void LookAround()
        {
            Test.TestTrue(TEXT("Character lands after jumping"), Character->GetCharacterMovement()->IsMovingOnGround());
            Rotation = Player->GetControlRotation();
            SendKey(Player.Get(), EKeys::MouseX, IE_Axis, 18.0f);
            SendKey(Player.Get(), EKeys::MouseY, IE_Axis, 12.0f);
        }

        void CheckLook()
        {
            const FRotator Delta = (Player->GetControlRotation() - Rotation).GetNormalized();
            Test.TestTrue(TEXT("Mouse changes camera yaw"), FMath::Abs(Delta.Yaw) > 0.5);
            Test.TestTrue(TEXT("Mouse changes camera pitch"), FMath::Abs(Delta.Pitch) > 0.5);
        }

        struct FStep
        {
            double Delay;
            void (FMovementSequence::*Run)();
        };

        FAutomationTestBase& Test;
        TWeakObjectPtr<APlayerController> Player;
        TWeakObjectPtr<AWarlockStoryCharacter> Character;
        TArray<FStep> Steps;
        int32 StepIndex = 0;
        double NextTime = 0.0;
        double WalkSpeed = 0.0;
        double CameraHeight = 0.0;
        FVector Position = FVector::ZeroVector;
        FRotator Rotation = FRotator::ZeroRotator;
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryStandaloneMovementTest, "WarlockStory.Standalone.Movement",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryStandaloneMovementTest::RunTest(const FString& Parameters)
{
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (World && World->WorldType == EWorldType::Game && World->GetNetMode() == NM_Standalone
            && World->GetMapName() == TEXT("L_MovementGym"))
        {
            APlayerController* Player = World->GetFirstPlayerController();
            AWarlockStoryCharacter* Character = Player ? Cast<AWarlockStoryCharacter>(Player->GetPawn()) : nullptr;
            if (Character && Character->FindComponentByClass<UCameraComponent>() && Player->PlayerCameraManager)
            {
                ADD_LATENT_AUTOMATION_COMMAND(FMovementSequence(*this, *Player, *Character));
                return true;
            }
        }
    }

    AddError(TEXT("Launch L_MovementGym in standalone with the WarlockStory game mode and first-person pawn."));
    return false;
}

#endif
