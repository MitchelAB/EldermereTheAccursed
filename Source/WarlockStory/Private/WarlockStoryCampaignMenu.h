#pragma once

#include "Blueprint/UserWidget.h"
#include "WarlockStoryCampaignMenu.generated.h"

class UButton;
class UVerticalBox;
class UComboBoxString;
class UEditableTextBox;
class UTextBlock;
class UImage;
class UTextureRenderTarget2D;
class ASceneCapture2D;
class APointLight;

UCLASS()
class UWarlockStoryCampaignMenu : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UVerticalBox> BondChoices;
    UFUNCTION()
    void ChooseFirst() { EntitiesSelect(1); }
    UFUNCTION()
    void ChooseSecond() { EntitiesSelect(2); }
    UFUNCTION()
    void ChooseThird() { EntitiesSelect(3); }
    void EntitiesSelect(int32 Index);
    UFUNCTION()
    void PreviousOrigin() { MoveOrigin(-1); }
    UFUNCTION()
    void NextOrigin() { MoveOrigin(1); }
    void MoveOrigin(int32 Direction);
    UPROPERTY(Transient)
    TObjectPtr<UImage> VillageArt;
    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> OriginName;
    UPROPERTY(Transient)
    TObjectPtr<class UHorizontalBox> OriginControls;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UButton>> Cards;
    void Refresh();
    void RefreshSlots(int32 SelectedSlot);
    void RefreshEquipment();
    void RefreshSpellChoices();
    int32 GetSlot() const;


    UFUNCTION()
    void UpdatePreviewName(const FText& Name);

    UFUNCTION()
    void EquipSpellClicked();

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
    void DungeonRehearsalClicked();

    UFUNCTION()
    void EquipClicked();

    UFUNCTION()
    void UnequipClicked();

    UPROPERTY(Transient)
    TObjectPtr<UComboBoxString> Slots;
    UPROPERTY(Transient)
    TObjectPtr<UComboBoxString> Professions;

    UPROPERTY(Transient)
    TObjectPtr<UComboBoxString> Entities;

    UPROPERTY(Transient)
    TObjectPtr<UEditableTextBox> NameInput;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> EntityDetails;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> EntityName;

    UPROPERTY(Transient)
    TObjectPtr<UImage> EntityPortrait;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> CharacterPreviewName;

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
    TObjectPtr<UButton> DungeonRehearsalButton;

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

    UPROPERTY(Transient)
    TObjectPtr<UVerticalBox> SpellPanel;

    UPROPERTY(Transient)
    TObjectPtr<UTextBlock> AssignedSpells;


    UPROPERTY(Transient)
    TObjectPtr<UComboBoxString> SpellChoice;

    UPROPERTY(Transient)
    TObjectPtr<UButton> EquipSpellButton;

    TArray<FName> EntityIds;
    TArray<FGuid> ConduitIds;
    TArray<int32> SpellIndices;
};
