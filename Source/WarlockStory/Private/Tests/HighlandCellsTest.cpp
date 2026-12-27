#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Engine.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Engine/GameViewportClient.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHighlandCellsTest, "WarlockStory.Terrain.StreamedPass",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FHighlandCellsTest::RunTest(const FString&)
{
    for (const auto& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (Context.WorldType != EWorldType::Game || !World) continue;
        const bool Partition = World->GetMapName()==TEXT("L_HighlandWalk_WP");
        if (!Partition && World->GetMapName()!=TEXT("L_HighlandWalk")) continue;
        if (Partition && !TestTrue(TEXT("Partition world"),World->GetWorldPartition()!=nullptr)) return false;
        auto* PC = World->GetFirstPlayerController();
        auto* Pawn = PC ? Cast<AWarlockStoryCharacter>(PC->GetPawn()) : nullptr;
        if (!TestNotNull(TEXT("Highland player"), Pawn)) return false;
        auto* Move = CastChecked<UWarlockStoryMovementComponent>(Pawn->GetCharacterMovement());
        AStaticMeshActor* Basin = nullptr;
        for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
        {
            UStaticMesh* Mesh = It->GetStaticMeshComponent()->GetStaticMesh();
            if (Mesh && Mesh->GetName()==TEXT("SM_HighlandBasin")) Basin = *It;
        }
        if (!TestNotNull(TEXT("Original terrain"), Basin)) return false;
        TArray<ULevelStreamingDynamic*> Cells;
        for (int32 I=0; !Partition && I<4; ++I)
        {
            bool Ok=false;
            auto* Cell=ULevelStreamingDynamic::LoadLevelInstance(World,
                FString::Printf(TEXT("/Game/WarlockStory/Dev/Highland/L_HighlandCell%d"), I),
                FVector::ZeroVector, FRotator::ZeroRotator, Ok);
            if (!TestTrue(TEXT("Registered cell"), Ok && Cell)) return false;
            Cell->SetShouldBeLoaded(I==0);
            Cell->SetShouldBeVisible(I==0);
            Cells.Add(Cell);
        }
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this, Start=FPlatformTime::Seconds(),
            Last=0., Direction=1, Crossings=0, Previous=0, Frames=TArray<double>(), PeakMB=0.,
            MaxMs=0., WorstX=0., Slow=0, LastCount=-1]() mutable
        {
            const double Now=FPlatformTime::Seconds();
            auto Finish=[&]()
            {
                Move->SetSprintRequested(false);
                if (!Partition)
                {
                    Basin->SetActorHiddenInGame(false);
                    Basin->SetActorEnableCollision(true);
                }
                for (auto* Cell : Cells) Cell->SetIsRequestingUnloadAndRemoval(true);
                return true;
            };
            const FVector Pos=Pawn->GetActorLocation();
            const double X=Pos.X*.01;
            if (Now-Start>145 || Pos.Z < -1400.)
            {
                AddError(FString::Printf(TEXT("Timeout or fall at %.2f m"),X));
                return Finish();
            }
            if (!Last)
            {
                if ((!Partition && !Cells[0]->IsLevelVisible()) || !Move->IsMovingOnGround()) return false;
                if (!Partition)
                {
                    Basin->SetActorHiddenInGame(true);
                    Basin->SetActorEnableCollision(false);
                }
            }
            else
            {
                const double Ms=(Now-Last)*1000.;
                Frames.Add(Ms);
                if (Ms>MaxMs) { MaxMs=Ms; WorstX=X; }
                if (Ms>1000./60.) ++Slow;
                if (Ms>22.) UE_LOG(LogTemp, Display, TEXT("Pass interval %.2f ms at %.2f m direction %d"),Ms,X,Direction);
            }
            Last=Now;
            const int32 Current=FMath::Clamp(FMath::FloorToInt((X+160.)/80.),0,3);
            for (int32 I=0; I<Cells.Num(); ++I)
            {
                const bool Wanted=FMath::Abs(X-(-120.+80.*I)) < 65.;
                if (Cells[I]->ShouldBeLoaded()!=Wanted)
                {
                    Cells[I]->SetShouldBeLoaded(Wanted);
                    Cells[I]->SetShouldBeVisible(Wanted);
                }
            }
            if (Current!=Previous)
            {
                ++Crossings;
                Previous=Current;
                PeakMB=FMath::Max(PeakMB,FPlatformMemory::GetStats().UsedPhysical/1048576.);
                AddInfo(FString::Printf(TEXT("Entered strip %d at %.2f m"),Current,X));
            }
            auto Road=[](double At){return 10.*FMath::Sin(.052*(At+112.))-4.*FMath::Sin(.114*(At+112.));};
            if (Partition && LastCount!=Crossings)
            {
                LastCount=Crossings;
                int32 West=0, East=0;
                for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
                {
                    UStaticMesh* Asset=It->GetStaticMeshComponent()->GetStaticMesh();
                    if (!Asset || !Asset->GetName().StartsWith(TEXT("SM_WindOak"))) continue;
                    const double OakX=It->GetActorLocation().X;
                    West+=OakX < -9500.;
                    East+=OakX > 9500.;
                }
                AddInfo(FString::Printf(TEXT("At %.2f m west %d east %d oaks"),X,West,East));
                if (Crossings==0 || Crossings==6) TestTrue(TEXT("West grove dominant"), West>East);
                if (Crossings==3) TestTrue(TEXT("East grove dominant"), East>West);
                if (FParse::Param(FCommandLine::Get(),TEXT("PassPhotos")))
                    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() /
                        FString::Printf(TEXT("Artifacts/PassWP%d.png"),Crossings)),false,false);
            }
            // Verify collision ahead, even while the capsule still overlaps the previous strip.
            const double Ahead=X+Direction*1.5;
            // Start at capsule centre height, below the arch lintels.
            const FVector Probe(Ahead*100.,Road(Ahead)*100.,Pos.Z);
            FHitResult Hit;
            const int32 Expected=FMath::FloorToInt((Ahead+160.)/80.);
            if (!World->LineTraceSingleByChannel(Hit,Probe,Probe-FVector(0,0,500),
                ECC_Visibility,FCollisionQueryParams(NAME_None,false,Pawn)) || !Hit.GetActor() ||
                (Partition ? Hit.GetActor()!=Basin :
                    !Hit.GetActor()->ActorHasTag(FName(*FString::Printf(TEXT("HighlandCell%d"),Expected)))) ||
                !Move->IsMovingOnGround())
            {
                AddError(FString::Printf(TEXT("Road or player ground failure at %.3f m, ahead %s, grounded %d"),
                    X,*GetNameSafe(Hit.GetActor()),Move->IsMovingOnGround()));
                return Finish();
            }
            if (X*Direction>=112.)
            {
                if (!Partition) TestFalse(TEXT("Far end released"),Cells[Direction>0?0:3]->IsLevelLoaded());
                if (Direction<0)
                {
                    TestEqual(TEXT("Three joins each way"),Crossings,6);
                    AddInfo(FString::Printf(TEXT("Worst interval at %.2f m, %d over 60 Hz budget"),WorstX,Slow));
                    Frames.Sort();
                    AddInfo(FString::Printf(TEXT("%d intervals p50 %.2f p95 %.2f p99 %.2f max %.2f ms, largest crossing working set %.1f MiB"),
                        Frames.Num(),Frames[Frames.Num()/2],Frames[Frames.Num()*95/100],Frames[Frames.Num()*99/100],Frames.Last(),PeakMB));
                    return Finish();
                }
                Direction=-1;
            }
            FVector Step(200.*Direction,100.*Road(X+Direction*2.)-Pos.Y,0.);
            PC->SetControlRotation(Step.Rotation());
            Move->SetSprintRequested(true);
            Pawn->AddMovementInput(Step.GetSafeNormal());
            return false;
        }));
        return true;
    }
    AddError(TEXT("Open L_HighlandWalk in standalone"));
    return false;
}
#endif
