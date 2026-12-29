#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DemoJourney.generated.h"

class ATrialRange;
class APracticeUnit;
class AGroundsPC;
class AGroundsHUD;
class AWalker;
class UArcana;
struct FMark;
class ASkeletalMeshActor;
class ULevelSequencePlayer;
class UCanvas;

UENUM()
enum class EJourney : uint8
{
    Create, Dawn, Farm, Request, Escort, Ambush, Flight, Fall, Arrival,
    First, Seal, Gallery, Threshold, Stag, Victory, Surface, Settlement
};

// Scripted and active combat states never replace their preceding recovery point.
USTRUCT()
struct FCrossingRecord
{
    GENERATED_BODY()
    UPROPERTY() int32 Version=1;
    UPROPERTY() int32 Cart=0; // 0 offer, 1 fork, 2 sacks, 3 wreck, 4 defend, 5 report, 6 paid
    UPROPERTY() int32 Finds=0;
    UPROPERTY() FString Known;
    UPROPERTY() int32 Practice=0;
    UPROPERTY() int32 Ring=0; // carried, worn, sold
    UPROPERTY() int32 HealthBought=0;
    UPROPERTY() int32 ManaBought=0;
    UPROPERTY() int32 HealthSold=0;
    UPROPERTY() int32 ManaSold=0;
    UPROPERTY() int32 Wins=0;
    UPROPERTY() int32 LastSite=-1;
    UPROPERTY() int32 Offered=-1;
    UPROPERTY() int32 Serial=0;
    UPROPERTY() float Remaining=0;
};

USTRUCT()
struct FJourneyRecord
{
    GENERATED_BODY()
    // Optional in the original ELD1 format. No progression is inferred from this map.
    UPROPERTY() FCrossingRecord Road;
    UPROPERTY() FString Explored;
    UPROPERTY() FString Identity;
    UPROPERTY() FString Name;
    UPROPERTY() FString Profession=TEXT("Farmer");
    UPROPERTY() FString Bond=TEXT("UnboundVoid");
    UPROPERTY() int32 Difficulty=1;
    UPROPERTY() int32 Cloth=0;
    UPROPERTY() EJourney Stage=EJourney::Create;
    UPROPERTY() float HP=100;
    UPROPERTY() float MP=100;
    UPROPERTY() float Taint=0;
    UPROPERTY() int32 XP=0;
    UPROPERTY() int32 Gold=0;
    UPROPERTY() int32 Tonics=0;
    UPROPERTY() int32 Phials=0;
    UPROPERTY() bool Cache=false;
    UPROPERTY() bool Vault=false;
    UPROPERTY() bool Claimed=false;
    // Empty on legacy saves. Victory is the entitlement, pickup records the stable item ID.
    UPROPERTY() FString RobeId;
    UPROPERTY() bool Robed=false;
    UPROPERTY() bool Equipped=false;
    UPROPERTY() int32 BoltMastery=0;
    UPROPERTY() int32 DrainMastery=0;
    bool IsCrimson() const {return Bond==TEXT("CrimsonSovereign");}
    const TCHAR* StarterKey() const {return IsCrimson()?TEXT("SanguineDrain"):TEXT("VoidBolt");}
    UPROPERTY() int32 SoulMastery=0;
    UPROPERTY() TArray<FString> Loadout;
    UPROPERTY() FVector Position=FVector::ZeroVector;
};

UCLASS(Config=Game)
class UDemoJourney : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    static bool Enabled(){return FParse::Param(FCommandLine::Get(),TEXT("EldermereDemo"));}
    void Enter(ATrialRange& Range);
    void Step(float Dt);
    bool Input(AGroundsPC& PC,FKey Key);
    void Draw(AGroundsHUD& Hud,UCanvas& Screen);
    void Menu();
    bool StoryLocked() const;
    bool Learned() const {return State.Stage>=EJourney::First;}
    bool Won() const {return State.Stage>=EJourney::Victory;}
    bool Escaped() const {return State.Stage>=EJourney::Surface;}
    bool Combat() const;
    bool Crimson() const {return State.IsCrimson();}
    int StarterId() const;
    const TCHAR* BondName() const {return Crimson()?TEXT("The Crimson Sovereign"):TEXT("The Unbound Void");}
    const TCHAR* PassiveName() const {return Crimson()?TEXT("Forbidden Vitality"):TEXT("Void Hunger");}
    const TCHAR* SpellName() const {return Crimson()?TEXT("Sanguine Drain"):TEXT("Void Bolt");}
    bool DrainEligible(AActor* Target) const;
    void BeginDrain(FMark Target);
    void SustainDrain(FMark Target,float Dt);
    void EndDrain();
    void GrowHeart(AActor* SealActor);
    void PulseHeart();
    void DrainSound();
    TWeakObjectPtr<class UBloodFlowComponent> BloodVisual;
    TWeakObjectPtr<AActor> DrainTarget;
    TWeakObjectPtr<class UStaticMeshComponent> Heart;
    TWeakObjectPtr<class UAudioComponent> Breath;
    TWeakObjectPtr<class USoundWaveProcedural> Hum;
    int32 SoundIndex=0;
    float Rush=0,Eddy=0,LiquidPool=0,Throat=0;
    float DrainPulse=0,DrainElapsed=0,DrainSinceTick=0;
    float RecoveredHP=0,RecoveredMP=0,FeedbackUntil=0;
    bool FlowReversed=false;
    UPROPERTY(Config) float DrainCost=6;
    UPROPERTY(Config) float DrainInterval=.28f;
    UPROPERTY(Config) float DrainRange=1080;
    UPROPERTY(Config) float DrainDamage=14;
    UPROPERTY(Config) float DrainHealing=1.65f;
    UPROPERTY(Config) float DrainMana=3.5f;
    UPROPERTY(Config) float VitalityShare=.12f;
    UPROPERTY(Config) float DrainSealSeconds=1.65f;
    UPROPERTY(Config) float DrainSurge=1.18f;
    UPROPERTY(Config) float ReverseChance=.1f;
    bool CanEquip(int Slot) const;
    bool CanUse(int Id) const;
    bool IsCheck() const;
    bool LessFlash=false;
    bool HiddenTips=false;
    bool ReducedHUD=false;
    bool LargeText=false;
    FJourneyRecord State;
    ATrialRange* R=nullptr;
    AWalker* W=nullptr;
    UArcana* C=nullptr;
    void Check(float Dt);
    void Fail(const FString& Why);
    void Finish(const FString& What);
    void GrantMana(float Amount);
    void OnHit(int Id,APracticeUnit& Target);
    void OnSeal(AActor* Object);
    void Crypt(float Dt);
    void Encounter();
    void Stag(float Dt);
    void Surface(float Dt);
    void RefreshAccess();
    void Interact();
    bool Save(EJourney Next,bool Manual=false);
    bool Load(bool Manual=false,bool Retry=false);
    void Travel();
    void Place();
    void RoadDressing();
    void Sack();
    TWeakObjectPtr<AActor> Bundle;
    FVector Objective() const;
    FVector Floor(FVector Point) const;
    FString Task() const;
    void Scene(EJourney Stage,float Duration);
    void Actors();
    void Opening(float Dt);
    void Begin();
    UPROPERTY(Config) int32 CartXP=100;
    UPROPERTY(Config) int32 CartPay=24;
    UPROPERTY(Config) int32 HuntXP=18;
    UPROPERTY(Config) int32 HuntPay=5;
    UPROPERTY(Config) int32 Price=4;
    UPROPERTY(Config) int32 Stock=8;
    UPROPERTY(Config) int32 Capacity=12;
    UPROPERTY(Config) float Recurrence=720;
    UPROPERTY(Config) float AccessoryPower=1.12f;
    int Talk=-1, Row=0, Fighting=-1;
    void RoadSound(const FVector& P);
    TWeakObjectPtr<class UAudioComponent> ValeVoice;
    TWeakObjectPtr<class USoundWaveProcedural> ValeWind;
    FRandomStream Gust{1817};
    float WindLow=0,WindDeep=0,WindFoam=0,WaterLevel=0;
    float SocialDelay=0;
    bool ConfirmSale=false;
    TArray<TWeakObjectPtr<ASkeletalMeshActor>> Vendors;
    void Crossing(float Dt);
    void StopHunt();
    void ShowTalk(int Index);
    void Choose(int Choice);
    bool TalkKey(FKey Key);
    int Nearby() const;
    int Points() const {return State.XP/100-int(!State.Road.Known.IsEmpty());}
    bool CommitRoad(const FJourneyRecord& Before,const FString& Message);
    bool RoadGuide() const;
    FVector RoadGoal() const;
    FString RoadHint() const;
    FString RoadPrompt() const;
    FString RoadTitle() const;
    FString TalkTitle() const;
    FString Words() const;
    TArray<FString> Choices() const;
    void CheckRoad(float Dt);
    bool LearnedSoul() const {return State.Road.Known==TEXT("SoulStrike");}
    FString NativeKey() const {return Crimson()?TEXT("BloodLance"):TEXT("VoidPulse");}
    int NativeSpell() const;
    float PowerScale() const {return State.Road.Ring==2?AccessoryPower:1.f;}
    float NextPulse=0;
    void Pulse();
    void StartPack(int Index);
    int TrialStep=0;
    int Slot=1;
    bool RiseOnArrival=false;
    FVector EscortStart=FVector::ZeroVector;
    FString DawnCaption(float T);
    void StopVoice();
    void PauseVoice(bool Pause);
    TWeakObjectPtr<class UAudioComponent> Narrator;
    int VoiceIndex=-1;
    bool ShowMap=true, ShowTracker=true, Journal=false;
    void ResetGuide();
    void UpdateGuide(float Dt);
    void Chart();
    void OpenAtlas();
    bool Atlas=false,Dragging=false;
    FKey AtlasKey=EKeys::G;
    FVector2D AtlasOffset=FVector2D::ZeroVector,LastPointer=FVector2D::ZeroVector;
    float Magnify=1;
    TArray<FIntVector> InkRuns;
    void RobeStand();
    void WearRobe();
    TWeakObjectPtr<AActor> Stand;
    bool WaitingRobe() const {return Won() && State.RobeId.IsEmpty();}
    TSharedPtr<struct FArchBreak> Breach;
    void Fracture(float T);
    void Foley(int Kind);
    float LastImpact=-1;
    bool Known(int North,int East) const;
    bool CanChart(FVector Spot) const;
    FString Area() const;
    FString Quest() const;
    FString ActionText() const;
    FString InteractText() const;
    FString Accomplished(EJourney Stage) const;
    void ConfirmObjective(EJourney Previous,EJourney Next);
    void CheckMarch(float Dt);
    TSharedPtr<struct FValeMarch> Marches;
    TArray<uint8> Survey;
    TMap<int,bool> Terrain;
    static constexpr int Cell=60;
    static constexpr int MapBytes=3*256*160/8;
    static constexpr int WideBytes=MapBytes+1680*1680/8;
    float SurveyDelay=0,PathDelay=0,FeedbackTime=0;
    FString Feedback;
    EJourney Guided=EJourney::Create;
    FVector LastOrigin=FVector::ZeroVector,LastGoal=FVector::ZeroVector;
    FVector GoalPoint=FVector::ZeroVector,NextPoint=FVector::ZeroVector;
    TArray<FVector> GuidePath;
    bool HasGuide=false,AtCorner=false,AwaitFriend=false;
    float DistanceLeft=0;
    int ShownSlot=0;
    FString SlotSummary;
    FString DescribeSlot(FString* Bond=nullptr) const;
    FString PreviewBond;
    bool ManualCheckpoint=false;
    bool Diagnostics=false;
    float FrameMs=0;
    FString LastIssue;
    TArray<FVector> Trail;
    FString CheckIdentity;
    float Age=0;
    float SceneTime=0;
    float SceneEnd=0;
    float Busy=0;
    float HintTime=0;
    bool Travelling=false;
    bool Pack=false;
    bool Prompt=false;
    bool Dead=false;
    bool FailedSave=false;
    FString Line;
    FString Notice;
    void Notify(FString Text){Notice=MoveTemp(Text);HintTime=4;}
    TWeakObjectPtr<ASkeletalMeshActor> FriendNPC,Robber;
    TWeakObjectPtr<ULevelSequencePlayer> Sequence;
    TWeakObjectPtr<AActor> Sigil,Gate,ExitDoor;
    int Tour=0;
    bool BenchTaken=false,PackReview=false;
    bool SeenWhisper=false;
    bool SeenHall=false;
    bool SeenRoad=false;
    float ReviewTime=0;
    TWeakObjectPtr<APracticeUnit> Boss;

    FVector Anchor=FVector::ZeroVector;
    FVector Danger=FVector::ZeroVector;
    FVector ChargeStart=FVector::ZeroVector;
    int Pattern=0;
    float Windup=0,Rest=0,Heat=0;
    int Checks=0,TestPhase=0;
    float TestClock=0;
    bool Done=false;
    UPROPERTY(Config) float FallHP=70;
    UPROPERTY(Config) float CastSeconds=.43f;
    UPROPERTY(Config) float HitMana=12;
    UPROPERTY(Config) float ManaLimit=24;
    UPROPERTY(Config) float PeaceRegen=5;
    UPROPERTY(Config) float FightRegen=1;
    UPROPERTY(Config) float BossHP=650;
    UPROPERTY(Config) float BossPower=13;
    UPROPERTY(Config) float TellSeconds=1.3f;
    UPROPERTY(Config) float RestSeconds=1.65f;
    UPROPERTY(Config) int32 NextLevel=4;
    UPROPERTY(Config) float CorruptionGain=1;
    float Clock=0,CastLock=0;
    struct FGain {float At,Amount;};
    TArray<FGain> Gains;
};
