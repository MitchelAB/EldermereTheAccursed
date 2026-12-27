#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "NiagaraActor.h"
#include "NiagaraComponent.h"
#include "WarlockStoryBenchmarkBolt.h"
#include "WarlockStoryCharacter.h"

namespace
{
    class FVisualBenchmarkSample final : public IAutomationLatentCommand
    {
    public:
        FVisualBenchmarkSample(FAutomationTestBase& InTest, AWarlockStoryCharacter& InPawn, FString InFilename)
            : Test(InTest), Pawn(&InPawn), Filename(MoveTemp(InFilename)), Warmup(FPlatformTime::Seconds() + 2.0) {}

        bool Update() override
        {
            if (!Pawn.IsValid() || !GEngine->GameViewport || !GEngine->GameViewport->Viewport)
            {
                Test.AddError(TEXT("The visual benchmark did not retain an active first-person viewport."));
                return true;
            }
            const double Now = FPlatformTime::Seconds();
            if (Now < Warmup)
            {
                return false;
            }
            if (Previous > 0.0)
            {
                FrameTimes.Add((Now - Previous) * 1000.0);
            }
            Previous = Now;

            if (!bCaptured)
            {
                TActorIterator<AWarlockStoryBenchmarkBolt> Bolt(Pawn->GetWorld());
                const UNiagaraComponent* Trail = Bolt ? Bolt->FindComponentByClass<UNiagaraComponent>() : nullptr;
                if (!Trail || Trail->IsVisible())
                {
                    FScreenshotRequest::RequestScreenshot(Filename, false, false);
                    bCaptured = true;
                }
            }
            if (Now < Warmup + 5.0)
            {
                return false;
            }
            Test.TestTrue(TEXT("The first-person screenshot was saved"), FPaths::FileExists(Filename));
            if (!FrameTimes.IsEmpty())
            {
                FrameTimes.Sort();
                double Total = 0.0;
                for (const double FrameMs : FrameTimes)
                {
                    Total += FrameMs;
                }
                Test.AddInfo(FString::Printf(TEXT("Viewport %s. %d frames, mean %.2f ms, p95 %.2f ms."),
                    *GEngine->GameViewport->Viewport->GetSizeXY().ToString(), FrameTimes.Num(),
                    Total / FrameTimes.Num(), FrameTimes[FMath::FloorToInt((FrameTimes.Num() - 1) * 0.95)]));
            }
            return true;
        }

    private:
        FAutomationTestBase& Test;
        TWeakObjectPtr<AWarlockStoryCharacter> Pawn;
        FString Filename;
        double Warmup;
        double Previous = 0.0;
        TArray<double> FrameTimes;
        bool bCaptured = false;
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockStoryVisualBenchmarkTest, "WarlockStory.VisualBenchmark.FirstPerson",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockStoryVisualBenchmarkTest::RunTest(const FString& Parameters)
{
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (Context.WorldType != EWorldType::Game || !World || World->GetNetMode() != NM_Standalone)
        {
            continue;
        }
        const bool bBenchmark = World->GetMapName() == TEXT("L_VisualBenchmark");
        if (!bBenchmark && World->GetMapName() != TEXT("L_ArcaneTestingGrounds"))
        {
            continue;
        }
        auto* Player = World->GetFirstPlayerController();
        auto* Pawn = Player ? Cast<AWarlockStoryCharacter>(Player->GetPawn()) : nullptr;
        if (!TestNotNull(TEXT("The player uses the normal first-person character"), Pawn))
        {
            return false;
        }
        if (bBenchmark)
        {
            int32 RunningEmitters = 0;
            for (const ANiagaraActor* Niagara : TActorRange<ANiagaraActor>(World))
            {
                RunningEmitters += Niagara->GetNiagaraComponent() && Niagara->GetNiagaraComponent()->IsActive();
            }
            TestEqual(TEXT("Both stationed benchmark Niagara samples run"), RunningEmitters, 2);
            TestTrue(TEXT("A moving cosmetic Void Bolt sample exists"), !!TActorIterator<AWarlockStoryBenchmarkBolt>(World));
        }
        const FString Filename = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Artifacts")
            / (bBenchmark ? TEXT("VisualBenchmarkAfter.png") : TEXT("VisualBenchmarkBefore.png")));
        ADD_LATENT_AUTOMATION_COMMAND(FVisualBenchmarkSample(*this, *Pawn, Filename));
        return true;
    }
    AddError(TEXT("Launch Arcane Testing Grounds or the visual benchmark in standalone."));
    return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSchoolReviewTest, "WarlockStory.VisualBenchmark.Schools",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FSchoolReviewTest::RunTest(const FString& Parameters)
{
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        UWorld* World = Context.World();
        if (!World || Context.WorldType != EWorldType::Game || World->GetMapName() != TEXT("L_VisualBenchmark")) continue;
        TActorIterator<AWarlockStoryBenchmarkBolt> It(World);
        if (!It || !It->IsReviewing()) break;
        TWeakObjectPtr<AWarlockStoryBenchmarkBolt> Study(*It);
        if (FParse::Param(FCommandLine::Get(), TEXT("WarlockContactPhases")))
        {
            const FString Folder = FPaths::ConvertRelativePathToFull(
                FPaths::ProjectSavedDir() / TEXT("Artifacts/ContactPhases"));
            if (!IFileManager::Get().MakeDirectory(*Folder, true))
            {
                AddError(TEXT("Could not create the contact capture directory."));
                return false;
            }
            ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Study, Folder,
                Index = AWarlockStoryBenchmarkBolt::SampleCount - 6, Phase = 0,
                Next = 0.0, Pending = FString(), Deadline = FPlatformTime::Seconds() + 60.]() mutable
            {
                if (!Study.IsValid() || FPlatformTime::Seconds() > Deadline)
                {
                    AddError(FString::Printf(TEXT("Contact capture interrupted at sample %d, frame %d."), Index, Phase));
                    return true;
                }
                if (FScreenshotRequest::IsScreenshotRequested()) return false;
                if (!Pending.IsEmpty())
                {
                    if (IFileManager::Get().FileSize(*Pending) <= 0) return false;
                    Pending.Reset();
                }
                if (Index == AWarlockStoryBenchmarkBolt::SampleCount) return true;
                const double Now = Study->GetWorld()->GetTimeSeconds();
                if (Now < Next) return false;
                if (Phase == 0)
                {
                    if (!Study->SelectSample(Index) || !Study->SampleName().EndsWith(TEXT("Impact")))
                    {
                        AddError(FString::Printf(TEXT("Missing contact sample %d"), Index));
                        return true;
                    }
                    Next = Now + .7;
                    Phase = 1;
                    return false;
                }
                Pending = Folder / FString::Printf(TEXT("Study_%s_%02d.png"), *Study->SampleName(), Phase);
                AddInfo(FString::Printf(TEXT("%s phase %d at %.3f s"), *Study->SampleName(), Phase, Now));
                FScreenshotRequest::RequestScreenshot(Pending, false, false);
                Next = Now + .12;
                if (++Phase > 4)
                {
                    Phase = 0;
                    ++Index;
                }
                return false;
            }));
            return true;
        }
        ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Study, Index = 0, Next = 0.0]() mutable
        {
            if (!Study.IsValid()) { AddError(TEXT("School review vanished")); return true; }
            if (FPlatformTime::Seconds() < Next) return false;
            if (Next > 0.)
            {
                const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
                    / TEXT("Artifacts") / (TEXT("Study_") + Study->SampleName() + TEXT(".png")));
                FScreenshotRequest::RequestScreenshot(Path, false, false);
                Next = 0.;
                ++Index;
                return false;
            }
            if (Index == AWarlockStoryBenchmarkBolt::SampleCount) return true;
            if (!Study->SelectSample(Index))
            {
                AddError(FString::Printf(TEXT("Missing school sample %d"), Index));
                return true;
            }
            Next = FPlatformTime::Seconds() + .7;
            return false;
        }));
        return true;
    }
    AddError(TEXT("Launch L_VisualBenchmark with -WarlockSchoolReview"));
    return false;
}

#endif
