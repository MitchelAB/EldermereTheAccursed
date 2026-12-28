#pragma once

#include "GameFramework/HUD.h"
#include "InputCoreTypes.h"
#include "WarlockStoryHUD.generated.h"

class UInputComponent;
class UWarlockStorySpellcastingComponent;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
    void OpenSpellLoadout();
    bool IsSpellLoadoutOpen() const { return LoadoutInput != nullptr; }

protected:
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    void CloseSpellLoadout();
    void HandleLoadoutKey(FKey Key);
    void SelectEquippedSpell(const UWarlockStorySpellcastingComponent& Spells);
    void DrawSpellLoadout(const UWarlockStorySpellcastingComponent& Spells);
    void DrawPassagePanel(const class AWarlockStoryCharacter& Hero);
    void DrawStandardPanel(const AWarlockStoryCharacter* Character);
    void DrawPassageSpells(const UWarlockStorySpellcastingComponent& Spells);
    void DrawResource(const FText& Label, float Current, float Max, FLinearColor Color, float Y);

    UPROPERTY(Transient)
    TObjectPtr<UInputComponent> LoadoutInput;

    int32 SelectedSlot = 0;
    int32 SelectedSpell = 0;
    FText LoadoutStatus;
};
