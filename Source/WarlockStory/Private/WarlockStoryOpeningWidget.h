#pragma once

#include "Blueprint/UserWidget.h"
#include "WarlockStoryOpeningWidget.generated.h"

class UTextBlock;
class UImage;
class UPointLightComponent;
class UAudioComponent;

UCLASS()
class UWarlockStoryOpeningWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void StartAtmosphere();
    void UpdateAtmosphere(float Seconds);
    void ShowTitle(bool bShow);
    void FadeCaption(float Opacity);
    UFUNCTION()
    void VisitArena();
    UFUNCTION()
    void QuitDemo();
    UFUNCTION()
    void Options();
    void SetCaptionBeat(int32 Beat);

    UFUNCTION()
    void EnterCampaign();

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> Caption;

    UPROPERTY(Transient)
    TObjectPtr<UWidget> TitleLayer;
    UPROPERTY(Transient)
    TObjectPtr<UWidget> StoryLayer;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UImage>> Flames;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UImage>> Mists;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UImage>> Embers;
    UPROPERTY(Transient)
    TArray<TObjectPtr<AActor>> Braziers;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UPointLightComponent>> FireLights;
    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> Vigil;
    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> Narration;
    bool bTitle = true;
    bool bTravelRequested = false;
};
