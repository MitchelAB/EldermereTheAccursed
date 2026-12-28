#if WITH_DEV_AUTOMATION_TESTS
#include "WarlockStoryVideoOptions.h"
#include "WarlockStoryAudioOptions.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "UnrealClient.h"

namespace VideoMenuTest
{
    template<class T> T* Find(UWorld* World)
    {
        TArray<UUserWidget*> Panels;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World,Panels,T::StaticClass());
        return Panels.Num()==1 ? Cast<T>(Panels[0]) : nullptr;
    }

    class FExercise final : public IAutomationLatentCommand
    {
        FAutomationTestBase& Test;
        TWeakObjectPtr<UWorld> WeakWorld;
        double Start=FPlatformTime::Seconds(),Next=Start+.7;
        int32 Stage=0;
        float Limit=0.f;
        FIntPoint StartSize=FIntPoint::ZeroValue;
    public:
        FExercise(FAutomationTestBase& T,UWorld* W):Test(T),WeakWorld(W){}
        bool Update() override
        {
            auto* World=WeakWorld.Get();
            const double Now=FPlatformTime::Seconds();
            if (!World || Now-Start>50.) { Test.AddError(TEXT("Menu test lost world or timed out")); return true; }
            if (Now<Next) return false;
            auto* S=UGameUserSettings::GetGameUserSettings();
            auto* Pause=Find<UWarlockStoryAudioOptions>(World);
            if (!Test.TestTrue(TEXT("Standalone remains paused"),Pause && UGameplayStatics::IsGamePaused(World))) return true;
            auto Press=[](UUserWidget* Panel,const TCHAR* Id)
            {
                auto* Button=CastChecked<UButton>(Panel->GetWidgetFromName(Id));
                Button->OnClicked.Broadcast();
            };
            auto Shot=[](const TCHAR* File)
            {
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
                    FPaths::ProjectSavedDir()/TEXT("Artifacts")/File),true,false);
            };
            Next=Now+.65;
            if (Stage==0)
            {
                Shot(TEXT("VideoPause.png"));
                ++Stage;
                return false;
            }
            if (Stage==1)
            {
                Press(Pause,TEXT("PauseVideo"));
                ++Stage;
                return false;
            }
            auto* Video=Find<UWarlockStoryVideoOptions>(World);
            if (!Test.TestNotNull(TEXT("Video panel"),Video)) return true;
            auto Choice=[Video](const TCHAR* Id){ return CastChecked<UComboBoxString>(Video->GetWidgetFromName(Id)); };
            auto* Scale=CastChecked<USlider>(Video->GetWidgetFromName(TEXT("RenderScale")));
            auto* View=World->GetGameViewport()->Viewport;
            switch (Stage)
            {
            case 2:
                StartSize=View->GetSizeXY();
                Limit=S->GetFrameRateLimit();
                if (FParse::Param(FCommandLine::Get(),TEXT("VerifyVideoReload")))
                {
                    Test.TestEqual(TEXT("Relaunch keeps frame cap"),Limit,60.f);
                    Test.TestEqual(TEXT("Relaunch keeps render scale"),S->ScalabilityQuality.ResolutionQuality,75.f);
                    Test.TestEqual(TEXT("Relaunch keeps ultrawide resolution"),StartSize,FIntPoint(3440,1440));
                }
                Choice(TEXT("DisplayMode"))->SetSelectedIndex(1);
                Test.TestFalse(TEXT("Borderless locks desktop"),Choice(TEXT("Resolution"))->GetIsEnabled());
                Choice(TEXT("DisplayMode"))->SetSelectedIndex(0);
                Choice(TEXT("QualityPreset"))->SetSelectedIndex(1);
                Test.TestEqual(TEXT("Preset updates group"),Choice(TEXT("Quality1"))->GetSelectedIndex(),1);
                Choice(TEXT("Quality1"))->SetSelectedIndex(2);
                Test.TestEqual(TEXT("Manual change sets custom"),Choice(TEXT("QualityPreset"))->GetSelectedIndex(),5);
                Press(Video,TEXT("Balanced"));
                Choice(TEXT("FrameLimit"))->SetSelectedOption(TEXT("60 FPS"));
                Test.TestEqual(TEXT("Balanced scale"),Scale->GetValue(),75.f);
                Test.TestEqual(TEXT("No early change"),S->GetFrameRateLimit(),Limit);
                break;
            case 3:
                Shot(TEXT("VideoGraphics.png"));
                break;
            case 4:
                Choice(TEXT("Resolution"))->SetSelectedOption(TEXT("1280 \u00d7 720"));
                Press(Video,TEXT("VideoApply"));
                Test.TestEqual(TEXT("Preview frame cap"),S->GetFrameRateLimit(),60.f);
                Test.TestEqual(TEXT("Preview scale"),S->ScalabilityQuality.ResolutionQuality,75.f);
                break;
            case 5:
                UE_LOG(LogTemp,Display,TEXT("Video preview actual viewport %s requested %s"),*View->GetSizeXY().ToString(),*S->GetScreenResolution().ToString());
                Test.TestEqual(TEXT("Actual preview viewport"),View->GetSizeXY(),FIntPoint(1280,720));
                Test.TestEqual(TEXT("Resolution requested"),S->GetScreenResolution(),FIntPoint(1280,720));
                Shot(TEXT("VideoConfirm.png"));
                break;
            case 6:
                Press(Video,TEXT("VideoBack"));
                Test.TestEqual(TEXT("Revert restores cap"),S->GetFrameRateLimit(),Limit);
                Test.TestEqual(TEXT("Restored original resolution"),S->GetScreenResolution(),StartSize);
                break;
            case 7:
                Test.TestEqual(TEXT("Viewport restored"),View->GetSizeXY(),StartSize);
                Press(Video,TEXT("Balanced"));
                Choice(TEXT("FrameLimit"))->SetSelectedOption(TEXT("45 FPS"));
                Press(Video,TEXT("VideoApply"));
                Next=Now+16.;
                break;
            case 8:
                Test.TestEqual(TEXT("Paused timeout restores cap"),S->GetFrameRateLimit(),Limit);
                Test.TestTrue(TEXT("Editing restored"),Scale->GetIsEnabled());
                Press(Video,TEXT("Balanced"));
                Choice(TEXT("FrameLimit"))->SetSelectedOption(TEXT("60 FPS"));
                Press(Video,TEXT("VideoApply"));
                break;
            case 9:
                Press(Video,TEXT("VideoApply"));
                Test.TestEqual(TEXT("Render scale applied to engine"),IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))->GetFloat(),75.f);
                Press(Video,TEXT("VideoBack"));
                Press(Pause,TEXT("PauseVideo"));
                break;
            case 10:
                Test.TestEqual(TEXT("Reopening keeps scale"),Scale->GetValue(),75.f);
                Choice(TEXT("FrameLimit"))->SetSelectedOption(TEXT("30 FPS"));
                Press(Video,TEXT("VideoBack"));
                Test.TestEqual(TEXT("Back discards changes"),S->GetFrameRateLimit(),60.f);
                Press(Pause,TEXT("ResumeGame"));
                Test.TestFalse(TEXT("Resumed"),UGameplayStatics::IsGamePaused(World));
                return true;
            }
            ++Stage;
            return false;
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWarlockVideoMenuTest,"WarlockStory.Pause.Video",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FWarlockVideoMenuTest::RunTest(const FString&)
{
    if (!TestTrue(TEXT("Disposable video settings required"),FPaths::GeneratedConfigDir().Contains(TEXT("VideoMenuTest"))))
        return false;
    for (const auto& Context:GEngine->GetWorldContexts())
    {
        auto* W=Context.World();
        if (!W || Context.WorldType!=EWorldType::Game || W->GetNetMode()!=NM_Standalone) continue;
        UWarlockStoryAudioOptions::Open(W->GetFirstPlayerController(),nullptr,nullptr,true);
        ADD_LATENT_AUTOMATION_COMMAND(VideoMenuTest::FExercise(*this,W));
        return true;
    }
    return false;
}
#endif
