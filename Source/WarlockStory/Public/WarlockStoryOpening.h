#pragma once

#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "WarlockStoryOpening.generated.h"

class UTexture2D;
class UWarlockStoryOpeningWidget;
class ACameraActor;
class ADirectionalLight;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryOpeningArt : public AActor
{
    GENERATED_BODY()

public:
    UPROPERTY(EditInstanceOnly, Category = "Opening")
    TObjectPtr<UTexture2D> Night;

    UPROPERTY(EditInstanceOnly, Category = "Opening")
    TObjectPtr<UTexture2D> Sunrise;

    UPROPERTY(EditInstanceOnly, Category = "Opening")
    TObjectPtr<UTexture2D> Daylight;
};

UCLASS()
class WARLOCKSTORY_API AWarlockStoryOpeningController : public APlayerController
{
    GENERATED_BODY()

public:
    AWarlockStoryOpeningController();
    void RestartCinematic();
    void ContinueStory();
    bool IsAtTitle() const { return bAtTitle; }

protected:
    virtual void ReceivedPlayer() override;
    virtual void PlayerTick(float DeltaSeconds) override;

private:
    void ShowCinematicShot(int32 Beat, float Alpha);

    UPROPERTY(Transient)
    TObjectPtr<UWarlockStoryOpeningWidget> OpeningWidget;

    UPROPERTY(Transient)
    TObjectPtr<ACameraActor> CinematicCamera;

    UPROPERTY(Transient)
    TObjectPtr<ADirectionalLight> KeyLight;

    UPROPERTY(Transient)
    TObjectPtr<AActor> BlackSun;

    UPROPERTY(Transient)
    TObjectPtr<AActor> SunHalo;

    int32 PrologueSlot = INDEX_NONE;
    FString VillageMap;
    bool bAtTitle = true;
    float Elapsed = 0.0f;
    int32 ActiveBeat = INDEX_NONE;
};

UCLASS()
class WARLOCKSTORY_API AWarlockStoryOpeningGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AWarlockStoryOpeningGameMode();
    virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId,
        FString& ErrorMessage) override;
};
