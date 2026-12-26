#pragma once

#include "WarlockStoryGameMode.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStoryCampaignSetup.generated.h"

class UWarlockStoryCampaignSave;
class UWarlockStoryCampaignMenu;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryCampaignController : public AWarlockStoryPlayerController
{
    GENERATED_BODY()

public:
    UFUNCTION(Exec)
    void CampaignMenu();

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Campaign")
    bool SaveCampaign();

    bool CreateCampaign(int32 Slot, const FString& CharacterName, FName EntityId, FText& Message);
    bool LoadCampaign(int32 Slot, FText& Message);
    bool HasCampaign() const { return ActiveCampaign != nullptr; }
    int32 GetActiveSlot() const { return ActiveSlot; }
    void EnterStaging();

protected:
    virtual void BeginPlayingState() override;

private:
    bool CanManageCampaign() const;
    bool ApplyCampaign(int32 Slot, UWarlockStoryCampaignSave& Record);

    UPROPERTY(Transient)
    TObjectPtr<UWarlockStoryCampaignMenu> Menu;

    UPROPERTY(Transient)
    TObjectPtr<UWarlockStoryCampaignSave> ActiveCampaign;

    int32 ActiveSlot = INDEX_NONE;
};

UCLASS()
class WARLOCKSTORY_API AWarlockStoryCampaignGameMode : public AWarlockStoryGameMode
{
    GENERATED_BODY()

public:
    AWarlockStoryCampaignGameMode();
    static bool IsCampaignStaging(const UObject* Context);

    virtual void PreLogin(const FString& Options, const FString& Address,
        const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
};
