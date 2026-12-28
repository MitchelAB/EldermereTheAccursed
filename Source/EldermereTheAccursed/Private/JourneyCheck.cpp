#include "DemoJourney.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "Engine/GameViewportClient.h"
#include "HAL/IConsoleManager.h"
#include "Animation/SkeletalMeshActor.h"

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
        if(Journey.Age<.65f || (Step==EJourney::Ambush && Journey.SceneTime<5.83f) ||
            (Step==EJourney::Fall && Journey.SceneTime<.78f) || (Step==EJourney::Dawn && Journey.SceneTime<3.3f) ||
            (Step==EJourney::Stag && Journey.Windup<=0))return;
        int Id=int(Step);
        if(Step==EJourney::Surface && Journey.Checks==3)Id=20;
        if(Step==EJourney::Surface && Journey.Checks==6)Id=21;
        if(!Saved.Contains(Id) && !FScreenshotRequest::IsScreenshotRequested())
        {
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Journey%02d.png"),Id),false,false);
            Saved.Add(Id);
        }
        return;
    }
    const double Now=FPlatformTime::Seconds();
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
void UDemoJourney::Check(float Dt)
{
    using EJ=EJourney;
    auto* PC=Cast<AGroundsPC>(W->GetController());
    if(!PC)return;
    if(FailedSave){Fail(TEXT("write"));return;}
    CaptureJourney(*this,Dt);
    if(Age<1.5f)return;
    if(State.Stage==EJ::Settlement && TestPhase<9){TestPhase=9;TestClock=1;return;}
    const bool Recovery=FParse::Param(FCommandLine::Get(),TEXT("DemoRecovery"));
    if(Recovery && State.Stage==EJ::Dawn && TestPhase==0 && Age>3)
    {
        TestPhase=-1;
        if(!Load())Fail(TEXT("cinematic restore"));
        return;
    }
    if(TestPhase==-1 && State.Stage==EJ::Farm)TestPhase=0;
    if(Dead)
    {
        if(!Recovery || Checks!=1){Fail(TEXT("unexpected death"));return;}
        UE_LOG(LogTemp,Display,TEXT("JOURNEY defeat retry"));Checks=2;PC->Controls(*W,EKeys::Enter);return;
    }
    if(Age>155 || FailedSave || W->GetActorLocation().Z< -1450){Fail(TEXT("timeout, fall or save"));return;}
    if(TestClock>0){TestClock-=Dt;return;}
    TestClock=.12f;
    if(!Learned() && (!C->Available.IsEmpty() || C->Start(0,{Objective(),nullptr}) || C->Equip(0,Starter::Bolt) || C->Mana!=100 || C->Corruption!=0))
    {Fail(TEXT("premature access"));return;}
    if(State.Stage==EJ::Create)
    {
        for(auto K:{EKeys::A,EKeys::S,EKeys::H,EKeys::Tab,EKeys::Right,EKeys::Left,EKeys::Enter})PC->Controls(*W,K);
        if(State.Stage!=EJ::Dawn || State.Name!=TEXT("Ash") || State.Cloth!=1 || State.Difficulty!=1)Fail(TEXT("creation"));
        return;
    }
    if(StoryLocked())return;
    if(State.Stage==EJ::Arrival)
    {
        if(R->bVale || C->Life!=FallHP || !C->Slots.IsValidIndex(0) || W->GetActorLocation().Z<40){Fail(TEXT("arrival"));return;}
        if(TestPhase==0)
        {
            PC->Controls(*W,EKeys::F3);R->Select(2);
            if(!C->Available.IsEmpty() || !W->Dodge({-1050,-970,0})){Fail(TEXT("entry dodge"));return;}
            TestPhase=1;return;
        }
        if(!W->IsRolling())PC->Controls(*W,EKeys::E);
        return;
    }
    if(Learned() && !Escaped() && (C->Available.Num()!=1 || C->Slots[0]!=Starter::Bolt || C->Equip(1,Starter::Bolt) ||
        C->Allowed(Starter::Soul) || C->Corruption!=0 || R->BondId!=0 || C->Start(4,{Objective(),nullptr})))
    {Fail(TEXT("spell restriction"));return;}
    if(State.Stage==EJ::First && TestPhase==1)
    {
        PC->Controls(*W,EKeys::J);PC->Controls(*W,EKeys::K);
        if(!HiddenTips || !LessFlash || !C->Bind(0,EKeys::MiddleMouseButton) || C->Keys[0]!=EKeys::MiddleMouseButton || !C->Bind(0,EKeys::RightMouseButton))
        {Fail(TEXT("readability and rebind"));return;}
        PC->Controls(*W,EKeys::J);PC->Controls(*W,EKeys::K);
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
        if(C->Library[0].Cost!=0 || C->Library[0].Recharge!=0 ||
           C->Validate(EAim::Direction,1400,{{240,-920,0},nullptr}) ||
           !C->Start(0,{{-1120,-1300,0},nullptr})){Fail(TEXT("resource or LOS"));return;}
        TestPhase=2;return;
    }
    if(State.Stage==EJ::First && TestPhase==2 && FParse::Param(FCommandLine::Get(),TEXT("DemoRecovery")))
    {
        if(CastLock>0)return;
        if(C->Mana>1 || State.BoltMastery){Fail(TEXT("miss gain"));return;}
        TestPhase=3;
    }
    if(State.Stage==EJ::Seal)
    {
        if(!State.BoltMastery || State.XP!=25 || C->Mana<HitMana){Fail(TEXT("kill accounting"));return;}
        if(Combat() || !Sigil.IsValid()){Fail(TEXT("seal state"));return;}
        if(!State.Cache)
        {
            FVector Altar(-1540,1164,162);
            if(W->Walking())return;
            if(FVector::Dist2D(W->GetActorLocation(),Altar)>60)W->Route(Altar);
            else PC->Controls(*W,EKeys::E);
            return;
        }
        if(W->Walking())return;
        if(FVector::Dist2D(W->GetActorLocation(),FVector(-470,0,0))>65){W->Route({-470,0,0});return;}
        if(TestPhase<5)
        {
            if(C->Start(0,{{-300,610,0},nullptr}))TestPhase=5;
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
        if(Pattern<4 && Boss->Life<135)return;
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
        if(!W->Walking())W->Route(Objective());
        return;
    }
    if(State.Stage==EJ::Settlement)
    {
        if(!FriendNPC.IsValid() || FVector::Dist2D(W->GetActorLocation(),FVector(800,416,0))>145 || !Escaped() || !Won())
        {Fail(TEXT("missing resident"));return;}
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
        if(!R->bVale || !Won() || !Escaped() || !C->Allowed(Starter::Soul) || !C->Equip(3,Starter::Soul)){Fail(TEXT("escape access"));return;}
        PC->Controls(*W,EKeys::Q);
        if(C->Slots.Contains(Starter::Soul) || C->Allowed(Starter::Soul) || !C->Allowed(Starter::Bolt) || C->Corruption!=0){Fail(TEXT("revocation"));return;}
        PC->Controls(*W,EKeys::Q);
        if(!C->Allowed(Starter::Soul) || !FriendNPC.IsValid()){Fail(TEXT("settlement load"));return;}
        TestPhase=8;Checks=0;return;
    }
    if(State.Stage==EJ::Gallery && W->GetActorLocation().X<245)
    {
        if(!W->Walking())W->Route({325,0,0});return;
    }
    if(Combat())
    {
        for(auto& U:R->Units)if(U->Life>0)
        {
            if(!C->Start(0,{U->GetActorLocation(),U.Get()}) && CastLock<=0 && !W->Walking())
                W->Route(Floor(U->GetActorLocation()));
            break;
        }
        return;
    }
    if(W->Walking() || W->IsRolling())return;
    if(FVector::Dist2D(W->GetActorLocation(),Objective())>75)W->Route(Floor(Objective()));
    else if(State.Stage==EJ::Farm || State.Stage==EJ::Request)PC->Controls(*W,EKeys::E);
}
