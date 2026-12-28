#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "WarlockStoryCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTarnBankWalk, "WarlockStory.Terrain.TarnBank",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FTarnBankWalk::RunTest(const FString&)
{
    for (const auto& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (!World || Context.WorldType != EWorldType::Game || World->GetNetMode()!=NM_Standalone
            || !World->GetMapName().StartsWith(TEXT("L_Tarn"))) continue;
        auto* PC = World->GetFirstPlayerController();
        auto* Pawn = PC ? Cast<AWarlockStoryCharacter>(PC->GetPawn()) : nullptr;
        if (!TestNotNull(TEXT("Tarn character"), Pawn)) return false;
        const double Start = World->GetTimeSeconds();
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this, Stage=0, Route=0, Next=0., Report=0., Epoch=Start]() mutable
        {
            if (!IsValid(Pawn) || !IsValid(PC)) { AddError(TEXT("Lost player")); return true; }
            const double T = World->GetTimeSeconds()-Epoch;
            const double X=Route==0 ? 24200. : Route==1 ? 21000. : 27000.;
            const double Road=Route==0 ? -470. : Route==1 ? -530. : 1020.;
            const double End=Route==0 ? 2120. : Route==1 ? 3330. : 3040.;
            auto* Motion = Pawn->GetCharacterMovement();
            if (!Stage)
            {
                if (T<1.) return false;
                Pawn->SetActorLocation(FVector(X,Road,Route==0 ? 430. : Route==1 ? 670. : 90.),false,nullptr,ETeleportType::TeleportPhysics);
                Motion->StopMovementImmediately();
                Stage=1;
                Next=T+2.;
                return false;
            }
            const FVector P = Pawn->GetActorLocation();
            if (T>Report)
            {
                UE_LOG(LogTemp,Display,TEXT("Bank walk stage %d at %s"),Stage,*P.ToCompactString());
                Report=T+1.;
            }
            if (T>36. || (Stage!=8 && P.Z < -580.))
            {
                AddError(FString::Printf(TEXT("Bank walk failed stage %d at %s"),Stage,*P.ToCompactString()));
                return true;
            }
            if (T<Next) return false;
            auto Shot = [](const TCHAR* File)
            {
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Artifacts")/File),false,false);
            };
            if (Stage==1)
            {
                PC->SetControlRotation(FRotator(-19,90,0));
                Stage=2;
                Next=T+.5;
                return false;
            }
            if (Stage==2 && P.Y>Road+750.)
            {
                Shot(Route==0 ? TEXT("TarnDescent.png") : Route==1 ? TEXT("TarnWestPath.png") : TEXT("TarnEastPath.png"));
                Stage=3;
            }
            if (Stage==3 && P.Y>End)
            {
                Motion->StopMovementImmediately();
                PC->SetControlRotation(FRotator(-4,88,0));
                Stage=4;
                Next=T+.8;
                return false;
            }
            if (Stage==4)
            {
                TestTrue(TEXT("Dry walkable landing above lake"),Motion->IsMovingOnGround() && P.Z>-510 && P.Z<-370);
                Shot(Route==0 ? TEXT("TarnLanding.png") : Route==1 ? TEXT("TarnWestStrand.png") : TEXT("TarnEastStrand.png"));
                Stage=5;
                Next=T+.4;
                return false;
            }
            if (Stage==5)
            {
                PC->SetControlRotation(FRotator(15,-90,0));
                Stage=6;
                Next=T+.65;
                return false;
            }
            if (Stage==6)
            {
                if (Route==0) Shot(TEXT("TarnAscent.png"));
                Stage=7;
            }
            if (Stage==7 && P.Y<Road+140.)
            {
                TestTrue(TEXT("Returned to the trail on foot"), Motion->IsMovingOnGround() && P.Z>(Route==0 ? 300. : Route==1 ? 480. : -40.));
                AddInfo(FString::Printf(TEXT("Route %d down and back in %.2f seconds including settling"),Route,T));
                if (++Route<3)
                {
                    Epoch=World->GetTimeSeconds();
                    Stage=0;
                    Report=0.;
                    Motion->StopMovementImmediately();
                    return false;
                }
                // Probe a fall separately after all continuous walks have completed.
                Pawn->SetActorLocation(FVector(27000,4100,-580),false,nullptr,ETeleportType::TeleportPhysics);
                Motion->StopMovementImmediately();
                Stage=8;
                Next=T+1.;
                return false;
            }
            if (Stage==8)
            {
                TestTrue(TEXT("Submersion restores the dry road"),Motion->IsMovingOnGround() && P.Z>-60 && P.Y<1400.);

                return true;
            }
            Pawn->AddMovementInput(FVector(FMath::Clamp((X-P.X)/120.,-.5,.5),Stage==7 ? -1.:1.,0.).GetSafeNormal());
            return false;
        }));
        return true;
    }
    AddError(TEXT("Launch the standalone Tarn map"));
    return false;
}
#endif
