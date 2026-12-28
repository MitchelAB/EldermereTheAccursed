#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Vellum.generated.h"

class AGroundsPC;
class AWalker;
class UDemoJourney;

enum class EPageAction : uint8
{
    None, Key, Slot, Ability, Bind, Option, Character, Cloth, Difficulty, Continue, Manual, Begin, Settings, Close, Hud, Waypoint
};

struct FPageTarget
{
    FBox2D Bounds;
    EPageAction Action;
    int Index;
    FKey Key;
};

// Native UMG base. One design grid drives painting, mouse input and controller tests.
UCLASS(Blueprintable)
class UVellum : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="Appearance")
    FLinearColor Brass=FLinearColor::FromSRGBColor(FColor(224,184,111));
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="Appearance")
    FLinearColor Ivory=FLinearColor::FromSRGBColor(FColor(247,234,209));
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category="Appearance")
    float SubtitleSize=18;
    virtual void NativeOnInitialized() override;
    virtual int32 NativePaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
    bool Click(AGroundsPC& PC,AWalker& Hero,FVector2D Pixel);
    bool Covers(FVector2D Pixel) const;
    bool Keyboard(AGroundsPC& PC,AWalker& Hero,FKey Key);
    static float Scale(FVector2D Size){return FMath::Min(Size.X/1280.,Size.Y/900.);}
    mutable TArray<FPageTarget> Targets;
    mutable FVector2D Screen=FVector2D::ZeroVector;
    mutable int LastPage=-1;
    mutable double Since=0;
    int Focus=0;
    TOptional<FVector2D> ReviewPointer;

    TMap<FName,FSlateBrush> Art;
private:
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> Images;
    const FPageTarget* FindTarget(FVector2D Pixel) const;
};
