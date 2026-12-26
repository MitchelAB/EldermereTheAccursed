#pragma once

#include "Blueprint/UserWidget.h"
#include "WarlockStoryCampaignMenu.generated.h"

class UButton;
class UVerticalBox;
class UComboBoxString;
class UEditableTextBox;
class UTextBlock;

UCLASS()
class UWarlockStoryCampaignMenu : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    void Refresh();
    void RefreshSlots(int32 SelectedSlot);
    void RefreshEquipment();
    int32 GetSlot() const;

    UFUNCTION()
    void SelectionChanged(FString Item, ESelectInfo::Type Method);

    UFUNCTION()
    void CreateClicked();

    UFUNCTION()
    void LoadClicked();

    UFUNCTION()
    void SaveClicked();

    UFUNCTION()
    void EnterClicked();

    UFUNCTION()
    void EquipClicked();

    UFUNCTION()
    void UnequipClicked();

    UPROPERTY(Transient)
    TObjectPtr<UComboBoxString> Slots;

    UPROPERTY(Transient)
    TObjectPtr<UComboBoxString> Entities;

    UPROPERTY(Transient)
    TObjectPtr<UEditableTextBox> NameInput;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> EntityDetails;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> Status;

    UPROPERTY(Transient)
    TObjectPtr<UButton> CreateButton;

    UPROPERTY(Transient)
    TObjectPtr<UButton> LoadButton;

    UPROPERTY(Transient)
    TObjectPtr<UButton> SaveButton;

    UPROPERTY(Transient)
    TObjectPtr<UButton> EnterButton;

    UPROPERTY(Transient)
    TObjectPtr<UVerticalBox> EquipmentPanel;

    UPROPERTY(Transient)
    TObjectPtr<UComboBoxString> OwnedConduits;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> EquippedConduit;

    UPROPERTY(Transient)
    TObjectPtr<UButton> EquipButton;

    UPROPERTY(Transient)
    TObjectPtr<UButton> UnequipButton;

    TArray<FName> EntityIds;
    TArray<FGuid> ConduitIds;
};
