#pragma once

#include "CoreMinimal.h"
#include "Grounds.h"
#include "Engine/GameInstance.h"
#include "Preview.generated.h"

class APreviewFoe;
class APreviewPC;
struct FRouterLease;
struct FValeMarch;
class UDemoJourney;

UCLASS()
class UPreviewSession : public UGameInstance
{
    GENERATED_BODY()
public:
    virtual void Init() override;
    virtual void Shutdown() override;
    virtual AGameModeBase* CreateGameModeForURL(FURL InURL,UWorld* World) override;
    void NetworkLost(UWorld* World,UNetDriver* Driver,ENetworkFailure::Type Failure,const FString& Reason);
    FString Adventurer=TEXT("Farmer"),Room=TEXT("Valemere"),Address,Status,Secret,Local;
    int32 Port=7777,Limit=2;
    bool Blood=false,Consent=false,Hosting=false,Connecting=false,Live=false,Leaving=false;
    TSharedPtr<FRouterLease,ESPMode::ThreadSafe> Lease;
    TSharedPtr<FValeMarch> Region;
    void Close();
};

UCLASS()
class APreviewMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    APreviewMode();
    virtual void PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& Error) override;
    virtual void PostLogin(APlayerController* NewPC) override;
    virtual void Logout(AController* Exiting) override;
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override {}
    void Admit(APreviewPC& PC,const FString& Name,bool Blood);
    bool Full() const;
    double LastAttempt=-10;
};

UCLASS()
class APreviewHero : public AWalker
{
    GENERATED_BODY()
public:
    APreviewHero();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UPROPERTY(Replicated) FString Nameplate;
    UPROPERTY(Replicated) bool Blood=false;
    UPROPERTY(Replicated) float HP=80;
    UPROPERTY(Replicated) float MP=78;
    UPROPERTY(Replicated) TObjectPtr<APreviewFoe> Link;
    UPROPERTY(Replicated) uint8 CastId=0;
    UPROPERTY(Replicated) uint8 RollId=0;
    UPROPERTY(Replicated) uint8 TickId=0;
    UPROPERTY(Replicated) FVector_NetQuantize Aim;
    UPROPERTY(Replicated) bool Recovering=false;
    UPROPERTY(Transient) TObjectPtr<UDemoJourney> Look;
    double ReviveAt=0,NextCast=0,LeaseUntil=0,InvulnerableUntil=0;
    float Contact=0;
    uint8 SeenCast=0,SeenRoll=0,SeenTick=0;
    bool Styled=false;
    TArray<TPair<double,float>> Ledger;
    void Gain(float Amount);
    void Cancel();
    void Fire(FVector Point,APreviewFoe* Target);
    void Damage(float Amount);
    void Apply(APreviewFoe& Target,float Power);
    bool CanReach(APreviewFoe* Target) const;
    void Effects(float Dt);
};

UCLASS()
class APreviewFoe : public ACharacter
{
    GENERATED_BODY()
public:
    APreviewFoe();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UPROPERTY(Replicated) float HP=155;
    UPROPERTY(Replicated) bool Telling=false;
    UPROPERTY(Replicated) uint8 Hit=0;
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Clips;
    FVector Home;
    TWeakObjectPtr<APreviewHero> Prey;
    double Next=0,ResetAt=0;
    int LastPose=-1;
    uint8 SeenHit=0;
};

UCLASS()
class APreviewBolt : public AActor
{
    GENERATED_BODY()
public:
    APreviewBolt();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    TWeakObjectPtr<APreviewHero> Caster;
    FVector Velocity;
    UFUNCTION(NetMulticast, Reliable) void Impact(FVector_NetQuantize Where);
};

UCLASS()
class APreviewPC : public APlayerController
{
    GENERATED_BODY()
public:
    APreviewPC();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float Dt) override;
    virtual void TickActor(float Dt,ELevelTick Type,FActorTickFunction& Function) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void FlushPressedKeys() override;
    virtual bool InputKey(const FInputKeyEventArgs& Args) override;
    UFUNCTION(Client,Reliable) void Challenge(const FString& Salt);
    UFUNCTION(Server,Reliable) void Authenticate(const FString& Answer,const FString& CharacterName,bool Crimson);
    UFUNCTION(Client,Reliable) void Accepted(APreviewHero* Hero,const FString& RoomName);
    UFUNCTION(Client,Reliable) void Refuse(const FString& Reason);
    UFUNCTION(Server,Unreliable) void Order(uint16 Serial,uint8 Action,FVector_NetQuantize Goal,APreviewFoe* Target);
    UFUNCTION(Server,Reliable) void StopCast(uint16 Serial);
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UPROPERTY(Replicated) TObjectPtr<APreviewHero> Mine;
    FString Nonce;
    double Deadline=0,NextMove=0,NextRoll=0,NextFire=0,NextHold=0,UiTime=0;
    uint16 Sent=0,Received=0;
    bool Authed=false,ShowPanel=true,Map=false,Held=false,Steer=false,Choosing=false,JoinPage=false,ShowKey=false;
    int ProbeStep=0;
    float Zoom=1,MapWait=0,SaveWait=0;
    FKey MapKey=EKeys::G;
    FVector2D Pan=FVector2D::ZeroVector,LastMouse=FVector2D::ZeroVector;
    bool Drag=false,Dirty=false;
    TArray<uint8> Fog;
    FString FogPath;
    void Host();
    void Join();
    void Leave();
    void BuildPanel();
    void HidePanel();
    void WorldStep(float Dt);
    void Probe(float Dt);
    void Record();
    void CancelInput();
    bool Point(FVector& P,APreviewFoe*& Target) const;
    TSharedPtr<SWidget> Panel;
};

UCLASS()
class APreviewHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
