#include "WarlockStoryCharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "PrimitiveSceneProxy.h"
#include "RenderingThread.h"
#include "SceneView.h"
#include "WarlockStoryMovementComponent.h"

namespace
{
    void CheckPlaceholder(FAutomationTestBase& Test, APlayerController& Viewer, AWarlockStoryCharacter& Pawn)
    {
        TInlineComponentArray<UStaticMeshComponent*> Parts(&Pawn);
        Parts.RemoveAll([](const UStaticMeshComponent* Part)
        {
            return !Part->ComponentHasTag(TEXT("RemotePlayerPlaceholder"));
        });

        Test.TestEqual(TEXT("The placeholder has six body parts"), Parts.Num(), 6);
        TArray<const FPrimitiveSceneProxy*> Proxies;
        for (const UStaticMeshComponent* Part : Parts)
        {
            Test.TestTrue(TEXT("Placeholder parts have geometry and follow the character mesh"),
                Part->GetStaticMesh() && Part->GetAttachParent() == Pawn.GetMesh());
            Test.TestTrue(TEXT("Placeholder parts are viewable by other players"),
                Part->IsVisible() && !Part->bHiddenInGame && Part->bOwnerNoSee && !Part->bOnlyOwnerSee);
            Test.TestTrue(TEXT("Placeholder parts do not affect movement or traces"),
                Part->GetCollisionEnabled() == ECollisionEnabled::NoCollision && !Part->GetGenerateOverlapEvents());
            Proxies.Add(Part->GetSceneProxy());
        }

        if (!FApp::CanEverRender())
        {
            return;
        }

        ULocalPlayer* LocalPlayer = Viewer.GetLocalPlayer();
        UGameViewportClient* ViewportClient = LocalPlayer ? LocalPlayer->ViewportClient : nullptr;
        if (!ViewportClient || !ViewportClient->Viewport)
        {
            Test.AddError(TEXT("A rendered test requires a game viewport."));
            return;
        }

        FSceneViewFamilyContext Family(FSceneViewFamily::ConstructionValues(
            ViewportClient->Viewport, Pawn.GetWorld()->Scene, ViewportClient->EngineShowFlags)
            .SetRealtimeUpdate(true));
        FVector ViewLocation;
        FRotator ViewRotation;
        FSceneView* View = LocalPlayer->CalcSceneView(&Family, ViewLocation, ViewRotation, ViewportClient->Viewport);
        if (!View)
        {
            Test.AddError(TEXT("Could not construct the active first-person view."));
            return;
        }

        const bool bExpectShown = Viewer.GetPawn() != &Pawn;
        bool bViewMatched = true;
        ENQUEUE_RENDER_COMMAND(WarlockStoryCheckBodyVisibility)(
            [View, Proxies = MoveTemp(Proxies), bExpectShown, &bViewMatched](FRHICommandListImmediate&)
            {
                for (const FPrimitiveSceneProxy* Proxy : Proxies)
                {
                    bViewMatched &= Proxy && Proxy->IsShown(View) == bExpectShown;
                }
            });
        FlushRenderingCommands();

        Test.TestTrue(bExpectShown ? TEXT("The renderer includes the other player's body in this view")
            : TEXT("The renderer hides the body from its owning first-person view"), bViewMatched);
    }

    AWarlockStoryCharacter* FindOtherPawn(UWorld* World, const APawn* LocalPawn)
    {
        for (TActorIterator<AWarlockStoryCharacter> It(World); It; ++It)
        {
            if (*It != LocalPawn && It->GetPlayerState())
            {
                return *It;
            }
        }
        return nullptr;
    }

    void SendKey(APlayerController& Player, const FKey& Key, EInputEvent Event)
    {
        const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
        const float Value = Event == IE_Pressed ? 1.0f : 0.0f;
        Player.InputKey(FInputKeyEventArgs(nullptr, Device, Key, Event, Value, false, FPlatformTime::Cycles64()));
    }

    class FLocalSprintSequence final : public IAutomationLatentCommand
    {
    public:
        FLocalSprintSequence(FAutomationTestBase& InTest, APlayerController& InPlayer, AWarlockStoryCharacter& InPawn)
            : Test(InTest), Player(&InPlayer), Pawn(&InPawn)
        {
            NextTime = InPawn.GetWorld()->GetTimeSeconds() + 0.4;
        }

        virtual bool Update() override
        {
            if (!Player.IsValid() || !Pawn.IsValid())
            {
                Test.AddError(TEXT("The local player or pawn was lost during the sprint test."));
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
        const UWarlockStoryMovementComponent& Movement() const
        {
            return *CastChecked<UWarlockStoryMovementComponent>(Pawn->GetCharacterMovement());
        }

        void PressWalk()
        {
            auto& Controller = *Player.Get();
            CheckPlaceholder(Test, Controller, *Pawn.Get());
            if (Pawn->GetNetMode() == NM_Client)
            {
                Test.TestTrue(TEXT("The player uses an autonomous proxy"), Pawn->GetLocalRole() == ROLE_AutonomousProxy);
                auto* Other = FindOtherPawn(Pawn->GetWorld(), Pawn.Get());
                if (Test.TestNotNull(TEXT("The host pawn exists on the remote client"), Other))
                {
                    Test.TestTrue(TEXT("The host is a simulated proxy"), Other->GetLocalRole() == ROLE_SimulatedProxy);
                    CheckPlaceholder(Test, Controller, *Other);
                }
            }

            Controller.SetControlRotation(FRotator::ZeroRotator);
            SendKey(Controller, EKeys::W, IE_Pressed);
        }

        void PressSprint()
        {
            Test.TestTrue(TEXT("Walk speed matches the normal cap"),
                FMath::IsNearlyEqual(Pawn->GetVelocity().Size2D(), Movement().MaxWalkSpeed, 30.0));
            SendKey(*Player.Get(), EKeys::LeftShift, IE_Pressed);
        }

        void CheckPredictedCap()
        {
            Test.TestTrue(TEXT("Sprint input immediately changes the local movement cap"),
                Movement().IsSprintRequested() && Movement().GetMaxSpeed() == Movement().SprintSpeed);
        }

        void PressCrouch()
        {
            Test.TestTrue(TEXT("Sprint reaches the configured speed"),
                FMath::IsNearlyEqual(Pawn->GetVelocity().Size2D(), Movement().SprintSpeed, 30.0));
            SendKey(*Player.Get(), EKeys::LeftControl, IE_Pressed);
        }

        void ReleaseCrouch()
        {
            Test.TestTrue(TEXT("Crouch overrides sprint while Shift remains held"),
                Pawn->bIsCrouched && Movement().IsSprintRequested()
                && FMath::IsNearlyEqual(Pawn->GetVelocity().Size2D(), Movement().MaxWalkSpeedCrouched, 30.0));
            SendKey(*Player.Get(), EKeys::LeftControl, IE_Released);
        }

        void ReleaseSprint()
        {
            Test.TestTrue(TEXT("Standing resumes the held sprint"),
                !Pawn->bIsCrouched && FMath::IsNearlyEqual(Pawn->GetVelocity().Size2D(), Movement().SprintSpeed, 30.0));
            SendKey(*Player.Get(), EKeys::LeftShift, IE_Released);
        }

        void CheckRelease()
        {
            Test.TestTrue(TEXT("Releasing Shift restores the walking cap and speed"),
                !Movement().IsSprintRequested() && Movement().GetMaxSpeed() == Movement().MaxWalkSpeed
                && FMath::IsNearlyEqual(Pawn->GetVelocity().Size2D(), Movement().MaxWalkSpeed, 30.0));
            SendKey(*Player.Get(), EKeys::W, IE_Released);
        }

        struct FStep
        {
            double Delay;
            void (FLocalSprintSequence::*Run)();
        };

        static constexpr FStep Steps[] = {
            {0.0, &FLocalSprintSequence::PressWalk},
            {0.52, &FLocalSprintSequence::PressSprint},
            {0.06, &FLocalSprintSequence::CheckPredictedCap},
            {0.46, &FLocalSprintSequence::PressCrouch},
            {0.52, &FLocalSprintSequence::ReleaseCrouch},
            {0.52, &FLocalSprintSequence::ReleaseSprint},
            {0.52, &FLocalSprintSequence::CheckRelease},
        };

        FAutomationTestBase& Test;
        TWeakObjectPtr<APlayerController> Player;
        TWeakObjectPtr<AWarlockStoryCharacter> Pawn;
        int32 Index = 0;
        double NextTime = 0.0;
    };

    class FHostSprintSequence final : public IAutomationLatentCommand
    {
    public:
        FHostSprintSequence(FAutomationTestBase& InTest, APlayerController& InHost)
            : Test(InTest), Host(&InHost), Deadline(FPlatformTime::Seconds() + 75.0)
        {
        }

        virtual bool Update() override
        {
            if (!Host.IsValid() || FPlatformTime::Seconds() >= Deadline)
            {
                Test.AddError(FString::Printf(TEXT("Host stopped waiting for client sprint at step %d."), static_cast<int32>(Step)));
                return true;
            }

            AWarlockStoryCharacter* Remote = FindOtherPawn(Host->GetWorld(), Host->GetPawn());
            if (!Remote || !Remote->GetController())
            {
                return false;
            }

            const auto& Move = *CastChecked<UWarlockStoryMovementComponent>(Remote->GetCharacterMovement());
            const double Speed = Remote->GetVelocity().Size2D();
            switch (Step)
            {
            case EStep::Joined:
                Test.TestTrue(TEXT("Listen host has authority over the remote pawn"), Remote->HasAuthority());
                CheckPlaceholder(Test, *Host.Get(), *Remote);
                if (auto* HostPawn = Cast<AWarlockStoryCharacter>(Host->GetPawn()))
                {
                    CheckPlaceholder(Test, *Host.Get(), *HostPawn);
                }
                Step = EStep::Sprinting;
                break;
            case EStep::Sprinting:
                if (Move.IsSprintRequested() && !Remote->bIsCrouched
                    && FMath::IsNearlyEqual(Speed, Move.SprintSpeed, 30.0))
                {
                    Test.AddInfo(TEXT("The host decoded the sprint flag and reached the server's sprint speed."));
                    Step = EStep::Crouching;
                }
                break;
            case EStep::Crouching:
                if (Move.IsSprintRequested() && Remote->bIsCrouched
                    && FMath::IsNearlyEqual(Speed, Move.MaxWalkSpeedCrouched, 30.0))
                {
                    Test.AddInfo(TEXT("The host applied crouch speed with the sprint flag still set."));
                    Step = EStep::Walking;
                }
                break;
            case EStep::Walking:
                if (!Move.IsSprintRequested() && !Remote->bIsCrouched
                    && FMath::IsNearlyEqual(Speed, Move.MaxWalkSpeed, 30.0))
                {
                    Test.AddInfo(TEXT("The host decoded sprint release and restored walking speed."));
                    return true;
                }
                break;
            }
            return false;
        }

    private:
        enum class EStep { Joined, Sprinting, Crouching, Walking };

        FAutomationTestBase& Test;
        TWeakObjectPtr<APlayerController> Host;
        double Deadline;
        EStep Step = EStep::Joined;
    };

    APlayerController* FindTestPlayer(ENetMode Mode)
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (World && World->WorldType == EWorldType::Game && World->GetNetMode() == Mode
                && World->GetMapName() == TEXT("L_MovementGym"))
            {
                return World->GetFirstPlayerController();
            }
        }
        return nullptr;
    }

    bool QueueLocalSprint(FAutomationTestBase& Test, ENetMode Mode)
    {
        APlayerController* Player = FindTestPlayer(Mode);
        auto* Pawn = Player ? Cast<AWarlockStoryCharacter>(Player->GetPawn()) : nullptr;
        if (Pawn)
        {
            ADD_LATENT_AUTOMATION_COMMAND(FLocalSprintSequence(Test, *Player, *Pawn));
            return true;
        }

        Test.AddError(TEXT("The sprint test requires a locally possessed pawn on L_MovementGym."));
        return false;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryStandaloneSprintTest, "WarlockStory.Standalone.SprintAndPlaceholder",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryStandaloneSprintTest::RunTest(const FString& Parameters)
{
    return QueueLocalSprint(*this, NM_Standalone);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryListenClientSprintTest, "WarlockStory.ListenServer.SprintAndPlaceholder",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryListenClientSprintTest::RunTest(const FString& Parameters)
{
    return QueueLocalSprint(*this, NM_Client);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryListenHostSprintTest, "WarlockStory.ListenHost.SprintAndPlaceholder",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FWarlockStoryListenHostSprintTest::RunTest(const FString& Parameters)
{
    APlayerController* Host = FindTestPlayer(NM_ListenServer);
    if (Host && Host->GetPawn())
    {
        ADD_LATENT_AUTOMATION_COMMAND(FHostSprintSequence(*this, *Host));
        return true;
    }

    AddError(TEXT("Launch the movement gym as a playable listen host."));
    return false;
}

#endif
