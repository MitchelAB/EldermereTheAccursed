#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTarnWalkTest, "WarlockStory.Terrain.TarnWalk",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTarnWalkTest::RunTest(const FString&)
{
    for (const auto& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (!World || Context.WorldType != EWorldType::Game || World->GetNetMode() != NM_Standalone) continue;
        if (World->GetMapName() != TEXT("L_TarnWalk") && World->GetMapName() != TEXT("L_TarnWalk_WP")
            && World->GetMapName()!=TEXT("L_TarnCliffs_WP")) continue;
        auto* Player = World->GetFirstPlayerController();
        auto* Pawn = Player ? Cast<AWarlockStoryCharacter>(Player->GetPawn()) : nullptr;
        auto* Move = Pawn ? Cast<UWarlockStoryMovementComponent>(Pawn->GetCharacterMovement()) : nullptr;
        if (!TestNotNull(TEXT("First-person sprint movement"), Move)) return false;
        const auto Route = [](double X)
        {
            const double T = X + 112.;
            return 10. * FMath::Sin(.052 * T) - 4. * FMath::Sin(.114 * T);
        };
        // TarnProfile.height on the road, where both bank and basin blending are zero.
        const auto Grade = [](double X)
        {
            const double T = X + 112.;
            return 3.3 * FMath::Cos(.041 * T) - 3.3 + .048 * 224. + 1.1 * FMath::Sin(.092 * T)
                - 4.5 * FMath::SmoothStep(155., 219., X) + 7. * FMath::SmoothStep(270., 340., X);
        };
        const bool bCapture = !FParse::Param(FCommandLine::Get(), TEXT("HighlandNoCapture"));
        const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Artifacts"));
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this, Begin = FPlatformTime::Seconds(),
            Stage = 0, Sample = 147, Clear = 0, MaxError = 0., LakeTime=0.]() mutable
        {
            if (!IsValid(Pawn) || !IsValid(Player) || !IsValid(Move) || Player->GetPawn() != Pawn)
            {
                AddError(TEXT("The tarn traversal lost its player."));
                return true;
            }
            const double Elapsed = FPlatformTime::Seconds() - Begin;
            if (Elapsed < 2.) return false;
            const FVector Loc = Pawn->GetActorLocation();
            const double X = Loc.X / 100.;
            if (Elapsed > 100. || Loc.Z < Grade(X) * 100. - 200.)
            {
                Move->SetSprintRequested(false);
                AddError(FString::Printf(TEXT("Left the track or timed out at %.2f m"), X));
                return true;
            }

            // Sample only as we reach each metre, so unloaded partition cells are never probed.
            while (Sample <= 355 && Sample <= X + .1)
            {
                const FVector Center(Sample * 100., Route(Sample) * 100., Grade(Sample) * 100.);
                FHitResult Hit;
                if (World->LineTraceSingleByChannel(Hit, Center + FVector(0,0,400), Center - FVector(0,0,400),
                    ECC_Visibility, FCollisionQueryParams(NAME_None, false, Pawn)))
                {
                    const double Error = FMath::Abs(Hit.ImpactPoint.Z - Center.Z);
                    MaxError = FMath::Max(MaxError, Error);
                    if (Error < 14. && Hit.ImpactNormal.Z > .72) ++Clear;
                }
                ++Sample;
            }
            const TCHAR* Names[] = { TEXT("TarnArrival.png"), TEXT("TarnSlate.png"), TEXT("TarnLake.png"), TEXT("TarnSpires.png") };
            const double Marks[] = {146., 201., 257., 324.};
            if (Stage < 4 && X >= Marks[Stage] && (!bCapture || !FScreenshotRequest::IsScreenshotRequested()))
            {
                if (Stage == 0)
                {
                    TestTrue(TEXT("Starts grounded at the tarn ridge"), FMath::Abs(X - 147.) < 1. && Move->IsMovingOnGround());
                }
                if (bCapture) FScreenshotRequest::RequestScreenshot(Folder / Names[Stage], false, false);
                if (bCapture && Stage==2) LakeTime=Elapsed;
                ++Stage;
            }
            if (LakeTime>0.)
            {
                Move->StopMovementImmediately();
                if (Elapsed-LakeTime<1.3) return false;
                FScreenshotRequest::RequestScreenshot(Folder / TEXT("TarnCurrentA.png"),false,false);
                LakeTime=-Elapsed;
                return false;
            }
            if (LakeTime<0.)
            {
                if (Elapsed+LakeTime<1.5) return false;
                FScreenshotRequest::RequestScreenshot(Folder / TEXT("TarnCurrentB.png"),false,false);
                LakeTime=0.;
                return false;
            }
            if (X >= 355.)
            {
                Move->SetSprintRequested(false);
                TestTrue(TEXT("Finished the 208 m crossing on foot"), Move->IsMovingOnGround());
                TestEqual(TEXT("All metre samples have walkable road collision"), Clear, 209);
                TestEqual(TEXT("Passed all four viewpoints"), Stage, 4);
                AddInfo(FString::Printf(TEXT("Tarn crossing %.2f s, maximum grade error %.2f cm."), Elapsed - 2., MaxError));
                if (bCapture)
                {
                    for (const TCHAR* Name : Names) TestTrue(Name, FPaths::FileExists(Folder / Name));
                }
                return true;
            }
            const FVector Step(200., Route(X + 2.) * 100. - Loc.Y, 0.);
            const double Slate = 1. - FMath::SmoothStep(2.,12.,FMath::Abs(X - 201.));
            const double Lake = 1. - FMath::SmoothStep(5., 22., FMath::Abs(X - 257.));
            const double Spires = 1. - FMath::SmoothStep(5., 19., FMath::Abs(X - 324.));
            const double Yaw = FMath::Lerp(FMath::Lerp(Step.Rotation().Yaw * .55, 102., Lake), 34., Spires);
            Player->SetControlRotation(FRotator(2. - 7. * Lake + 9. * Spires - 11. * Slate, FMath::Lerp(Yaw,72.,Slate), 0.));
            Move->SetSprintRequested(true);
            Pawn->AddMovementInput(Step.GetSafeNormal());
            return false;
        }));
        return true;
    }
    AddError(TEXT("Launch L_TarnWalk or L_TarnWalk_WP in standalone."));
    return false;
}
#endif
