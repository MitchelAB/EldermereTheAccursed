#include "DemoJourney.h"
#include "BurialDress.h"
#include "Components/SkeletalMeshComponent.h"
#include "Grounds.h"
#include "Vellum.h"
#include "InputKeyEventArgs.h"
#include "Components/BoxComponent.h"
#include "TrialRange.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "Engine/GameViewportClient.h"
#include "HAL/IConsoleManager.h"
#include "Animation/SkeletalMeshActor.h"
#include "Containers/Ticker.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "RHIStats.h"

bool UDemoJourney::IsCheck() const
{
#if UE_BUILD_SHIPPING
    return false;
#else
    FString CheckRoot;
    return !Done && FParse::Param(FCommandLine::Get(),TEXT("DemoCheck")) &&
        FParse::Value(FCommandLine::Get(),TEXT("UserDir="),CheckRoot) && CheckRoot.Contains(TEXT("Route-"));
#endif
}
void UDemoJourney::Fail(const FString& Why)
{
    Done=true;
    UE_LOG(LogTemp,Error,TEXT("JOURNEY FAIL %s stage %d at %s"),*Why,int(State.Stage),*W->GetActorLocation().ToString());
    FPlatformMisc::RequestExitWithStatus(false,1);
}
void UDemoJourney::Finish(const FString& What)
{
    Done=true;
    UE_LOG(LogTemp,Display,TEXT("JOURNEY PASS %s"),*What);
    FPlatformMisc::RequestExit(false);
}

// Only used by the isolated test driver. No per-frame disk writes.
static void ProfileRoute(const UDemoJourney& J,double Now)
{
    using E=EJourney;
    struct FSection
    {
        TArray<double> Times;
        double Game=0,Render=0,GPU=0,Draws=0,Prims=0,Fades=0,Units=0,Flights=0;
    };
    static const TCHAR* Names[]={TEXT("Creation"),TEXT("Village"),TEXT("Woodland"),TEXT("Crypt"),TEXT("Combat"),TEXT("Stag"),TEXT("Countryside"),TEXT("Settlement")};
    static FSection Stats[8];
    static double Last=0;
    static int Previous=-1;
    static bool Reported=false;
    int Id=-1;
    switch(J.State.Stage)
    {
        case E::Create:Id=0;break;
        case E::Farm:case E::Request:Id=1;break;
        case E::Escort:case E::Ambush:case E::Flight:Id=2;break;
        case E::Arrival:case E::Seal:case E::Threshold:case E::Victory:Id=3;break;
        case E::First:case E::Gallery:Id=4;break;
        case E::Stag:Id=5;break;
        case E::Surface:Id=6;break;
        case E::Settlement:Id=7;break;
        default:break;
    }
    if(Id>=0 && Id==Previous && J.Age>1.5f)
    {
        auto& S=Stats[Id];
        S.Times.Add((Now-Last)*1000);
        S.Game+=FPlatformTime::ToMilliseconds(GGameThreadTime);
        S.Render+=FPlatformTime::ToMilliseconds(GRenderThreadTime);
        S.GPU+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
        S.Draws+=GNumDrawCallsRHI[0];S.Prims+=GNumPrimitivesDrawnRHI[0];
        S.Fades+=J.W->Faded;S.Units+=J.R->Units.Num();S.Flights+=J.R->Shots.Num();
    }
    Last=Now;Previous=Id;
    if(Id!=7 || Reported || J.TestPhase!=9 || J.TestClock>0)return;
    Reported=true;
    for(int I=0;I<8;++I)
    {
        auto& S=Stats[I];const int N=S.Times.Num();if(!N)continue;
        double Sum=0;for(double T:S.Times)Sum+=T;
        S.Times.Sort();
        UE_LOG(LogTemp,Display,TEXT("SECTION %s n=%d fps=%.2f ms=%.2f p95=%.2f game=%.2f render=%.2f gpu=%.2f draws=%.0f prims=%.0f faded=%.1f actors=%.1f shots=%.2f"),Names[I],N,N*1000./Sum,Sum/N,S.Times[int(.95*N)],S.Game/N,S.Render/N,S.GPU/N,S.Draws/N,S.Prims/N,S.Fades/N,S.Units/N,S.Flights/N);
    }
}
static void CaptureJourney(UDemoJourney& Journey,float Dt)
{
    static TSet<int> Saved;
    static double Previous=0;
    static TArray<double> Frames;
    auto Step=Journey.State.Stage;
    auto* Viewport=Journey.W->GetWorld()->GetGameViewport();
    if(!Viewport || !Viewport->Viewport || !FApp::CanEverRender())return;
    FString Dir;
    const bool Capture=FParse::Value(FCommandLine::Get(),TEXT("ReviewDir="),Dir);
    if(Capture)
    {
        // Isolated visual fitting only. Never grant the item, change stats or write wardrobe state.
        if(Step>=EJourney::Arrival && Step<EJourney::Victory && FParse::Param(FCommandLine::Get(),TEXT("RobeReview")))
        {
            static TWeakObjectPtr<USkeletalMeshComponent> Fitted;
            if(Fitted.Get()!=Journey.W->GetMesh())
            {
                Fitted=Journey.W->GetMesh();
                BurialDress::Mantle(Fitted.Get(),Journey.Crimson(),true);
            }
            static int RollSamples=0,CastSamples=0;
            if(Journey.W->IsRolling() && RollSamples<12)
                FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("FittingRoll%02d.png"),RollSamples++),true,false);
            if(Step==EJourney::First && (Journey.DrainElapsed>.05f || Journey.R->Shots.Num()>0) && CastSamples<24)
                FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("FittingCast%02d.png"),CastSamples++),true,false);
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("Cine023")))
        {
            static int FramesByStage[18]={};
            static int Flow=-1;
            if(Step==EJourney::Stag && Journey.Crimson() && Journey.DrainElapsed>0 && Flow<0)Flow=0;
            if(Step==EJourney::Ambush || Step==EJourney::Fall || (Step==EJourney::Arrival && Journey.Age<1.6f) ||
                (Step==EJourney::Stag && Flow>=0 && Flow<160))
            {
                int Count=FramesByStage[int(Step)]++;
                if(Step==EJourney::Stag)++Flow;
                if(Count%2==0)FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Act%02d_%04d.png"),int(Step),Count/2),true,false);
                return;
            }
        }
        static int Frame=-1;
        if(Frame<0 && Step==EJourney::Stag && Journey.Crimson() && Journey.Checks==3 &&
           Journey.DrainElapsed>.12f && FParse::Param(FCommandLine::Get(),TEXT("FlowReview")))Frame=0;
        if(Frame>=0 && Frame<200 && Frame++%2==0)
        {
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Flow%03d.png"),Frame/2),true,false);
            return;
        }
        if(Journey.Age<.65f || (Step==EJourney::Ambush && Journey.SceneTime<1.68f) ||
            (Step==EJourney::Fall && Journey.SceneTime<.78f) || (Step==EJourney::Dawn && Journey.SceneTime<3.3f) ||
            (Step==EJourney::Stag && !Journey.Dead && Journey.Windup<=0 && Journey.DrainElapsed<=.66f))return;
        int Id=int(Step);
        const auto Here=Journey.W->GetActorLocation();
        if(Step==EJourney::Arrival && Here.Y>-350)Id=22;
        if(Step==EJourney::Dawn && Journey.SceneTime>8.42f)Id=36;
        if(Step==EJourney::First && Journey.Crimson() && Journey.DrainElapsed>.42f)Id=23;
        if(Step==EJourney::First && Here.X>-5330 && Journey.R->Shots.Num() &&
            FVector::Dist2D(Here,Journey.R->Shots[0].P)>135)Id=23;
        if(Step==EJourney::Seal)
        {
            if(Here.Y>1920)Id=24;
            else if(Here.Y<-1720)Id=25;
            else if(Here.X>-2700 && Here.X<-1920 && FMath::Abs(Here.Y)<250)Id=26;
            else if(Journey.ReviewTime>.45f && Journey.ReviewTime<.85f)Id=27;
            else if(Journey.ReviewTime>1.37f && Journey.ReviewTime<1.75f)Id=28;
            else if(Journey.ReviewTime>2.23f && Journey.ReviewTime<2.63f)Id=29;
        }
        if(Step==EJourney::Gallery && Here.X>-850)Id=30;
        if(Step==EJourney::Victory && Here.X>3980)Id=31;
        if(Step==EJourney::Victory && !Journey.WaitingRobe() && !Journey.Pack && Here.X<4650)Id=61;
        if(Step==EJourney::Victory && Here.X>4750)Id=32;
        if(Step==EJourney::Stag && Journey.Pattern>0 && Journey.Pattern<4)Id=32+Journey.Pattern;
        if(Step==EJourney::Surface && Journey.Checks==3)Id=20;
        if(Step==EJourney::Ambush)
        {
            float At=Journey.SceneTime;
            Id=At<2.57f?47:At<3.7f?48:At<5.36f?49:At<5.83f?50:At<7.9f?5:51;
        }
        if(Step==EJourney::Dawn && Journey.SceneTime>16.5f)Id=52;
        if(Step==EJourney::Arrival && Journey.W->IsRolling())Id=53;
        if(Step==EJourney::Arrival && !Journey.StoryLocked() && Here.Y< -1000 && !Journey.W->IsRolling())Id=54;
        if(Step==EJourney::Escort && Here.Y>980)Id=55;
        if(Step==EJourney::Request && !Journey.InteractText().IsEmpty())Id=56;
        if(Step==EJourney::Seal && Journey.Tour==6)Id=57;
        if(Journey.Crimson() && Step==EJourney::Seal && Journey.DrainElapsed>.79f)Id=58;
        if(Journey.Crimson() && Step==EJourney::Stag && Journey.DrainElapsed>.66f && Journey.Checks!=1 && !Saved.Contains(59))Id=59;
        if(Journey.Crimson() && Step==EJourney::Gallery && Journey.DrainElapsed>.33f && !Saved.Contains(60))Id=60;
        if(Journey.Pack)Id=37;
        if(Journey.Journal)Id=46;
        if(Journey.Dead)Id=44;
        if(Step==EJourney::Create && Journey.TestPhase>=10)Id=45;
        if(Step==EJourney::Surface && Journey.Checks==6)Id=21;
        if(!Saved.Contains(Id) && !FScreenshotRequest::IsScreenshotRequested())
        {
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Journey%02d.png"),Id),true,false);
            Saved.Add(Id);
        }
        return;
    }
    const double Now=FPlatformTime::Seconds();
    ProfileRoute(Journey,Now);
    if(Journey.Age>1.5f && Previous>0 && !Journey.StoryLocked() && Step!=EJourney::Settlement)
        Frames.Add((Now-Previous)*1000.);
    Previous=Now;
    if(Step==EJourney::Settlement && Frames.Num()>50 && !Saved.Contains(100))
    {
        Saved.Add(100);
        double Sum=0;int Late=0;
        for(double F:Frames){Sum+=F;if(F>1000./60)++Late;}
        Frames.Sort();int N=Frames.Num();
        auto Size=Viewport->Viewport->GetSizeXY();
        auto Var=[](const TCHAR* Key){auto* V=IConsoleManager::Get().FindConsoleVariable(Key);return V?V->GetFloat():-1.f;};
        UE_LOG(LogTemp,Display,TEXT("JOURNEY perf %dx%d scale %.0f AA %.0f shadow %.0f texture %.0f effects %.0f frames %d FPS %.2f mean %.2f p95 %.2f p99 %.2f worst %.2f ms late %d"),Size.X,Size.Y,Var(TEXT("r.ScreenPercentage")),Var(TEXT("r.AntiAliasingMethod")),Var(TEXT("sg.ShadowQuality")),Var(TEXT("sg.TextureQuality")),Var(TEXT("sg.EffectsQuality")),N,1000*N/Sum,Sum/N,Frames[int(N*.95)],Frames[int(N*.99)],Frames.Last(),Late);
    }
}
// Isolated packaged UI proof. Click the live widget's actual rectangles, without moving the desktop pointer.
static bool ReviewPages(UDemoJourney& J,AGroundsPC& PC,float Dt)
{
    static int Phase=0;
    static float Elapsed=0;
    if(Phase>=17 || J.State.Stage!=EJourney::Surface || J.TestPhase!=8 || J.Age<2)return false;
    FString Dir;
    if(!FParse::Param(FCommandLine::Get(),TEXT("InterfaceReview")) || !FParse::Value(FCommandLine::Get(),TEXT("ReviewDir="),Dir))return false;
    Elapsed+=Dt;
    if(Elapsed<.53f || FScreenshotRequest::IsScreenshotRequested())return true;
    Elapsed=0;
    auto* UI=PC.Presentation.Get();
    if(!UI || UI->Screen.GetMin()<=0){J.Fail(TEXT("no UMG view"));return true;}
    auto Point=[&](EPageAction Action,int Index,FKey Key=EKeys::Invalid)
    {
        for(auto& T:UI->Targets)if(T.Action==Action && T.Index==Index && T.Key==Key)
            return UI->Screen*.5+T.Bounds.GetCenter()*UVellum::Scale(UI->Screen);
        J.Fail(TEXT("missing widget target"));
        return FVector2D::ZeroVector;
    };
    auto Click=[&](EPageAction A,int Index,FKey K=EKeys::Invalid)
    {
        const auto Pos=Point(A,Index,K);
        if(!UI->Click(PC,*J.W,Pos))J.Fail(TEXT("missed widget target"));
    };
    auto Shot=[&](int Id){FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Journey%02d.png"),Id),true,false);};
    auto Press=[&](FKey K){PC.Controls(*J.W,K);};
    using A=EPageAction;
    switch(Phase++)
    {
    case 0: Click(A::Key,0,EKeys::I);break;
    case 1: if(!J.Pack || !J.State.Equipped){J.Fail(TEXT("open inventory"));break;}
        UI->ReviewPointer=Point(A::Key,0,EKeys::Q);break;
    case 2: Shot(38);break;
    case 3: Click(A::Key,0,EKeys::Q);UI->ReviewPointer.Reset();break;
    case 4: if(J.State.Equipped || J.C->Allowed(Starter::Soul)){J.Fail(TEXT("UI revocation"));break;}
        Shot(39);break;
    case 5: Click(A::Key,0,EKeys::Q);break;
    case 6: if(!J.State.Equipped || !J.C->Allowed(Starter::Soul)){J.Fail(TEXT("UI equipment"));break;}
        Click(A::Key,0,EKeys::I);break;
    case 7: Click(A::Slot,3);break;
    case 8: if(!PC.bBook || PC.Selected!=3){J.Fail(TEXT("UI slot"));break;}
        UI->ReviewPointer=Point(A::Ability,1);break;
    case 9: Click(A::Ability,1);break;
    case 10: if(J.C->Slots[3]!=Starter::Soul || J.C->Slots[1]!=-1){J.Fail(TEXT("UI assignment"));break;}
        Shot(40);break;
    case 11: UI->ReviewPointer.Reset();Click(A::Slot,1);break;
    case 12: Click(A::Ability,1);break;
    case 13: if(J.C->Slots[1]!=Starter::Soul || J.C->Slots[3]!=-1){J.Fail(TEXT("UI restore"));break;}
        Click(A::Bind,0);break;
    case 14: if(PC.Binding!=0){J.Fail(TEXT("UI bind"));break;}Shot(41);break;
    case 15: Press(EKeys::Escape);Press(EKeys::Tab);
        if(PC.Binding>=0 || PC.bBook)J.Fail(TEXT("UI close"));
        break;
    case 16:
        Press(EKeys::Escape);
        if(!PC.IsPaused()){J.Fail(TEXT("UI pause"));break;}
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(&PC,[&PC,&J,Dir,Step=0,Stamp=J.Clock](float) mutable
        {
            if(!PC.IsPaused() || J.Clock!=Stamp){J.Fail(TEXT("UI paused clock"));return false;}
            if(FScreenshotRequest::IsScreenshotRequested())return true;
            if(Step==0 || Step==2)
                FScreenshotRequest::RequestScreenshot(Dir/(Step?TEXT("Journey43.png"):TEXT("Journey42.png")),true,false);
            if(Step==1){PC.Controls(*J.W,EKeys::Down);PC.Controls(*J.W,EKeys::Enter);}
            if(Step==3)
            {
                if(!PC.bOptions){J.Fail(TEXT("UI settings"));return false;}
                PC.MenuChoose(8);PC.MenuChoose(9);
                if(J.ShowMap || J.ShowTracker){J.Fail(TEXT("map settings"));return false;}
                PC.MenuChoose(8);PC.MenuChoose(9);
                const bool Was=J.LessFlash;
                PC.MenuChoose(5);
                if(Was==J.LessFlash){J.Fail(TEXT("UI setting ignored"));return false;}
                PC.MenuChoose(5);
                PC.Controls(*J.W,EKeys::Escape);PC.Controls(*J.W,EKeys::Escape);
                if(PC.IsPaused())J.Fail(TEXT("UI resume"));
                else UE_LOG(LogTemp,Display,TEXT("JOURNEY UI PASS inventory tooltip equipment assignment binding settings and resume"));
                return false;
            }
            ++Step;return true;
        }),.45f);
        break;
    }
    return true;
}

void UDemoJourney::Check(float Dt)
{
    using EJ=EJourney;
    auto* PC=Cast<AGroundsPC>(W->GetController());
    if(!PC)return;
    const bool Red=FParse::Param(FCommandLine::Get(),TEXT("CrimsonCheck"));
    if(Red && State.Stage==EJ::Create && TestPhase==0 && !Crimson())PC->Controls(*W,EKeys::PageDown);
    if(State.Stage!=EJ::Create && TestPhase!=13 && Red!=Crimson()){Fail(TEXT("bond identity"));return;}
    if(FailedSave){Fail(TEXT("write"));return;}
    if(!StoryLocked() && !Dead && Age>1.5f)
    {
        static int Last=-1;
        if(Last!=int(State.Stage))
        {
            Last=int(State.Stage);
            UE_LOG(LogTemp,Display,TEXT("JOURNEY guide %d %s / %s path %d target %s"),Last,*Quest(),*ActionText(),GuidePath.Num(),*NextPoint.ToString());
            if(ActionText().IsEmpty() || (State.Stage==EJ::Settlement && HasGuide)){Fail(TEXT("objective after transition"));return;}
        }
        if(State.Stage==EJ::Seal && Tour==0 && Known(-40,-35)){Fail(TEXT("premature vault"));return;}
        if(State.Stage==EJ::Victory && (!Known(-75,36) || !Known(-40,-32))){Fail(TEXT("exploration restore"));return;}
        if(State.Stage==EJ::Threshold && ManualCheckpoint && (!Known(-75,36) || Known(91,0)))
        {Fail(TEXT("manual map rollback"));return;}
    }
    if(State.Stage==EJ::Create && Age>1.5f && FParse::Param(FCommandLine::Get(),TEXT("CheckImport")))
    {
        if(!Load() || State.Stage!=EJ::Settlement || State.Road.Cart || State.XP!=205 || !State.Robed)Fail(TEXT("import v023"));
        return;
    }
    if(ReviewPages(*this,*PC,Dt))return;
    if(State.Stage==EJ::Seal && FParse::Param(FCommandLine::Get(),TEXT("CryptReview")) && ReviewTime<2.75f &&
        FVector::Dist2D(W->GetActorLocation(),FVector(-4500,0,0))<62)
    {
        ReviewTime+=Dt;
        W->Arm=W->DesiredArm=ReviewTime<.9f?W->NearZoom:ReviewTime<1.8f?W->FarZoom:1540.f;
        CaptureJourney(*this,Dt);return;
    }
    CaptureJourney(*this,Dt);
    if(Age<1.5f || (State.Stage==EJ::Create && FApp::CanEverRender() && Age<5.f))return;
    if(State.Stage==EJ::Settlement && TestPhase<9){TestPhase=9;TestClock=FApp::CanEverRender()?4.f:1.f;return;}
    const bool Recovery=FParse::Param(FCommandLine::Get(),TEXT("DemoRecovery"));
    if(State.Stage==EJ::Settlement && TestPhase==9 && FParse::Param(FCommandLine::Get(),TEXT("MarchCheck")) && TestClock<=0)
    {CheckMarch(Dt);return;}
    if(Recovery && TestPhase>=10)
    {
        auto Press=[&](FKey K){PC->Controls(*W,K);};
        if(TestPhase==10 && State.Stage==EJ::Create)
        {
            if(Slot!=1 || !DescribeSlot().StartsWith(TEXT("Ash"))){Fail(TEXT("slot label"));return;}
            TestPhase=11;Press(EKeys::F11);
            if(!Travelling)Fail(TEXT("manual load"));
        }
        else if(TestPhase==11 && State.Stage==EJ::Threshold)
        {
            if(State.Robed || !State.RobeId.IsEmpty() || State.Identity!=CheckIdentity || State.XP!=85 || State.Claimed || State.Equipped || Won() ||
               !ManualCheckpoint || C->Allowed(Starter::Soul) || State.Gold!=6 || !State.Cache)
            {Fail(TEXT("manual timeline"));return;}
            TestPhase=12;
            if(!Load(false,true))Fail(TEXT("manual retry"));
        }
        else if(TestPhase==12 && State.Stage==EJ::Threshold)
        {
            if(!ManualCheckpoint || C->Life!=100 || C->Mana!=100 || State.XP!=85){Fail(TEXT("manual recovery"));return;}
            TestPhase=13;Menu();
        }
        else if(TestPhase==13 && State.Stage==EJ::Create)
        {
            Press(EKeys::Up);
            if(Slot!=3 || DescribeSlot()!=TEXT("Empty")){Fail(TEXT("select empty slot"));return;}
            Press(Red?EKeys::PageUp:EKeys::PageDown);
            for(auto K:{EKeys::E,EKeys::L,EKeys::M,EKeys::Left,EKeys::Enter})Press(K);
            if(State.Stage!=EJ::Dawn || State.Name!=TEXT("Elm") || State.Identity==CheckIdentity || State.Difficulty!=0 || Learned() || Red==Crimson())
            {Fail(TEXT("second character"));return;}
            TestPhase=14;Menu();
        }
        else if(TestPhase==14 && State.Stage==EJ::Create)
        {
            Press(EKeys::Down);
            if(Slot!=1){Fail(TEXT("reselect original"));return;}
            TestPhase=15;Press(EKeys::F12);
            if(!Travelling)Fail(TEXT("resume original"));
        }
        else if(TestPhase==15 && State.Stage==EJ::Settlement &&
            State.Identity==CheckIdentity && State.Name==TEXT("Ash") && State.XP==205 && State.Gold==21 &&
            State.Claimed && State.Robed && State.Equipped && C->Allowed(Starter::Soul) && !ManualCheckpoint)
            Finish(TEXT("manual timeline retry and two independent characters through settlement"));
        else Fail(TEXT("unexpected character recovery state"));
        return;
    }
    if(Recovery && State.Stage==EJ::Dawn && TestPhase==0 && SceneTime>1.5f)
    {
        TestPhase=-1;
        if(!Load())Fail(TEXT("cinematic restore"));
        return;
    }
    if(TestPhase==-1 && State.Stage==EJ::Dawn && SceneTime>4)
    {
        TestPhase=-5;
        PC->Controls(*W,EKeys::Escape);
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(PC,[this,PC,Stamp=SceneTime](float)
        {
            if(!PC->IsPaused() || SceneTime!=Stamp){Fail(TEXT("Dawn clock pause"));return false;}
            PC->Controls(*W,EKeys::Escape);
            UE_LOG(LogTemp,Display,TEXT("JOURNEY narration pause and resume"));
            return false;
        }),.4f);
        return;
    }
    if((TestPhase==-1 || TestPhase==-5) && State.Stage==EJ::Farm)TestPhase=0;
    if(Recovery && TestPhase==0 && State.Stage==EJ::Ambush && SceneTime>3)
    {
        TestPhase=-3;
        if(!Load() || State.Stage!=EJ::Escort)Fail(TEXT("ambush checkpoint"));
        return;
    }
    if(TestPhase==-3 && State.Stage==EJ::Flight)TestPhase=0;
    if(Recovery && TestPhase==0 && State.Stage==EJ::Fall && SceneTime>.5f)
    {
        TestPhase=-4;
        if(!Load() || State.Stage!=EJ::Flight)Fail(TEXT("fall checkpoint"));
        return;
    }
    if(TestPhase==-4 && State.Stage==EJ::Arrival)TestPhase=0;
    if(Dead)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("InterfaceReview")))
        {
            static float DeathAge=0;
            DeathAge+=Dt;
            if(DeathAge<1)return;
        }
        if(!Recovery || Checks!=1){Fail(TEXT("unexpected death"));return;}
        UE_LOG(LogTemp,Display,TEXT("JOURNEY defeat retry"));Checks=2;PC->Controls(*W,EKeys::Enter);return;
    }
    if(Age>210 || FailedSave || W->GetActorLocation().Z< -1450){Fail(TEXT("timeout, fall or save"));return;}
    if(TestClock>0){TestClock-=Dt;return;}
    TestClock=.12f;
    if(!Learned() && (!C->Available.IsEmpty() || C->Start(0,{Objective(),nullptr}) || C->Equip(0,Starter::Bolt) || C->Mana!=100 || C->Corruption!=0))
    {Fail(TEXT("premature access"));return;}
    if(State.Stage==EJ::Create)
    {
        int Level=FParse::Param(FCommandLine::Get(),TEXT("StoryCheck"))?0:FParse::Param(FCommandLine::Get(),TEXT("HardCheck"))?2:1;
        if(Level!=1)PC->Controls(*W,Level?EKeys::Right:EKeys::Left);
        for(auto K:{EKeys::A,EKeys::S,EKeys::H,EKeys::Tab,EKeys::Right,EKeys::Left,EKeys::Enter})PC->Controls(*W,K);
        if(State.Stage!=EJ::Dawn || State.Name!=TEXT("Ash") || State.Cloth!=1 || State.Difficulty!=Level || Red!=Crimson())Fail(TEXT("creation"));
        return;
    }
    if(StoryLocked())return;
    static TSet<int> Charts;
    if(!StoryLocked() && !Dead && !Combat() && !W->Walking() && !Pack && !Journal && !PC->bMenu && !PC->bBook &&
        (State.Stage==EJ::Farm || State.Stage==EJ::Victory || State.Stage==EJ::Settlement) && !Charts.Contains(int(State.Stage)))
    {
        Charts.Add(int(State.Stage));
        const auto Before=Survey;
        const auto Arm=W->DesiredArm;
        PC->Controls(*W,AtlasKey);
        PC->Controls(*W,EKeys::MouseScrollUp);
        PC->Controls(*W,EKeys::SpaceBar);
        PC->Controls(*W,EKeys::RightMouseButton);
        PC->Controls(*W,EKeys::LeftMouseButton);
        PC->Controls(*W,EKeys::Home);
        if(!Atlas || !PC->IsPaused() || !Dragging || Survey!=Before || W->IsRolling() || W->Walking() || W->DesiredArm!=Arm ||
            C->Active>=0 || Magnify<1.1f || !AtlasOffset.IsNearlyZero())
        {Fail(TEXT("modal atlas"));return;}
        Dragging=false;
        FString Folder;
        bool Capture=FParse::Value(FCommandLine::Get(),TEXT("ReviewDir="),Folder);
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(PC,[this,PC,Folder,Capture,I=0](float)mutable{
            if(Capture && I++==0)
            {
                FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("Chart%02d.png"),int(State.Stage)),true,false);
                return true;
            }
            PC->Controls(*W,EKeys::Escape);
            if(Atlas || PC->IsPaused())Fail(TEXT("atlas resume"));
            else UE_LOG(LogTemp,Display,TEXT("JOURNEY atlas stage %d spans %d modal resume"),int(State.Stage),InkRuns.Num());
            return false;
        }),.18f);
        return;
    }
    static bool CheckedPause=false;
    if(Recovery && !CheckedPause && State.Stage==EJ::Farm && TestPhase==0)
    {
        CheckedPause=true;
        TestPhase=-2;
        PC->Controls(*W,EKeys::Escape);
        if(!PC->bMenu || !PC->IsPaused()){Fail(TEXT("demo pause"));return;}
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(PC,[this,PC,Stamp=Clock](float)
        {
            PC->Controls(*W,EKeys::E);PC->Controls(*W,EKeys::SpaceBar);
            if(!PC->IsPaused() || Clock!=Stamp || W->IsRolling() || State.Stage!=EJ::Farm)
            {Fail(TEXT("demo pause freeze"));return false;}
            PC->Controls(*W,EKeys::Escape);
            if(PC->bMenu || PC->IsPaused())Fail(TEXT("demo unpause"));
            else UE_LOG(LogTemp,Display,TEXT("JOURNEY pause freeze and resume verified"));
            return false;
        }),.35f);
        return;
    }
    if(TestPhase==-2)TestPhase=0;
    if(State.Stage==EJ::Farm && FParse::Param(FCommandLine::Get(),TEXT("InterfaceReview")))
    {
        static bool Reviewed=false;
        if(!Reviewed)
        {
            if(!Journal)
            {
                auto* Page=PC->Presentation.Get();
                if(!Page || !Page->Covers(Page->Screen*.5+FVector2D(Page->Screen.X*.5-156*Page->Scale(Page->Screen),-307*Page->Scale(Page->Screen))))
                {Fail(TEXT("minimap mouse capture"));return;}
                PC->Controls(*W,EKeys::F);
                if(!Journal)Fail(TEXT("journal open"));
                TestClock=.75f;return;
            }
            PC->Controls(*W,EKeys::Escape);
            if(Journal || PC->bMenu){Fail(TEXT("journal close"));return;}
            Reviewed=true;
            UE_LOG(LogTemp,Display,TEXT("JOURNEY journal and minimap hit test pass"));
        }
    }
    if(State.Stage==EJ::Arrival)
    {
        if(R->bVale || C->Life!=FallHP || !C->Slots.IsValidIndex(0) || W->GetActorLocation().Z<40){Fail(TEXT("arrival"));return;}
        if(TestPhase==0)
        {
            PC->Controls(*W,EKeys::F3);R->Select(2);
            if(!C->Available.IsEmpty() || !W->Dodge({-6450,-1110,0})){Fail(TEXT("entry dodge"));return;}
            TestPhase=1;return;
        }
        if(W->IsRolling() || W->Walking())return;
        if(FVector::Dist2D(W->GetActorLocation(),Objective())>75)
        {
            if(!W->Route(Objective()))Fail(TEXT("antechamber path"));
        }
        else PC->Controls(*W,EKeys::E);
        return;
    }
    if(Learned() && !Escaped() && (C->Available.Num()!=1 || C->Slots[0]!=StarterId() || C->Equip(1,StarterId()) || C->Allowed(Red?Starter::Bolt:Starter::Drain) ||
        C->Allowed(Starter::Soul) || C->Corruption!=0 || R->BondId!=(Red?2:0) || C->Start(4,{Objective(),nullptr})))
    {Fail(TEXT("spell restriction"));return;}
    if(State.Stage==EJ::First && TestPhase==1)
    {
        if(FApp::CanEverRender() && R->Units.Num())
        {
            FVector2D Pixel;
            FVector Hit;
            AActor* Object=nullptr;
            auto* Enemy=R->Units[0].Get();
            bool Picked=PC->ProjectWorldLocationToScreen(Enemy->GetActorLocation(),Pixel) &&
                PC->AtScreen(Pixel,Hit,Object) && Object==Enemy;
            UE_LOG(LogTemp,Display,TEXT("JOURNEY projected creature pick %d"),Picked);
        }
        PC->Controls(*W,EKeys::J);PC->Controls(*W,EKeys::K);
        PC->Controls(*W,EKeys::Tab);
        if(!PC->bBook || !HiddenTips || !LessFlash){Fail(TEXT("book and assistance"));return;}
        PC->Binding=0;
        PC->Controls(*W,EKeys::E);
        if(PC->Binding!=0){Fail(TEXT("reserved interaction"));return;}
        PC->Controls(*W,EKeys::MiddleMouseButton);
        C->LoadKeys();
        if(PC->Binding!=-1 || C->Keys[0]!=EKeys::MiddleMouseButton){Fail(TEXT("save binding"));return;}
        PC->Binding=0;
        PC->Controls(*W,EKeys::RightMouseButton);PC->Controls(*W,EKeys::Escape);
        PC->Controls(*W,EKeys::J);
        if(!Recovery)PC->Controls(*W,EKeys::K);
        if(PC->bBook || HiddenTips || LessFlash!=Recovery || C->Keys[0]!=EKeys::RightMouseButton)
        {Fail(TEXT("restore bindings and assistance"));return;}
        UE_LOG(LogTemp,Display,TEXT("JOURNEY key roundtrip, reserved input, hints and reduced effects %d"),LessFlash);
    }
    if(State.Stage==EJ::First && TestPhase==1)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("DemoRecovery")))
        {
            C->Mana=0;
            GrantMana(7);GrantMana(100);
            if(!FMath::IsNearlyEqual(C->Mana,ManaLimit) || FightRegen>=PeaceRegen){Fail(TEXT("shared cap"));return;}
            Gains.Reset();C->Mana=0;
        }
        if(Red)
        {
            auto* Unit=R->Units[0].Get();
            FMark Aim{Unit->GetActorLocation(),Unit};
            C->Mana=C->MaxMana;
            if(C->Start(0,Aim) || C->Start(0,{Aim.Point,nullptr}) || C->Mana!=C->MaxMana || C->Life!=FallHP)
            {Fail(TEXT("distant or empty target"));return;}
            Gains.Reset();C->Mana=0;
            if(C->Start(0,Aim) || C->Mana!=0 || C->Life!=FallHP){Fail(TEXT("unfunded channel"));return;}
            TestPhase=2;return;
        }
        if(C->Library[0].Cost!=0 || C->Library[0].Recharge!=0 ||
           C->Validate(EAim::Direction,1400,{{-5910,1120,0},nullptr}) ||
           !C->Start(0,{{-6330,100,0},nullptr})){Fail(TEXT("resource or LOS"));return;}
        TestPhase=2;return;
    }
    if(Red && State.Stage==EJ::First && TestPhase==2)
    {
        const float Cost=C->Library[Starter::Drain].Cost;
        if(C->Mana<Cost*2)return;
        auto* Unit=R->Units[0].Get();
        FMark Aim{Unit->GetActorLocation(),Unit};
        if(FVector::Dist2D(Aim.Point,W->GetActorLocation())>940)
        {
            if(!W->Walking() && !W->Route({-5170,0,0}))Fail(TEXT("channel approach"));
            return;
        }
        const float MP=C->Mana;
        // Test-only opaque barrier blocks a real trace. It has no navigation or pawn collision.
        auto* Wall=NewObject<UBoxComponent>(R);
        Wall->SetCanEverAffectNavigation(false);
        Wall->SetBoxExtent({14,145,140});
        Wall->SetCollisionObjectType(ECC_WorldStatic);
        Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Wall->SetCollisionResponseToAllChannels(ECR_Block);
        Wall->SetWorldLocation((W->GetActorLocation()+Aim.Point)*.5);
        Wall->RegisterComponent();
        const bool Obstructed=!C->Start(0,Aim);
        Wall->DestroyComponent();
        if(!Obstructed || C->Mana!=MP || !C->Start(0,Aim) || !FMath::IsNearlyEqual(C->Mana,MP-Cost))
        {Fail(TEXT("channel LOS or investment"));return;}
        FInputKeyEventArgs Up;Up.Key=C->Keys[0];Up.Event=IE_Released;
        PC->InputKey(Up);
        if(C->Active>=0 || State.DrainMastery || Unit->Life!=Unit->MaxLife || DrainTarget.IsValid() ||
           !FMath::IsNearlyEqual(C->Mana,MP-Cost) || C->Cool[Starter::Drain]!=0)
        {Fail(TEXT("release cancellation"));return;}
        UE_LOG(LogTemp,Display,TEXT("JOURNEY Drain range, empty mark, LOS, zero mana, combat regen, investment and release passed"));
        TestPhase=3;return;
    }
    if(!Red && State.Stage==EJ::First && TestPhase==2 && FParse::Param(FCommandLine::Get(),TEXT("DemoRecovery")))
    {
        if(CastLock>0)return;
        if(C->Mana>1 || State.BoltMastery){Fail(TEXT("miss gain"));return;}
        TestPhase=3;
    }
    if(State.Stage==EJ::First && W->GetActorLocation().X<-5240)
    {
        if(!W->Walking() && !W->Route({-5170,0,0}))Fail(TEXT("catacomb path"));
        return;
    }
    if(State.Stage==EJ::Seal)
    {
        if(!(Red?State.DrainMastery:State.BoltMastery) || State.XP!=25 || (!Red && C->Mana<HitMana) || (TestPhase<4 && C->Active!=-1) || C->Life>C->MaxLife || C->Mana>C->MaxMana){Fail(TEXT("kill accounting"));return;}
        if(Combat() || !Sigil.IsValid()){Fail(TEXT("seal state"));return;}
        if(W->Walking())return;
        static const FVector Route[]={{-4500,0,0},{-4500,2160,0},{-4500,0,0},{-2400,0,0},{-2400,-1940,0},{-2400,0,0}};
        if(Tour<UE_ARRAY_COUNT(Route))
        {
            auto Target=Route[Tour];
            if(FVector::Dist2D(W->GetActorLocation(),Target)>60)
            {
                if(!W->Route(Target))Fail(FString::Printf(TEXT("side route %d"),Tour));
                return;
            }
            if(Tour==1 || Tour==4)PC->Controls(*W,EKeys::E);
            UE_LOG(LogTemp,Display,TEXT("JOURNEY crypt stop %d"),Tour);
            ++Tour;return;
        }
        if(!State.Cache || !State.Vault || State.Phials!=1){Fail(TEXT("side chambers"));return;}
        if(Red)
        {
            static int Mastery=0;
            static float Life=0;
            if(TestPhase<4)
            {
                Mastery=State.DrainMastery;Life=C->Life;
                if(!C->Start(0,{Sigil->GetActorLocation(),Sigil.Get()})){Fail(TEXT("organism start"));return;}
                TestPhase=4;return;
            }
            if(State.DrainMastery!=Mastery || Life!=C->Life || State.Gold!=6 || !Gate.IsValid())
            {Fail(TEXT("organism farming"));return;}
            if(TestPhase==4 && DrainElapsed>.52f)
            {
                PC->Controls(*W,EKeys::Escape);
                if(C->Active>=0 || DrainElapsed!=0 || PC->bMenu){Fail(TEXT("seal cancellation"));return;}
                UE_LOG(LogTemp,Display,TEXT("JOURNEY Drain organism interrupted, seal intact, no healing or mastery"));
                TestPhase=5;return;
            }
            if(TestPhase==5 && C->Active<0 && !C->Start(0,{Sigil->GetActorLocation(),Sigil.Get()}))Fail(TEXT("organism retry"));
            return;
        }
        if(TestPhase<5)
        {
            if(C->Start(0,{{-2220,510,0},nullptr}))TestPhase=5;
            return;
        }
        if(State.Gold!=6 || !Gate.IsValid()){Fail(TEXT("seal retry"));return;}
        C->Start(0,{Sigil->GetActorLocation(),Sigil.Get()});return;
    }
    if(State.Stage==EJ::Threshold)
    {
        if(State.XP!=85 || Sigil.IsValid() || Gate.IsValid() || !State.Cache){Fail(TEXT("gallery"));return;}
        if(Recovery && Checks==0)
        {
            extern bool JourneyRecoveryProof(UDemoJourney&);
            if(!Save(State.Stage,true) || !JourneyRecoveryProof(*this)){Fail(TEXT("record proof"));return;}
            Checks=1;
        }
        if(Recovery && Checks==2)
        {
            if(C->Life!=100 || C->Mana!=100 || State.Tonics!=1 || R->Units.Num()>0 || State.XP!=85){Fail(TEXT("defeat rollback"));return;}
            Checks=3;
        }
        if(W->Walking())return;
        if(FVector::Dist2D(W->GetActorLocation(),Objective())>80)W->Route(Objective());
        else PC->Controls(*W,EKeys::E);
        return;
    }
    if(State.Stage==EJ::Stag)
    {
        if(!Gate.IsValid() || Won() || !Boss.IsValid()){Fail(TEXT("boss gate"));return;}
        if(Recovery && Checks==1 && TestPhase!=7)
        {
            if(Boss->Life==Boss->MaxLife && C->Start(0,{Boss->GetActorLocation(),Boss.Get()}))return;
            if(Boss->Life<Boss->MaxLife){TestPhase=7;Load();}return;
        }
        if(Recovery && Checks==1)
        {
            if(Save(State.Stage,true) || C->Equip(0,0)){Fail(TEXT("combat save or swap"));return;}
            if(State.Tonics)PC->Controls(*W,EKeys::H);
            return;
        }
        if(Pattern<4 && Boss->Life<135)
        {
            if(Red && C->Active==Starter::Drain)C->Interrupt();
            return;
        }
    }
    if(State.Stage==EJ::Victory)
    {
        if(!Won() || Gate.IsValid() || State.XP!=205 || Pattern<4){Fail(TEXT("victory"));return;}
        if(Recovery && Checks==3){Checks=4;Load();return;}
        if(!State.Claimed)
        {
            if(Recovery && (Checks!=4 || Boss.IsValid() || Combat())){Fail(TEXT("boss respawn"));return;}
            PC->Controls(*W,EKeys::E);
            int Gold=State.Gold;PC->Controls(*W,EKeys::E);
            PC->Controls(*W,EKeys::Q);
            if(!State.Claimed || Gold!=State.Gold || !State.Equipped || C->Allowed(Starter::Soul)){Fail(TEXT("reward"));return;}
        }
        if(WaitingRobe())
        {
            if(!Stand.IsValid()){Fail(TEXT("missing robe stand"));return;}
            if(FVector::Dist2D(W->GetActorLocation(),Objective())>144)
            {
                if(!W->Walking() && !W->Route(Floor(Objective())))Fail(TEXT("robe path"));
                return;
            }
            W->StopRoute();PC->Controls(*W,EKeys::E);
            if(!State.Robed || WaitingRobe() || Stand.IsValid() || !State.Equipped){Fail(TEXT("robe pickup"));return;}
            PC->Controls(*W,EKeys::I);PC->Controls(*W,EKeys::B);
            if(State.Robed || WaitingRobe()){Fail(TEXT("robe unequip"));return;}
            PC->Controls(*W,EKeys::B);PC->Controls(*W,EKeys::I);
            if(!State.Robed || !State.Equipped){Fail(TEXT("robe equip"));return;}
            return;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("CryptReview")) && !PackReview)
        {
            if(!Pack){PC->Controls(*W,EKeys::I);TestClock=.67f;return;}
            PC->Controls(*W,EKeys::I);PackReview=true;
        }
        if(!W->Walking() && !W->Route(Objective()))Fail(TEXT("ascent path"));
        return;
    }
    if(State.Stage==EJ::Settlement)
    {
        if(!FriendNPC.IsValid() || FVector::Dist2D(W->GetActorLocation(),FVector(800,416,0))>145 || !Escaped() || !Won())
        {Fail(TEXT("missing resident"));return;}
        if(Recovery)
        {
            CheckIdentity=State.Identity;
            TestPhase=10;
            for(auto K:{EKeys::Escape,EKeys::Down,EKeys::Down,EKeys::Enter})PC->Controls(*W,K);
            if(!Travelling)Fail(TEXT("return to characters"));
            return;
        }
        Finish(TEXT("creation through resident"));return;
    }
    if(State.Stage==EJ::Surface && TestPhase==8)
    {
        static const FVector Stops[]={{2915,713,0},{2825,712,0},{2600,500,0},{2255,93,0},{1995,-87,0},{1550,-80,0},{1300,100,0},{800,416,0}};
        if(W->Walking())return;
        if(Checks>=UE_ARRAY_COUNT(Stops)){PC->Controls(*W,EKeys::E);return;}
        FVector P=Stops[Checks];
        if(FVector::Dist2D(W->GetActorLocation(),P)<55)
        {
            UE_LOG(LogTemp,Display,TEXT("JOURNEY surface landmark %d"),Checks);
            ++Checks;
        }
        else W->Route(Floor(P));
        return;
    }
    if(State.Stage==EJ::Surface)
    {
        if(!State.Robed || State.RobeId!=TEXT("AccursedMantle01") || !R->bVale || !Won() || !Escaped() || !C->Allowed(Starter::Soul) || !C->Equip(3,Starter::Soul)){Fail(TEXT("escape access"));return;}
        PC->Controls(*W,EKeys::Q);
        if(C->Slots.Contains(Starter::Soul) || C->Allowed(Starter::Soul) || !C->Allowed(StarterId()) || C->Corruption!=0){Fail(TEXT("revocation"));return;}
        PC->Controls(*W,EKeys::Q);
        if(!C->Allowed(Starter::Soul) || !FriendNPC.IsValid()){Fail(TEXT("settlement load"));return;}
        TestPhase=8;Checks=0;return;
    }
    if(State.Stage==EJ::Gallery && W->GetActorLocation().X<-748)
    {
        if(!W->Walking())W->Route({-645,0,0});return;
    }
    if(Combat())
    {
        if(Red && C->Active==Starter::Drain)return;
        for(auto& U:R->Units)if(U->Life>0)
        {
            if(Red && C->Mana<C->Library[Starter::Drain].Cost)return;
            if(!C->Start(0,{U->GetActorLocation(),U.Get()}) && CastLock<=0 && !W->Walking())
                W->Route(Floor(U->GetActorLocation()));
            break;
        }
        return;
    }
    if(W->Walking() || W->IsRolling())return;
    if(FVector::Dist2D(W->GetActorLocation(),Objective())>75)
    {
        if(!HasGuide){Fail(TEXT("missing opening waypoint"));return;}
        const FVector Goal=GuidePath.Last();
        if(!PC->GroundOrder(*W,Goal,false) || !PC->Following || PC->GroundOrder(*W,Goal,true))
        {Fail(TEXT("ground command or drag deadband"));return;}
        PC->Following=false; // release retains the last valid destination
    }
    else if(State.Stage==EJ::Farm || State.Stage==EJ::Request)PC->Controls(*W,EKeys::E);
}
