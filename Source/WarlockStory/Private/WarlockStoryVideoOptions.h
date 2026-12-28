#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/ComboBoxString.h"
#include "Scalability.h"
#include "WarlockStoryVideoOptions.generated.h"

class UButton;
class USlider;
class UTextBlock;

UCLASS()
class UWarlockVideoChoice final : public UComboBoxString
{
    GENERATED_BODY()
public:
    UWarlockVideoChoice(const FObjectInitializer& Init);
};

UCLASS()
class UWarlockStoryVideoOptions final : public UUserWidget
{
    GENERATED_BODY()
public:
    static void Open(UUserWidget* ParentPanel);
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;
    virtual void NativeTick(const FGeometry& Geometry,float Delta) override;
    virtual void NativeDestruct() override;
private:
    UFUNCTION() void Apply();
    UFUNCTION() void Revert();
    UFUNCTION() void Back();
    UFUNCTION() void Recommended();
    UFUNCTION() void UpdateScale(float Value);
    UFUNCTION() void ModeChanged(FString Item,ESelectInfo::Type How);
    UFUNCTION() void PresetChanged(FString Item,ESelectInfo::Type How);
    UFUNCTION() void QualityChanged(FString Item,ESelectInfo::Type How);
    void Refresh();
    void ReadCurrent();
    void SetPreview(bool Active);
    void Restore();
    void FillResolutions(FIntPoint Wanted);
    void UpdateCountdown();

    UPROPERTY(Transient) TObjectPtr<UUserWidget> Previous;
    // The widget tree owns all controls below.
    UWarlockVideoChoice *Mode=nullptr,*Resolution=nullptr,*Limit=nullptr,*Sync=nullptr,*Preset=nullptr;
    TArray<UWarlockVideoChoice*> Groups;
    USlider* Scale=nullptr;
    UTextBlock *ScaleNumber=nullptr,*Estimate=nullptr,*Message=nullptr,*ApplyText=nullptr,*BackText=nullptr;
    UButton* RecommendButton=nullptr;
    TArray<FIntPoint> Sizes;
    TArray<float> Caps;
    FIntPoint OriginalSize,Desktop,LastSelectable;
    EWindowMode::Type OriginalMode=EWindowMode::Windowed;
    Scalability::FQualityLevels OriginalQuality;
    float OriginalLimit=0.f;
    bool bOriginalSync=false,bOriginalDynamic=false,bUpdating=false,bPreview=false;
    double Deadline=0.;
    int32 Countdown=-1,ListedMode=-1;
    bool bChangedDisplay=false;
};
