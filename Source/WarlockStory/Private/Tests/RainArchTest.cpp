#if WITH_DEV_AUTOMATION_TESTS
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HighlandMagicComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "TarnHands.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRainArchTest, "WarlockStory.VisualBenchmark.RainArch",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FRainArchTest::RunTest(const FString&)
{
    for (const auto& Context : GEngine->GetWorldContexts())
    {
        auto* World = Context.World();
        if (!World || Context.WorldType != EWorldType::Game || World->GetNetMode() != NM_Standalone
            || World->GetMapName() != TEXT("L_RainArch")) continue;
        auto* PC = World->GetFirstPlayerController();
        APawn* Pawn = PC ? PC->GetPawn() : nullptr;
        auto* Camera = Pawn ? Pawn->FindComponentByClass<UCameraComponent>() : nullptr;
        auto* View = Pawn ? Pawn->FindComponentByClass<UHighlandMagicComponent>() : nullptr;
        if (!TestNotNull(TEXT("First person camera"), Camera)
            || !TestNotNull(TEXT("Launch with -HighlandMagic"), View)) return false;
        auto* Hands = Pawn->FindComponentByClass<UTarnHandRig>();
        if (!TestNotNull(TEXT("Mounted first person hands"), Hands)) return false;
        if (!TestTrue(TEXT("Leather material loaded"), Hands->HasMarkedLeather())) return false;
        View->Step(-View->GetIndex());
        const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Artifacts/RainArch"));
        if (!TestTrue(TEXT("Capture directory"), IFileManager::Get().MakeDirectory(*Folder, true))) return false;
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, World, Pawn, PC, Hands, View, Folder,
            Stage = 0, Next = World->GetTimeSeconds() + 3., Deadline = FPlatformTime::Seconds() + 60.,
            Pending = FString(), Prior = FDateTime(), Previous = 0., Elapsed = 0., Frames = TArray<double>(),
            Cycle = 0, Charging = false]() mutable
        {
            const double Now = FPlatformTime::Seconds();
            if (Now > Deadline || !IsValid(Hands) || !IsValid(View) || !IsValid(PC)
                || !GEngine->GameViewport || !GEngine->GameViewport->Viewport)
            {
                AddError(FString::Printf(TEXT("RainArch interrupted at stage %d, pending %s"), Stage, *Pending));
                return true;
            }
            const double Time = World->GetTimeSeconds();
            if (Time < Next || FScreenshotRequest::IsScreenshotRequested()) return false;
            auto& Files = IFileManager::Get();
            if (!Pending.IsEmpty())
            {
                if (Files.FileSize(*Pending) <= 0 || Files.GetTimeStamp(*Pending) == Prior) return false;
                Pending.Reset();
            }
            auto Capture = [&](const TCHAR* Name)
            {
                Pending = Folder / (FString(Name) + TEXT(".png"));
                Prior = Files.GetTimeStamp(*Pending);
                FScreenshotRequest::RequestScreenshot(Pending, false, false);
            };
            switch (Stage)
            {
            case 0:
            {
                FVector Eye;
                FRotator Aim;
                PC->GetPlayerViewPoint(Eye, Aim);
                FHitResult Hit;
                const bool Blocked = World->LineTraceSingleByChannel(Hit, Eye, Eye + Aim.Vector()*3300.,
                    ECC_Visibility, FCollisionQueryParams(NAME_None, false, Pawn));
                AddInfo(FString::Printf(TEXT("RainArch camera %s, aim %s, contact %s"),
                    *Eye.ToString(), *Aim.ToString(), *Hit.ImpactPoint.ToString()));
                TestTrue(TEXT("Void cast meets stone in the benchmark"), Blocked && Hit.Distance > 350.f);
                Capture(TEXT("Idle"));
                Next = Time + .3;
                break;
            }
            case 1:
                View->Hold();
                Next = Time + .7;
                break;
            case 2:
                TestTrue(TEXT("Void gathered"), View->IsShowing() && !View->IsImpact());
                Capture(TEXT("Charge"));
                Next = Time + .3;
                break;
            case 3:
                View->Fire();
                Next = Time + .105;
                break;
            case 4:
                TestTrue(TEXT("Void in flight"), View->IsShowing() && !View->IsImpact());
                Capture(TEXT("Release"));
                break;
            case 5:
                if (!View->IsImpact()) return false;
                Next = Time + .16;
                break;
            case 6:
                TestTrue(TEXT("Void impact"), View->IsImpact() && View->IsShowing());
                Capture(TEXT("Impact"));
                Next = Time + .8;
                break;
            case 7:
                TestFalse(TEXT("Void faded"), View->IsShowing());
                Capture(TEXT("Aftermath"));
                Next = Time + 1.5;
                break;
            case 8:
                // Separate warmed sample. No readbacks or disk writes during measurement.
                if (Previous > 0.)
                {
                    Frames.Add((Now - Previous) * 1000.);
                    Elapsed += Now - Previous;
                }
                Previous = Now;
                if (Elapsed >= 6.)
                {
                    Frames.Sort();
                    AddInfo(FString::Printf(TEXT("RainArch warmed cast loop %s, %d frames, %.2f FPS, mean %.2f ms, p95 %.2f ms"),
                        *GEngine->GameViewport->Viewport->GetSizeXY().ToString(), Frames.Num(), Frames.Num()/Elapsed,
                        Elapsed*1000./Frames.Num(), Frames[FMath::CeilToInt(Frames.Num()*.95)-1]));
                    // At jumping height the four sides should still stop a pawn.
                    for (const FVector Direction : {FVector::ForwardVector, -FVector::ForwardVector,
                        FVector::RightVector, -FVector::RightVector})
                    {
                        const FVector Centre(505.,0.,480.);
                        FHitResult Border;
                        const bool bHit=World->LineTraceSingleByChannel(Border,Centre,Centre+Direction*1800.,
                            ECC_Pawn,FCollisionQueryParams(NAME_None,false,Pawn));
                        TestTrue(TEXT("Water perimeter blocks player above the paving"),
                            bHit && FMath::IsNearlyEqual(Border.Distance, Direction.X==0. ? 480.f : 1175.f, 2.f));
                    }
                    PC->SetControlRotation(FRotator(-6,180,0));
                    Next=Time+1.;
                    ++Stage;
                    return false;
                }
                if (!Charging && Elapsed >= Cycle * 2.)
                {
                    View->Hold();
                    Charging = true;
                }
                else if (Charging && Elapsed >= Cycle * 2. + .65)
                {
                    View->Fire();
                    Charging = false;
                    ++Cycle;
                }
                return false;
            case 9:
                Capture(TEXT("Shore"));
                break;
            default:
                return true;
            }
            ++Stage;
            return false;
        }));
        return true;
    }
    AddError(TEXT("Run L_RainArch in standalone with -HighlandMagic."));
    return false;
}
#endif
