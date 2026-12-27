#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HighlandMagicComponent.h"
#include "HighlandServant.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHighlandMagicTest, "WarlockStory.Terrain.MagicWalk",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FHighlandMagicTest::RunTest(const FString&)
{
    for (const auto& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (Context.WorldType != EWorldType::Game || !World || World->GetNetMode() != NM_Standalone
            || !UHighlandMagicComponent::Enabled(World)) continue;
        auto* Player = World->GetFirstPlayerController();
        APawn* Pawn = Player ? Player->GetPawn() : nullptr;
        auto* Magic = Pawn && Pawn->IsLocallyControlled() ? Pawn->FindComponentByClass<UHighlandMagicComponent>() : nullptr;
        if (!TestNotNull(TEXT("Local pawn has -HighlandMagic"), Magic)) return false;
        TestEqual(TEXT("Initial school"), Magic->GetIndex(), 0);
        Magic->Step(-1);
        TestEqual(TEXT("Reverse wrap"), Magic->GetIndex(), 12);
        Magic->Step(1);
        const auto Original = Player->GetControlRotation();
        Player->SetControlRotation(FRotator(-14., Original.Yaw, 0.));
        const auto Shot = [](const TCHAR* File)
        {
            if (!FParse::Param(FCommandLine::Get(), TEXT("HighlandNoCapture")))
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
                    FPaths::ProjectSavedDir() / TEXT("Artifacts") / File), false, false);
        };
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this, Index = 0, Stage = 0,
            Next = World->GetTimeSeconds() + 1.5, Deadline = FPlatformTime::Seconds() + 60.,
            bShown = false, bImpact = false, Fired=0., FlightShot=false, LastShot=-1,
            Before=FVector::ZeroVector, Moving=0.]() mutable
        {
            if (!IsValid(Player) || !IsValid(Magic) || Player->GetPawn() != Pawn || FPlatformTime::Seconds() > Deadline)
            {
                AddError(FString::Printf(TEXT("Lost pawn or timed out at school %d stage %d"), Index, Stage));
                return true;
            }
            const double Now = World->GetTimeSeconds();
            if (Now < Next) return false;
            if (Stage==5)
            {
                auto* Rig=Pawn->FindComponentByClass<UHighlandWalkerBody>();
                if (!TestNotNull(TEXT("Articulated servant"),Rig)) return true;
                if (Now-Moving<1.5)
                {
                    Pawn->AddMovementInput(-FRotator(0,Original.Yaw,0).Vector());
                    if (Now-Moving>.64 && LastShot!=14)
                    {
                        Shot(TEXT("WalkerStride.png"));
                        LastShot=14;
                    }
                    return false;
                }
                TestTrue(TEXT("Boot advanced with player"),FVector::Dist2D(Before,Rig->Parts[3]->GetComponentLocation())>40.);
                Magic->Dismiss();
                TestFalse(TEXT("Servant dismissed"),Magic->HasServant());
                Player->SetControlRotation(Original);
                return true;
            }
            if (Stage == 0)
            {
                Magic->Hold();
                Next = Now + .45;
                Stage = 1;
                return false;
            }
            if (Stage == 1)
            {
                TestTrue(TEXT("Held effect stays visible"), Magic->IsShowing());
                Shot(TEXT("HighlandMagicHeld.png"));
                Next = Now + .15;
                Stage = 2;
                return false;
            }
            if (Stage == 2)
            {
                Magic->Release();
                Stage = 3;
                Next = Now + .2;
                return false;
            }
            if (Stage == 3)
            {
                if (Magic->IsShowing()) return false;
                // Face the open road for Soul. The previous cast raised a servant on the original sightline.
                if (Index==5 && LastShot!=13)
                {
                    Player->SetControlRotation(FRotator(-14.,Original.Yaw-32.,0.));
                    LastShot=13;
                    Next=Now+.15;
                    return false;
                }
                if (Index==6) Player->SetControlRotation(FRotator(-14.,Original.Yaw,0.));
                TestEqual(TEXT("School selection"), Magic->GetIndex(), Index);
                Magic->Fire();
                Fired=Now;
                bShown = Magic->IsShowing();
                bImpact = false;
                Stage = 4;
                return false;
            }
            bShown |= Magic->IsShowing();
            if ((Index==2 || Index==5) && LastShot!=Index && Now-Fired>.065 && !Magic->IsImpact())
            {
                Shot(Index==2 ? TEXT("HighlandShadowFlight.png") : TEXT("HighlandSoulFlight.png"));
                LastShot=Index;
            }
            if (Index==0 && !FlightShot && Now-Fired>.055 && !Magic->IsImpact())
            {
                Shot(TEXT("HighlandVoidFlight.png"));
                FlightShot=true;
            }
            if (Magic->IsImpact() && !bImpact)
            {
                bImpact = true;
                if (Index == 1) Shot(TEXT("HighlandMagicImpact.png"));
            }
            if (Magic->IsShowing() || Magic->IsImpact()) return false;
            TestTrue(FString::Printf(TEXT("School %d displayed"), Index), bShown);
            if (Index==4)
            {
                TestTrue(TEXT("Raised a servant"),Magic->HasServant());
                Shot(TEXT("HighlandRaised.png"));
            }
            TestEqual(FString::Printf(TEXT("School %d contact phase"), Index), bImpact, Index < 6);
            Magic->Step(1);
            if (++Index == 13)
            {
                TestEqual(TEXT("Forward wrap"), Magic->GetIndex(), 0);
                TestTrue(TEXT("Observed Void in flight"),FlightShot);
                TestTrue(TEXT("Servant persists when changing schools"),Magic->HasServant());
                auto* Rig=Pawn->FindComponentByClass<UHighlandWalkerBody>();
                if (!TestNotNull(TEXT("Articulated torso"),Rig) ||
                    !TestEqual(TEXT("Eight limbs"),Rig->Parts.Num(),8)) return true;
                Before=Rig->Parts[3]->GetComponentLocation();
                Moving=Now;
                Stage=5;
                Shot(TEXT("WalkerClose.png"));
                return false;
            }
            Stage = 3;
            return false;
        }));
        return true;
    }
    AddError(TEXT("Open L_HighlandWalk_WP in standalone with -HighlandMagic"));
    return false;
}
#endif
