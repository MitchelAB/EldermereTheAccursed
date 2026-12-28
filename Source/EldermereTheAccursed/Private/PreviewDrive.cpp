#include "Preview.h"
#include "InputKeyEventArgs.h"
#include "DemoJourney.h"
#include "ValeMarch.h"
#include "Engine/StaticMeshActor.h"
#include "UnrealClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Meeting {bool Probe();}
void APreviewPC::Order_Implementation(uint16 Serial,uint8 Action,FVector_NetQuantize Goal,APreviewFoe* Target)
{
    if(!Authed || !IsValid(Mine) || Mine->Recovering || Action>3 || int16(Serial-Received)<=0 || Goal.ContainsNaN())return;
    Received=Serial;
    const double T=GetWorld()->GetTimeSeconds();
    if(Action==3){if(Mine->Link)Mine->LeaseUntil=T+.65;return;}
    if(FVector::Dist(Goal,Mine->GetActorLocation())>5500)return;
    if(Action==0 && T>=NextMove)
    {
        NextMove=T+.08;
        bool Ok=Mine->Route(Goal);
        if(Meeting::Probe())UE_LOG(LogTemp,Display,TEXT("MP route %d ok %d"),int(Mine->Blood),int(Ok));
    }
    if(Action==1 && T>=NextRoll)
    {
        NextRoll=T+.12;
        if(Mine->Dodge(Goal))
        {
            Mine->Cancel();Mine->InvulnerableUntil=T+.21;++Mine->RollId;
            UE_LOG(LogTemp,Display,TEXT("MP dodge %d"),int(Mine->Blood));
        }
    }
    if(Action==2 && T>=NextFire){NextFire=T+.1;Mine->Fire(Goal,Target);}
}
void APreviewPC::StopCast_Implementation(uint16 Serial)
{
    if(!Authed || !Mine || int16(Serial-Received)<=0)return;
    Received=Serial;Mine->Cancel();
}
void APreviewPC::CancelInput()
{
    if(Held && Mine && Authed)StopCast(++Sent);
    Held=Drag=Steer=false;
}
void APreviewPC::FlushPressedKeys(){CancelInput();Super::FlushPressedKeys();}
bool APreviewPC::Point(FVector& P,APreviewFoe*& Target) const
{
    FVector A,D;
    if(!DeprojectMousePositionToWorld(A,D))return false;
    FHitResult H;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(MPCursor),false,Mine);
    for(int i=0;i<10;i++)
    {
        if(!GetWorld()->LineTraceSingleByChannel(H,A,A+D*12000,ECC_Visibility,Q))return false;
        auto* Obj=H.GetActor();
        if(Obj && (Obj->ActorHasTag(TEXT("TallBlock")) || Obj->IsA<APreviewHero>())){Q.AddIgnoredActor(Obj);continue;}
        Target=Cast<APreviewFoe>(Obj);P=H.ImpactPoint;
        return Target || H.ImpactNormal.Z>.5;
    }
    return false;
}
bool APreviewPC::InputKey(const FInputKeyEventArgs& Args)
{
    if(!Mine || !Authed)return Super::InputKey(Args);
    FKey K=Args.Key;
    bool Down=Args.Event==IE_Pressed || Args.Event==IE_DoubleClick;
    if(Down && K==EKeys::Escape)
    {
        CancelInput();
        if(Map)Map=false;
        else if(ShowPanel)HidePanel();else BuildPanel();
        return true;
    }
    if(ShowPanel)return true;
    if(Down && K==MapKey){CancelInput();Map=!Map;Pan=FVector2D::ZeroVector;return true;}
    if(Down && (K==EKeys::MouseScrollUp || K==EKeys::MouseScrollDown))
    {
        int Sign=K==EKeys::MouseScrollUp?1:-1;
        if(Map)Zoom=FMath::Clamp(Zoom*(Sign>0?1.35f:.74f),1.f,12.f);
        else Mine->Zoom(Sign);
        return true;
    }
    if(Map)
    {
        if(Down && K==EKeys::Home)Pan=FVector2D::ZeroVector;
        if(K==EKeys::LeftMouseButton)
        {
            float X=0,Y=0;Drag=Down && GetMousePosition(X,Y);
            if(Drag)LastMouse=FVector2D(X,Y);
        }
        return true;
    }
    bool Spell=K==EKeys::RightMouseButton || K==EKeys::One || K==EKeys::Q;
    if(Args.Event==IE_Released)
    {
        if(Spell){Held=false;StopCast(++Sent);}
        if(K==EKeys::LeftMouseButton)Steer=false;
    }
    if(Down && (Spell || K==EKeys::SpaceBar || K==EKeys::LeftMouseButton))
    {
        FVector P;APreviewFoe* Target=nullptr;
        if(Point(P,Target))
        {
            if(Spell)Held=true;else if(K==EKeys::LeftMouseButton)Steer=true;
            Order(++Sent,Spell?2:K==EKeys::SpaceBar?1:0,P,Target);
            NextHold=UiTime+.13;
        }
    }
    return true;
}
void APreviewPC::Record()
{
    if(Dirty && !FogPath.IsEmpty() && FFileHelper::SaveArrayToFile(Fog,*FogPath))Dirty=false;
}
void APreviewPC::WorldStep(float Dt)
{
    auto* S=GetGameInstance<UPreviewSession>();
    if(!Mine->Look)return;
    if(!S->Region)
    {
        Mine->bSessionCamera=true;
        Mine->Look->State.Position=Mine->GetActorLocation();
        S->Region=MakeShared<FValeMarch>();S->Region->Open(*Mine->Look);
        for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("Sight")))Mine->TrackSight(It->GetStaticMeshComponent());
        FogPath=FPaths::ProjectSavedDir()/TEXT("PreviewProfiles")/(S->Adventurer+TEXT(".fog"));
        const FString BondPath=FPaths::ChangeExtension(FogPath,TEXT("bond"));
        if(!FPaths::FileExists(BondPath))FFileHelper::SaveStringToFile(S->Blood?TEXT("Blood"):TEXT("Void"),*BondPath);
        if(!FFileHelper::LoadFileToArray(Fog,*FogPath) || Fog.Num()!=62500)Fog.Init(0,62500);
        if(HasAuthority())
        {
            for(FVector P:{FVector(1680,-15,595),FVector(2670,485,700),FVector(4730,1620,1100)})
                GetWorld()->SpawnActor<APreviewFoe>(P,FRotator(0,180,0));
        }
    }
    if(GetViewTarget()!=Mine)SetViewTarget(Mine);
    S->Region->Stream(*Mine->Look);
    FVector At=Mine->GetActorLocation();
    if((MapWait-=Dt)<=0 && !Mine->Recovering)
    {
        MapWait=.17f;
        int I=FMath::FloorToInt(At.Y/400)+125,J=125-FMath::CeilToInt(At.X/400);
        for(int X=-5;X<=5;X++)for(int Y=-5;Y<=5;Y++)
            if(X*X+Y*Y<=25 && (I+X)>=0 && I+X<250 && J+Y>=0 && J+Y<250)
            {auto& Cell=Fog[(J+Y)*250+I+X];if(!Cell){Cell=1;Dirty=true;}}
    }
    if((SaveWait-=Dt)<=0){Record();SaveWait=4;}
}
void APreviewPC::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if(!IsLocalController() || !Authed || !IsValid(Mine))return;
    UiTime+=Dt;WorldStep(Dt);
    if(Meeting::Probe()){Probe(Dt);return;}
    if(Map && Drag)
    {
        float X,Y;
        if(GetMousePosition(X,Y))
        {
            FVector2D Cursor(X,Y);
            Pan+=Cursor-LastMouse;LastMouse=Cursor;
        }
    }
    if(Map || ShowPanel || UiTime<NextHold)return;
    NextHold=UiTime+.13;
    if(Held && Mine->Blood)Order(++Sent,3,Mine->GetActorLocation(),nullptr);
    if(Steer || (Held && !Mine->Blood))
    {
        FVector P;APreviewFoe* Target=nullptr;
        if(Point(P,Target))Order(++Sent,Steer?0:2,P,Target);
    }
}
void APreviewPC::Probe(float Dt)
{
    int Players=0;
    for(TActorIterator<APreviewHero> It(GetWorld());It;++It)++Players;
    if(Players<2){UiTime=0;ProbeStep=0;return;}
    static double First=FPlatformTime::Seconds();
    static int Frames=0;
    ++Frames;
    if(Frames%300==0)
    {
        double Duration=FPlatformTime::Seconds()-First;
        UE_LOG(LogTemp,Display,TEXT("MP perf %.1f fps %.2f ms"),300/Duration,Duration*1000/300);
        First=FPlatformTime::Seconds();
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("MPSeparate")))
    {
        if(UiTime<3)return;
        static TArray<FVector> Waypoints;
        static int Index=0;
        static double Retry=0;
        if(Waypoints.IsEmpty())
        {
            auto Add=[&](double X,double Y){Waypoints.Emplace(X*100,Y*100,March::Height(X,Y)*100);};
            if(Mine->Blood)
            {
                Add(-2,0);Add(March::Spur(-19),-19);
                for(int I=33;I<151;I+=20)Add(March::Spur(-I),-I);
            }
            else
            {
                Add(14,-.2);Add(22,.5);Add(35,-1);
                for(int I=48;I<=128;I+=16)Add(I,March::Lane(I));
            }
        }
        if(Waypoints.IsValidIndex(Index) && UiTime>=Retry)
        {
            auto Target=Waypoints[Index];
            if(FVector::Dist2D(Mine->GetActorLocation(),Target)<75)
            {
                UE_LOG(LogTemp,Display,TEXT("MP reached %d tiles %d"),Index,GetGameInstance<UPreviewSession>()->Region->Tiles.Num());
                ++Index;
            }
            else {Order(++Sent,0,Target,nullptr);Retry=UiTime+1;}
        }
        return;
    }
    int Step=FMath::FloorToInt(UiTime*5);
    if(Step<=ProbeStep)return;
    ProbeStep=Step;
    if(FApp::CanEverRender() && (Step==11 || Step==32 || Step==49))
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Pair%d.png"),Step),true,false);
    auto P=Mine->GetActorLocation();
    if(Step%10==0)
    {
        int Count=0;for(TActorIterator<APreviewHero> It(GetWorld());It;++It)++Count;
        UE_LOG(LogTemp,Display,TEXT("MP probe %d count %d %s hp %.1f mp %.1f roll %d cast %d tiles %d"),Step,Count,*P.ToString(),Mine->HP,Mine->MP,Mine->RollId,Mine->CastId,GetGameInstance<UPreviewSession>()->Region->Tiles.Num());
    }
    if(Step==15 || Step==24)Order(++Sent,0,FVector(1400,-20,March::Height(14,-.2)*100),nullptr);
    if(Step==19 || Step==39)Order(++Sent,1,P+FVector(-300,120,0),nullptr);
    if(Step>=(Mine->Blood?10:26) && Step<75)
    {
        if(Mine->Link){Order(++Sent,3,P,nullptr);return;}
        APreviewFoe* F=nullptr;double Best=1450;
        for(TActorIterator<APreviewFoe> It(GetWorld());It;++It)
        {
            double D=FVector::Dist(P,It->GetActorLocation());
            if(It->HP>0 && D<Best){Best=D;F=*It;}
        }
        if(F)Order(++Sent,2,F->GetActorLocation(),F);
    }
    if(Step==75)StopCast(++Sent);
}
