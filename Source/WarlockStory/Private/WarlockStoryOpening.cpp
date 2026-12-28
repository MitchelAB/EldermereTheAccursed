#include "WarlockStoryOpening.h"

#include "VillageRoute.h"
#include "WarlockStoryCampaignSave.h"
#include "WarlockStoryCampaignStore.h"
#include "Camera/CameraActor.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/GameViewportClient.h"
#include "Misc/Paths.h"
#endif
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "WarlockStoryOpeningWidget.h"

AWarlockStoryOpeningGameMode::AWarlockStoryOpeningGameMode()
{
    PlayerControllerClass = AWarlockStoryOpeningController::StaticClass();
    DefaultPawnClass = nullptr;
    HUDClass = nullptr;
}

void AWarlockStoryOpeningGameMode::PreLogin(const FString& Options, const FString& Address,
    const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
    Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
    if (GetNetMode() != NM_Standalone)
    {
        ErrorMessage = TEXT("The campaign opening is a single-player level.");
    }
}

AWarlockStoryOpeningController::AWarlockStoryOpeningController()
{
    bAutoManageActiveCameraTarget = false;
}

void AWarlockStoryOpeningController::ReceivedPlayer()
{
    Super::ReceivedPlayer();
    if (GetNetMode() != NM_Standalone || !IsLocalController() || IsValid(OpeningWidget))
    {
        return;
    }
    for (TActorIterator<ACameraActor> Camera(GetWorld()); Camera; ++Camera)
    {
        if (Camera->ActorHasTag(TEXT("OpeningCamera")))
        {
            CinematicCamera = *Camera;
            SetViewTarget(CinematicCamera);
            break;
        }
    }
    for (TActorIterator<ADirectionalLight> Light(GetWorld()); Light; ++Light)
    {
        if (Light->ActorHasTag(TEXT("OpeningKey")))
        {
            KeyLight = *Light;
            break;
        }
    }
    TArray<AActor*> Eclipse;
    UGameplayStatics::GetAllActorsWithTag(this, TEXT("OpeningEclipse"), Eclipse);
    for (AActor* Actor : Eclipse)
    {
        if (Actor->ActorHasTag(TEXT("OpeningOccluder")))
        {
            BlackSun = Actor;
        }
        else
        {
            SunHalo = Actor;
        }
    }
    OpeningWidget = CreateWidget<UWarlockStoryOpeningWidget>(this, UWarlockStoryOpeningWidget::StaticClass());
    if (OpeningWidget)
    {
        OpeningWidget->SetIsFocusable(true);
        OpeningWidget->AddToPlayerScreen(100);
        FInputModeUIOnly InputMode;
        InputMode.SetWidgetToFocus(OpeningWidget->TakeWidget());
        SetInputMode(InputMode);
        bShowMouseCursor = true;
        ShowCinematicShot(1, 0.42f);
        OpeningWidget->ShowTitle(true);
        OpeningWidget->StartAtmosphere();
        // Only a new character carries this option. Resolve the destination
        // from the saved profession, never from a map supplied in travel options.
        const FString Slot = GetWorld()->URL.GetOption(TEXT("PrologueSlot="), TEXT(""));
        UWarlockStoryCampaignSave* Record = nullptr;
        int32 Index = INDEX_NONE;
        if (!Slot.IsEmpty() && LexTryParseString(Index, *Slot) && Index >= 0
            && Index < UWarlockStoryCampaignSave::SlotCount
            && WarlockStoryCampaignStore::Read(Index, Record)==EWarlockStoryCampaignSlot::Ready && Record)
        {
            for (const auto& Route : FVillageRoute::All())
            {
                if (!Record->StoryGates.Contains(Route.Gate())) continue;
                PrologueSlot = Index;
                VillageMap = Route.Map();
                RestartCinematic();
                break;
            }
        }
    }
}

void AWarlockStoryOpeningController::ContinueStory()
{
    if (PrologueSlot != INDEX_NONE)
    {
        UGameplayStatics::OpenLevel(this, FName(*VillageMap), true,
            FString::Printf(TEXT("DungeonRehearsalSlot=%d"), PrologueSlot));
        return;
    }
    UGameplayStatics::OpenLevel(this, TEXT("/Game/WarlockStory/Maps/L_CampaignSetup"));
}

void AWarlockStoryOpeningController::RestartCinematic()
{
    bAtTitle = false;
    OpeningWidget->ShowTitle(false);
    Elapsed = 0.0f;
    ActiveBeat = INDEX_NONE;
    ShowCinematicShot(0, 0.0f);
}

void AWarlockStoryOpeningController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (!OpeningWidget || !OpeningWidget->GetIsEnabled())
    {
        return;
    }
    if (bAtTitle)
    {
        const float Time = GetWorld()->GetTimeSeconds();
        if (CinematicCamera)
        {
            const FVector Eye(-600.0 + 9.0 * FMath::Sin(Time * 0.13), 0, 172.0 + 1.5 * FMath::Cos(Time * 0.21));
            CinematicCamera->GetCameraComponent()->SetFieldOfView(63.0f);
            CinematicCamera->SetActorLocationAndRotation(Eye, (FVector(6000, 0, 655) - Eye).Rotation());
        }
        OpeningWidget->UpdateAtmosphere(Time);
        return;
    }
    constexpr float ShotDuration = 7.0f;
#if WITH_DEV_AUTOMATION_TESTS
    // Offline review frames. Keep the camera and caption clock locked to 24 fps.
    static const bool bCapture = FParse::Param(FCommandLine::Get(), TEXT("WarlockCinematicCapture"));
    if (bCapture)
    {
        const int32 Frame = FMath::CeilToInt(Elapsed * 24.0f);
        if (Frame < 504)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
                / TEXT("CinemaFrames") / FString::Printf(TEXT("Dawn%04d.png"), Frame)), true, false);
        }
        Elapsed = (Frame + 0.5f) / 24.0f;
    }
    else
#endif
    {
        Elapsed += DeltaSeconds;
    }
    if (Elapsed >= ShotDuration * 3)
    {
        OpeningWidget->EnterCampaign();
        return;
    }
    const int32 Beat = FMath::Min(FMath::FloorToInt(Elapsed / ShotDuration), 2);
    const float LocalTime = Elapsed - Beat * ShotDuration;
    ShowCinematicShot(Beat, LocalTime / ShotDuration);
    OpeningWidget->FadeCaption(FMath::SmoothStep(0.0f, 0.65f, FMath::Min(LocalTime, ShotDuration - LocalTime)));
}

void AWarlockStoryOpeningController::ShowCinematicShot(int32 Beat, float Alpha)
{
    struct FShot
    {
        FVector Start;
        FVector End;
        FVector Focus;
        float FieldOfView;
        float KeyIntensity;
        FColor KeyColor;
    };
    const FShot Shots[] = {
        {{-940, -125, 100}, {-460, -20, 172}, {2200, 40, 400}, 61.0f, 0.65f, FColor(164, 182, 220)},
        {{-500, 44, 352}, {-140, 0, 485}, {6090, 0, 1610}, 46.0f, 1.65f, FColor(255, 165, 118)},
        {{-240, -85, 625}, {-815, 160, 1130}, {3050, -110, 595}, 64.0f, 6.1f, FColor(255, 230, 198)},
    };
    if (!CinematicCamera || !ensure(Beat >= 0 && Beat < UE_ARRAY_COUNT(Shots)))
    {
        return;
    }
    if (GetViewTarget() != CinematicCamera)
    {
        SetViewTarget(CinematicCamera);
    }
    const FShot& Shot = Shots[Beat];
    const float Travel = FMath::SmoothStep(0.0f, 1.0f, Alpha);
    const FVector Position = FMath::Lerp(Shot.Start, Shot.End, Travel)
        + FVector(0, Beat == 2 ? -70 : 26, 12) * FMath::Sin(PI * Travel);
    CinematicCamera->SetActorLocationAndRotation(Position, (Shot.Focus - Position).Rotation());
    if (Beat != ActiveBeat)
    {
        CinematicCamera->GetCameraComponent()->NotifyCameraCut();
        if (OpeningWidget)
        {
            if (!bAtTitle) OpeningWidget->SetCaptionBeat(Beat);
        }
        CinematicCamera->GetCameraComponent()->SetFieldOfView(Shot.FieldOfView);
        if (KeyLight)
        {
            KeyLight->GetLightComponent()->SetIntensity(Shot.KeyIntensity);
            KeyLight->GetLightComponent()->SetLightColor(FLinearColor(Shot.KeyColor));
        }
        if (BlackSun)
        {
            BlackSun->SetActorHiddenInGame(Beat != 1);
        }
        if (SunHalo)
        {
            SunHalo->SetActorHiddenInGame(Beat != 1);
        }
        ActiveBeat = Beat;
    }
}
