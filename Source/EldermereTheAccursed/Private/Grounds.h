#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Grounds.generated.h"

UCLASS()
class AGroundsMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AGroundsMode();
};

UCLASS()
class AWalker : public ACharacter
{
    GENERATED_BODY()
public:
    AWalker();
    bool bSessionActor=false,bSessionCamera=false;
    UPROPERTY() TObjectPtr<class ATrialRange> Range;
    UPROPERTY(VisibleAnywhere) TObjectPtr<class UArcana> Arts;
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual void CalcCamera(float Dt, FMinimalViewInfo& Out) override;
    bool Route(FVector Goal);
    bool Dodge(FVector Goal);
    void Zoom(float Steps);
    void StopRoute();
    FVector Eye() const;
    UPROPERTY(EditDefaultsOnly) float WalkSpeed = 475;
    UPROPERTY(EditDefaultsOnly) float DodgeCooldown = 1.4f;
    UPROPERTY(EditDefaultsOnly) float DodgeRange = 315;
    UPROPERTY(EditDefaultsOnly) FRotator Angle = FRotator(-50,35,0);
    UPROPERTY(EditDefaultsOnly) float NearZoom = 800;
    UPROPERTY(EditDefaultsOnly) float FarZoom = 2150;
    float Arm=1470, DesiredArm=1470, DodgeLeft=0;
    bool bDodgeUnlocked=true; // Practice range only
    float RemoteRoll=0;
    bool IsRolling() const {return RollTime>0 || RemoteRoll>0;}
    bool Walking() const {return !Points.IsEmpty();}
    FVector Destination;
    int32 Faded=0;
    UPROPERTY() TObjectPtr<UAnimationAsset> Idle;
    UPROPERTY() TObjectPtr<UAnimationAsset> Jog;
    void TrackSight(class UStaticMeshComponent* Part);
private:
    TArray<FVector> Points;
    TArray<TWeakObjectPtr<class UStaticMeshComponent>> Walls;
    TArray<float> Visibility;
    FVector LastEye=FVector::ZeroVector,LastHero=FVector::ZeroVector;
    bool SightSettled=false;
    FVector RollEnd, RollStart;
    float RollTime=0, Stuck=0;
    bool bRunning=false;
    void ClearSight(float Dt);
};

UCLASS()
class AGroundsPC : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void PlayerTick(float Dt) override;
    virtual void FlushPressedKeys() override;
    bool GroundOrder(AWalker& W,FVector Goal,bool Drag);
    bool Following=false;
    float FollowDelay=0;
    double RuneStart=-1;
    FVector RunePoint=FVector::ZeroVector;
    virtual bool InputKey(const FInputKeyEventArgs& Args) override;
    bool Cursor(FVector& Point, AActor*& Target) const;
    bool AtScreen(FVector2D Screen,FVector& Point,AActor*& Target) const;
    virtual bool Covers(FVector2D Screen) const;
    void Note(const FString& Text);
    FString Message;
    double Until=0;
    UPROPERTY(EditDefaultsOnly,Category="UI") TSubclassOf<class UVellum> PresentationClass;
    UPROPERTY(Transient) TObjectPtr<class UVellum> Presentation;
    bool bWalkTest=false,bCastTest=false,bBook=false,bValeTest=false;
    void ValeTest(AWalker& W,float Dt);
    TArray<double> ValeTimes;
    double ValeFrame=0;
    bool bIssued=false;
    float ElapseStable=0;
    int Occluded=0;
    float MinHeight=1.e6f,MaxHeight=-1.e6f;
    int32 Binding=-1,Selected=0;
    void CastTest(AWalker& W,float Dt);
    bool Controls(AWalker& W,FKey Key);
    bool MenuKey(AWalker& W,FKey Key);
    int MenuRow() const;
    void MenuChoose(int Row);
    void SetMenu(bool Open);
    void StartActionCheck();
    bool bMenu=false,bOptions=false,bQuitConfirm=false;
    int32 Highlight=0;
    int32 MenuRows() const {return bQuitConfirm?2:(bOptions?(Presentation?11:5):4);}
    float Scale() const;
    FVector2D Layout(FVector2D Pixel) const;
    int32 Check=0;
    float Elapsed=0;
    void WalkTest(AWalker& W,float Dt);
};

UCLASS()
class AGroundsHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    void Bar(AGroundsPC& PC,AWalker& W);
    void PausePanel(AGroundsPC& PC,AWalker& W);
};
