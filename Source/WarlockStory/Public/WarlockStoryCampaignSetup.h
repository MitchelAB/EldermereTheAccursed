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
    bool CanEnterDungeonRehearsal() const;
    bool EnterDungeonRehearsal(FText& Message);
    bool IsAwakening() const;
    void TendBrazier();
    FString AwakeningPrompt() const;
    bool NeedsAwakening() const;
    bool IsDungeonRecoveryPending() const { return bDungeonRecoveryPending; }

    void BeginTutorialTrial();
    void RecordTutorialAction(FName ChallengeId);
    void RecordTutorialSummon(const FVector& SpawnPosition);
    void FinishTutorialTrial();
    FText GetTutorialObjective() const;
    bool IsPracticeBossAvailable() const;
    bool SavePracticeBossVictory();
    bool CanEnterPracticeEscape() const;
    bool SavePracticeEscape();

    static const FName TutorialStartedGate;
    static const FName TutorialLessonGate;
    static const FName TutorialFinishedGate;
    static const FName PracticeBossVictoryGate;
    static const FName PracticeEscapeGate;

protected:
    virtual void BeginPlayingState() override;
    virtual void OnPossess(APawn* InPawn) override;
    virtual void OnUnPossess() override;

private:
    virtual void PlayerTick(float DeltaSeconds) override;
    void OpenRehearsalMap(bool bOpening);
    enum class EWatch : uint8 { Waiting, Approach, Manifest, Fall, Travel };
    EWatch Watch = EWatch::Waiting;
    float WatchTime = 0.f;
    TWeakObjectPtr<AActor> Hearth, Stranger, Floor, Embers;
    FVector AttackStart, AttackEnd;
    bool CanManageCampaign() const;
    FName PendingStarterId;
    void PrepareStarterSpells();
    bool ApplyCampaign(int32 Slot, UWarlockStoryCampaignSave& Record);
    bool TryResumeDungeonRehearsal();
    bool IsDungeonBlockout() const;
    void OnDungeonHealthDepleted();
    void ReloadDungeonCheckpoint();

    UPROPERTY(Transient)
    TObjectPtr<UWarlockStoryCampaignMenu> Menu;

    UPROPERTY(Transient)
    TObjectPtr<UWarlockStoryCampaignSave> ActiveCampaign;

    int32 ActiveSlot = INDEX_NONE;
    bool bDungeonTravelRequested = false;
    bool bDungeonRecoveryPending = false;
    FTimerHandle DungeonRecoveryTimer;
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
