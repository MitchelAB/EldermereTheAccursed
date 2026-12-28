#pragma once

#include "Blueprint/UserWidget.h"
#include "WarlockStoryAudioOptions.generated.h"

class UAudioComponent;
class USlider;
class UTextBlock;

UCLASS()
class UWarlockStoryAudioOptions : public UUserWidget
{
    GENERATED_BODY()
public:
    static void Open(APlayerController* Player, UUserWidget* ReturnTo = nullptr, UAudioComponent* Music = nullptr, bool bPauseMenu = false);
    static float MusicGain();
    static float EffectsGain();
    static void PlayCue(UObject* Context, FName School);

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
    UFUNCTION()
    void Adjust(float Value);
    UFUNCTION()
    void ClosePanel();
    UFUNCTION()
    void Preview();
    UFUNCTION()
    void ResetLevels();

    UPROPERTY(Transient)
    TArray<TObjectPtr<USlider>> Controls;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UTextBlock>> Values;
    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> Previous;
    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> Theme;
    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> Sample;
    UFUNCTION()
    void ShowOptions();
    UFUNCTION()
    void ShowVideo();
    UFUNCTION()
    void ReturnToMainMenu();
    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> PauseStatus;
    bool bReturning = false;
    bool bPauseRoot = false;
    bool bPausedHere = false;
};
