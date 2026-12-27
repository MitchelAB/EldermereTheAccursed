#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "WarlockStoryCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHighlandWalkTest, "WarlockStory.Terrain.HighlandWalk",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FHighlandWalkTest::RunTest(const FString& Parameters)
{
    for (auto& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (Context.WorldType != EWorldType::Game || !World || World->GetMapName() != TEXT("L_HighlandWalk")) continue;
        auto* Player = World->GetFirstPlayerController();
        auto* Pawn = Player ? Cast<AWarlockStoryCharacter>(Player->GetPawn()) : nullptr;
        if (!TestNotNull(TEXT("First-person pawn spawned"), Pawn)) return false;
        const auto Road = [](double X)
        {
            const double T = X + 112.;
            return 10.*FMath::Sin(.052*T) - 4.*FMath::Sin(.114*T);
        };
        int32 Clear = 0;
        double MaxDeviation = 0.;
        for (int32 X = -112; X <= 112; ++X)
        {
            const double T = X+112.;
            const double Z = 3.3*FMath::Cos(.041*T)-3.3+.048*T+1.1*FMath::Sin(.092*T);
            const FVector At(X*100., Road(X)*100., Z*100.);
            FHitResult Ground;
            if (World->LineTraceSingleByChannel(Ground, At+FVector(0,0,400), At-FVector(0,0,400),
                ECC_Visibility, FCollisionQueryParams(NAME_None, false, Pawn)))
            {
                MaxDeviation = FMath::Max(MaxDeviation,FMath::Abs(At.Z-Ground.ImpactPoint.Z));
                if (Ground.ImpactNormal.Z > .72 && FMath::Abs(At.Z-Ground.ImpactPoint.Z) < 14.) ++Clear;
            }
        }
        AddInfo(FString::Printf(TEXT("Road samples %d / 225. Maximum height deviation %.2f cm."),Clear, MaxDeviation));
        TestEqual(TEXT("Continuous walkable sample surface along the road"),Clear,225);
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this, Frames = TArray<double>(),
            Begin = FPlatformTime::Seconds(), Last = 0., Stage = 0]() mutable
        {
            if (!IsValid(Pawn) || !IsValid(Player)) { AddError(TEXT("Lost player")); return true; }
            const double Now = FPlatformTime::Seconds();
            if (Now < Begin + 2.) return false;
            const FVector Loc = Pawn->GetActorLocation();
            if (Loc.Z < -1400 || Now > Begin + 100.) { AddError(TEXT("Left terrain or timed out")); return true; }
            if (Last) Frames.Add((Now-Last)*1000.);
            Last = Now;
            auto Shot = [](const TCHAR* Filename)
            {
                if (FParse::Param(FCommandLine::Get(), TEXT("HighlandNoCapture"))) return;
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
                    / TEXT("Artifacts") / Filename),false,false);
            };
            if (Stage==0)
            {
                TestTrue(TEXT("Starts on ground"),Pawn->GetCharacterMovement()->IsMovingOnGround());
                Shot(TEXT("HighlandArrival.png"));
                Stage=1;
            }
            const double X = Loc.X / 100.;
            if (X >= -96. && Stage==1) { Shot(TEXT("HighlandPass.png")); Stage=2; }
            if (X >= -78. && Stage==2) { Shot(TEXT("HighlandVista.png")); Stage=3; }
            if (X >= -36. && Stage==3) { Shot(TEXT("HighlandRidge.png")); Stage=4; }
            if (X >= 23. && Stage==4) { Shot(TEXT("HighlandFort.png")); Stage=5; }
            if (X >= 81. && Stage==5) { Shot(TEXT("HighlandAscent.png")); Stage=6; }
            if (X >= 112.)
            {
                Shot(TEXT("HighlandEnd.png"));
                TestTrue(TEXT("Crossed 224 m span on foot"),Pawn->GetCharacterMovement()->IsMovingOnGround());
                if (Frames.Num()>1)
                {
                    Frames.Sort();
                    const auto P = [&](double Percent){ return Frames[int32((Frames.Num()-1)*Percent)]; };
                    AddInfo(FString::Printf(TEXT("Walk samples %d. p50 %.2f p95 %.2f p99 %.2f peak %.2f ms"),
                        Frames.Num(),P(.5),P(.95),P(.99),Frames.Last()));
                }
                return true;
            }
            const FVector Step(200., Road(X+2.)*100.-Loc.Y,0.);
            Pawn->AddMovementInput(Step.GetSafeNormal(),1.f);
            Player->SetControlRotation(FRotator(3.,FMath::Clamp(Step.Rotation().Yaw*.45,-19.,19.),0.));
            return false;
        }));
        return true;
    }
    AddError(TEXT("Open L_HighlandWalk in standalone"));
    return false;
}
#endif
