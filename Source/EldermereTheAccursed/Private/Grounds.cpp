#include "Grounds.h"
#include "Vellum.h"
#include "DemoJourney.h"
#include "Arcana.h"
#include "TrialRange.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "InputKeyEventArgs.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

AGroundsMode::AGroundsMode()
{
    DefaultPawnClass=AWalker::StaticClass();
    PlayerControllerClass=AGroundsPC::StaticClass();
    HUDClass=AGroundsHUD::StaticClass();
}

AWalker::AWalker()
{
    PrimaryActorTick.bCanEverTick=true;
    Arts=CreateDefaultSubobject<UArcana>(TEXT("Casting"));
    bUseControllerRotationYaw=false;
    GetCapsuleComponent()->InitCapsuleSize(34,90);
    auto* Move=GetCharacterMovement();
    Move->bOrientRotationToMovement=true;
    Move->RotationRate.Yaw=800;
    Move->MaxAcceleration=5100;
    Move->BrakingDecelerationWalking=6000;
    Move->MaxStepHeight=40;
    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-90),FRotator(0,-90,0));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AWalker::BeginPlay()
{
    Super::BeginPlay();
    GetCharacterMovement()->MaxWalkSpeed=WalkSpeed;
    GetMesh()->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
    Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
    Jog=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"));
    if(Idle) GetMesh()->PlayAnimation(Idle,true);
    if(HasAuthority() && (UDemoJourney::Enabled() || (!FParse::Param(FCommandLine::Get(),TEXT("WalkCheck")) && !FParse::Param(FCommandLine::Get(),TEXT("CastCheck")))))
    {
        Range=GetWorld()->SpawnActor<ATrialRange>();
        Range->Open(*this);
    }
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
        if(It->ActorHasTag(TEXT("Sight")))
        {
            Walls.Add(It->GetStaticMeshComponent());
            Visibility.Add(1);
        }
}
FVector AWalker::Eye() const
{
    FVector P=GetActorLocation()+FVector(0,0,10)-Angle.Vector()*Arm;
    if(Range && Range->Story && Range->Story->State.Stage==EJourney::Dawn)
        P+=FVector(240,-120,80)*FMath::Sin(Range->Story->SceneTime*.32);
    return P;
}
void AWalker::CalcCamera(float Dt,FMinimalViewInfo& Out)
{
    Out.Location=Eye();
    Out.Rotation=Angle;
    Out.FOV=65;
    if(Range && Range->Story && Range->Story->StoryLocked())
    {
        auto& Story=*Range->Story;
        if(Story.State.Stage==EJourney::Create)Out.FOV=49;
        if(Story.State.Stage==EJourney::Dawn)
        {
            Out.PostProcessBlendWeight=1;
            Out.PostProcessSettings.bOverride_SceneColorTint=true;
            const float Light=FMath::SmoothStep(14.f,16.4f,Story.SceneTime);
            Out.PostProcessSettings.SceneColorTint=FLinearColor(.19f,.15f,.27f)+FLinearColor(.85f,.75f,.58f)*Light;
        }
    }
    Out.bConstrainAspectRatio=false;
    Out.AspectRatioAxisConstraint=AspectRatio_MaintainYFOV;
}
void AWalker::Zoom(float Steps){DesiredArm=FMath::Clamp(DesiredArm-135*Steps,NearZoom,FarZoom);}
void AWalker::TrackSight(UStaticMeshComponent* Part)
{
    SightSettled=false;
    for(int I=0;I<Walls.Num();++I)if(!Walls[I].IsValid())
    {Walls[I]=Part;Visibility[I]=1;return;}
    Walls.Add(Part);Visibility.Add(1);
}
void AWalker::ClearSight(float Dt)
{
    // Authored sight blockers are static. Never skip an in-progress fade or a camera move.
    const FVector View=Eye(),HeroPosition=GetActorLocation();
    if(SightSettled && View.Equals(LastEye,.01) && HeroPosition.Equals(LastHero,.01))return;
    LastEye=View;LastHero=HeroPosition;SightSettled=true;
    Faded=0;
    for(int32 I=0;I<Walls.Num();++I)
    {
        UStaticMeshComponent* Part=Walls[I].Get();
        if(!Part) continue;
        FVector Hit,Normal;
        float T;
        // The crypt includes projecting stairs and side columns. Its world AABB
        // covers the approach even when the whole facade is behind the hero.
        const bool bInFront=Part->GetOwner()->ActorHasTag(TEXT("Crypt")) &&
            Part->GetComponentTransform().InverseTransformPosition(GetActorLocation()).X < -35 &&
            Part->GetComponentTransform().InverseTransformPosition(View).X < -35;
        const bool bOccluded=!bInFront && FMath::LineExtentBoxIntersection(Part->Bounds.GetBox(),View,HeroPosition,FVector(68,68,102),Hit,Normal,T);
        float& Alpha=Visibility[I];
        const float Next=FMath::FInterpConstantTo(Alpha,bOccluded?.075f:1.f,Dt,6.f);
        if(Next!=(bOccluded?.075f:1.f))SightSettled=false;
        if(Next!=Alpha)
        {
            Part->SetScalarParameterValueOnMaterials(TEXT("Sight"),Next);
            Alpha=Next;
        }
        if(Alpha<.95f) ++Faded;
    }
}
void AWalker::StopRoute()
{
    Points.Reset();
    Stuck=0;
    GetCharacterMovement()->StopMovementImmediately();
}

bool AWalker::Route(FVector Goal)
{
    if(!HasAuthority() || IsRolling() || Goal.ContainsNaN())return false;
    if(Range && Range->Story && Range->Story->Escaped() && FVector::Dist2D(Goal,GetActorLocation())>6500)return false;
    if(Range && Range->Story && !Range->bVale)
    {
        auto& J=*Range->Story;
        if((J.State.Stage<=EJourney::Seal && Goal.X>=-1620) || (!J.Won() && Goal.X>=3550) ||
            (J.State.Stage==EJourney::Stag && Goal.X<=1100))return false;
    }
    auto* Nav=UNavigationSystemV1::GetCurrent(GetWorld());
    FNavLocation Ground;
    if(!Nav || !Nav->ProjectPointToNavigation(Goal,Ground,FVector(48,48,75))
        || FVector::Dist2D(Goal,Ground.Location)>52)return false;
    const FVector Feet=GetCharacterMovement()->GetActorFeetLocation();
    auto* Path=UNavigationSystemV1::FindPathToLocationSynchronously(this,Feet,Ground.Location,this);
    if(!Path || !Path->IsValid() || Path->IsPartial() || Path->PathPoints.Num()<2)
    {
        UE_LOG(LogTemp,Verbose,TEXT("Path rejected %s to %s"),*Feet.ToString(),*Ground.Location.ToString());
        return false;
    }
    Points=Path->PathPoints;
    Points.RemoveAt(0);
    Destination=Points.Last();
    Stuck=0;
    return true;
}
bool AWalker::Dodge(FVector Goal)
{
    if(!HasAuthority() || !bDodgeUnlocked || DodgeLeft>0 || !GetCharacterMovement()->IsMovingOnGround() || Goal.ContainsNaN())return false;
    const FVector P=GetActorLocation();
    FVector D=(Goal-P).GetSafeNormal2D();
    if(D.IsNearlyZero())return false;
    FHitResult Block;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(Dodge),false,this);
    float Travel=DodgeRange;
    if(GetWorld()->SweepSingleByChannel(Block,P,P+D*DodgeRange,FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeCapsule(34,82),Q))
        Travel=FMath::Max(0.f,Block.Distance-4);
    auto* Nav=UNavigationSystemV1::GetCurrent(GetWorld());
    FNavLocation Valid;
    if(Travel<40 || !Nav || !Nav->ProjectPointToNavigation(P+D*Travel-FVector(0,0,90),Valid,FVector(40,40,58)))return false;
    if(Arts->Active==Starter::Drain)Arts->Interrupt();
    StopRoute();
    RollTime=.21f;
    RollStart=P;
    RollEnd=P+D*Travel;
    DodgeLeft=DodgeCooldown;
    SetActorRotation(D.Rotation());
    return true;
}

void AWalker::Tick(float Dt)
{
    Super::Tick(Dt);
    Arm=FMath::FInterpTo(Arm,DesiredArm,Dt,11);
    DodgeLeft=FMath::Max(0.f,DodgeLeft-Dt);
    if(IsRolling())
    {
        RollTime=FMath::Max(0.f,RollTime-Dt);
        FVector To=FMath::Lerp(RollStart,RollEnd,1.f-FMath::Square(RollTime/.21f));
        To.Z=GetActorLocation().Z;
        SetActorLocation(To,true);
    }
    else if(Walking())
    {
        const FVector Delta=Points[0]-GetActorLocation();
        const double Distance=Delta.Size2D();
        if(Distance<(Points.Num()==1?16:24))
        {
            Points.RemoveAt(0);
            if(!Walking()) StopRoute();
        }
        else
        {
            Stuck=GetVelocity().Size2D()<3?Stuck+Dt:0;
            if(Stuck>1.f)StopRoute();
            else AddMovementInput(Delta.GetSafeNormal2D(),FMath::Clamp(Distance/55.,.32,1.));
        }
    }
    const bool PracticeRoll=IsRolling() && !(Range && Range->Story);
    const bool Moving=PracticeRoll || GetVelocity().Size2D()>8;
    if(Moving!=bRunning && Idle && Jog)
    {
        bRunning=Moving;
        GetMesh()->PlayAnimation(Moving?Jog:Idle,true);
    }
    if(bRunning)GetMesh()->SetPlayRate(PracticeRoll?1.7f:FMath::Clamp(float(GetVelocity().Size2D())/415.f,.5f,1.35f));
    ClearSight(Dt);
}

void AGroundsPC::BeginPlay()
{
    Super::BeginPlay();
    bShowMouseCursor=true;
    SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    // Dedicated demo driver only. Do not honour range automation switches.
    if(UDemoJourney::Enabled())
    {
        if(IsLocalController() && FApp::CanEverRender())
        {
            Presentation=CreateWidget<UVellum>(this,PresentationClass?PresentationClass.Get():UVellum::StaticClass());
            if(Presentation)Presentation->AddToViewport();
        }
        return;
    }
    bWalkTest=FParse::Param(FCommandLine::Get(),TEXT("WalkCheck"));
    bCastTest=FParse::Param(FCommandLine::Get(),TEXT("CastCheck"));
    if(FParse::Param(FCommandLine::Get(),TEXT("ActionCheck")))StartActionCheck();
    bValeTest=FParse::Param(FCommandLine::Get(),TEXT("ValeCheck"));
}
bool AGroundsPC::Cursor(FVector& Point,AActor*& Target) const
{
    float X,Y;
    return GetMousePosition(X,Y) && AtScreen(FVector2D(X,Y),Point,Target);
}
bool AGroundsPC::Covers(FVector2D Screen) const
{
    if(Presentation)return bMenu || bBook || Presentation->Covers(Screen);
    auto Local=Layout(Screen);
    int W,H;
    GetViewportSize(W,H);
    return bMenu || bBook || (FMath::Abs(Local.X)<360 && Local.Y<119) || (Screen.X<14+325*Scale() && Screen.Y<13+32*Scale())
        || (Screen.X>W-14-290*Scale() && Screen.Y<13+60*Scale());
}
bool AGroundsPC::AtScreen(FVector2D Screen,FVector& Point,AActor*& Target) const
{
    FVector Origin,Ray;
    if(Covers(Screen) || !DeprojectScreenPositionToWorld(Screen.X,Screen.Y,Origin,Ray))return false;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(TrialCursor),false,GetPawn());
    for(;;)
    {
        if(!GetWorld()->LineTraceSingleByChannel(Hit,Origin,Origin+Ray*14000,ECC_Visibility,Params))return false;
        if(!Hit.GetActor() || !Hit.GetActor()->ActorHasTag(TEXT("TallBlock")))break;
        Params.AddIgnoredActor(Hit.GetActor());
    }
    Point=Hit.ImpactPoint;
    Target=Hit.GetActor();
    return Hit.ImpactNormal.Z>.6 || Cast<APawn>(Target) || (Target && Target->ActorHasTag("Selectable"));
}
void AGroundsPC::Note(const FString& Text)
{
    Message=Text;
    Until=GetWorld()->GetTimeSeconds()+2;
}
void AGroundsPC::FlushPressedKeys()
{
    Following=false;
    if(auto* Walker=GetPawn<AWalker>();Walker && Walker->Arts && Walker->Arts->Active==Starter::Drain)Walker->Arts->Interrupt();
    Super::FlushPressedKeys();
}
bool AGroundsPC::GroundOrder(AWalker& W,FVector Goal,bool Drag)
{
    if(Drag && W.Walking() && FVector::DistSquared2D(W.Destination,Goal)<75*75)return false;
    if(Drag && FVector::DistSquared2D(W.GetActorLocation(),Goal)<45*45)return false;
    if(!W.Route(Goal))return false;
    if(!Drag)
    {
        RunePoint=W.Destination;
        RuneStart=GetWorld()->GetTimeSeconds();
        Following=W.Range && W.Range->Story;
        FollowDelay=.14f;
    }
    return true;
}

bool AGroundsPC::InputKey(const FInputKeyEventArgs& Args)
{
    if(Args.Event==IE_Released)
    {
        if(auto* Hero=GetPawn<AWalker>();Hero && Hero->Range && Hero->Range->Story && Args.Key==EKeys::LeftMouseButton)Hero->Range->Story->Dragging=false;
        if(auto* Walker=GetPawn<AWalker>();Walker && Walker->Arts->Active==Starter::Drain && Args.Key==Walker->Arts->ChannelKey)
        {Walker->Arts->Interrupt();return true;}
    }
    if(Args.Key==EKeys::LeftMouseButton && Args.Event!=IE_Repeat)Following=false;
    if(auto* W=GetPawn<AWalker>(); W && (Args.Event==IE_Pressed || Args.Event==IE_DoubleClick))
    {
        if(Args.Event==IE_DoubleClick && bMenu)return true;
        if(Controls(*W,Args.Key))return true;
        if(Args.Key==EKeys::MouseScrollUp || Args.Key==EKeys::MouseScrollDown)
        {
            W->Zoom(Args.Key==EKeys::MouseScrollUp?1:-1);
            return true;
        }
        if(Args.Key==EKeys::LeftMouseButton || Args.Key==EKeys::SpaceBar)
        {
            FVector Point;
            AActor* Target=nullptr;
            if(!Cursor(Point,Target)) Note(TEXT("Aim at clear ground"));
            else if(Args.Key==EKeys::SpaceBar)
            {
                if(!W->Dodge(Point))Note(TEXT("Dodge unavailable"));
            }
            else if(!GroundOrder(*W,Point,false))Note(TEXT("No clear path"));
            return true;
        }
    }
    return Super::InputKey(Args);
}
void AGroundsPC::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if(auto* W=GetPawn<AWalker>())
    {
        if(Following)
        {
            auto* J=W->Range?W->Range->Story.Get():nullptr;
            if(!J || J->Dead || J->FailedSave || J->StoryLocked() || J->Talk>=0 || J->Atlas || J->Pack || J->Journal || bMenu || bBook ||
                !FApp::HasFocus())Following=false;
            else if(!W->IsRolling() && (FollowDelay-=Dt)<=0)
            {
                FollowDelay=.14f;
                FVector Where;
                AActor* Target=nullptr;
                if(Cursor(Where,Target))GroundOrder(*W,Where,true);
            }
        }
        if(bWalkTest)WalkTest(*W,Dt);
        if(bCastTest)CastTest(*W,Dt);
        if(bValeTest)ValeTest(*W,Dt);
    }
}
void AGroundsHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* PC=Cast<AGroundsPC>(PlayerOwner);
    auto* W=PC?PC->GetPawn<AWalker>():nullptr;
    if(!W || !Canvas)return;
    const double Pulse=GetWorld()->GetTimeSeconds()-PC->RuneStart;
    if(W->Range && W->Range->Story && !PC->bMenu && !PC->bBook && !W->Range->Story->StoryLocked() && Pulse<.56)
    {
        const auto Tint=FLinearColor(1,.71f,.31f,1-Pulse/.56);
        const double Radius=24+(W->Range->Story->LessFlash?0:Pulse*58);
        for(int I=0;I<32;++I)
        {
            auto P=[&](int N){return Project(PC->RunePoint+FVector(0,0,6)+FRotator(0,N*11.25,0).Vector()*(N%8?Radius:Radius+9));};
            auto A=P(I),B=P(I+1);
            if(A.Z>0 && B.Z>0)DrawLine(A.X,A.Y,B.X,B.Y,Tint,2);
        }
    }
    if(W->Walking())
    {
        FVector P=Project(W->Destination+FVector(0,0,5));
        if(P.Z>0)DrawRect(FLinearColor(1,.7f,.22f),P.X-4,P.Y-4,8,8);
    }
    auto* Story=W->Range?W->Range->Story.Get():nullptr;
    if(!Story || (!Story->StoryLocked() && !Story->Dead))Bar(*PC,*W);
    if(Story && !PC->bMenu && !PC->bBook)Story->Draw(*this,*Canvas);
    if(PC->Presentation)return;
    if(!PC->bMenu && PC->Until>GetWorld()->GetTimeSeconds())DrawText(PC->Message,FLinearColor::White,28,22+36*PC->Scale(),GEngine->GetMediumFont(),PC->Scale());
    if(PC->bMenu)PausePanel(*PC,*W);
}
