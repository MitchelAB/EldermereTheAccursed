#include "TrialRange.h"
#include "Grounds.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "NiagaraSystem.h"
#include "UnrealClient.h"
#include "HAL/IConsoleManager.h"
using namespace Starter;

static void Capture(const TCHAR* Title)
{
    FString Root;
    if(FApp::CanEverRender() && FParse::Value(FCommandLine::Get(),TEXT("ReviewDir="),Root))
        FScreenshotRequest::RequestScreenshot(Root/(FString(Title)+TEXT(".png")),true,false);
}
static FMark On(AActor* A){return {A->GetActorLocation(),A};}

void ATrialRange::Verify(float Dt)
{
    Wait+=Dt;
    static int ReelFrame=0;
    FString Dir;
    if(Proof>0 && FParse::Value(FCommandLine::Get(),TEXT("ReelDir="),Dir) && (++ReelFrame%2)==0)
        FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("clip%04d.png"),ReelFrame/2),true,false);
    auto Expect=[this](bool Ok,const TCHAR* What)
    {
        UE_LOG(LogTemp,Display,TEXT("TRIAL %s %d %s"),Ok?TEXT("ok"):TEXT("FAIL"),Proof,What);
        if(!Ok)
        {
            UE_LOG(LogTemp,Error,TEXT("TRIAL FAIL %s hp %.2f mana %.2f units %d reason %s"),What,C->Life,C->Mana,Units.Num(),*C->Hint);
            bVerify=false;
            FPlatformMisc::RequestExitWithStatus(false,1);
        }
        return Ok;
    };
    auto Go=[this](){++Proof;Wait=0;};
    if(Wait>15){Expect(false,TEXT("timeout"));return;}
    auto* PC=CastChecked<AGroundsPC>(Hero->GetController());
    if(Proof==0 && Wait>2)
    {
        int Count=0;
        Freeze=true;C->Regen=0;Numbers=true;
        for(int B=0;B<3;++B)
        {
            Select(B);
            for(auto Id:C->Available)
            {
                if(!Expect(C->Allowed(Id) && C->Slots.Contains(Id),*C->Library[Id].Label))return;
                ++Count;
            }
            int Bad=B==0?Lance:Gravity;
            C->Available.Add(Bad);
            C->Slots[3]=Bad;
            if(!Expect(!C->Equip(0,Bad) && !C->Start(3,On(Units[0])) && !C->Allowed(37),TEXT("forced gear and NPC denied")))return;
            Select(B);
            if(!Expect(!C->Allowed(Bad) && C->Slots[3]<0,TEXT("profile reload restriction")))return;
        }
        if(!Expect(Count==8 && Fx.Num()==18 && Fx.FilterByPredicate([](auto& X){return X!=nullptr;}).Num()==16 && Units[1]->Beast->GetSkeletalMeshAsset()
            && !Units[1]->Clips.Contains(nullptr),TEXT("eight acquisitions, sixteen systems, animated beast")))return;
        Select(0);
        Hero->DesiredArm=1430;
        SetCorruption(75);
        Go();
    }
    else if(Proof==1 && Wait>.75f)
    {
        PC->bBook=true;Capture(TEXT("Book"));Go();
    }
    else if(Proof==2 && Wait>.28f)
    {
        PC->bBook=false;
        if(!Expect(C->Start(0,On(Units[0])) && !C->Start(0,On(Units[0])),TEXT("void cooldown")))return;
        Go();
    }
    else if(Proof==3 && Wait>.22f){Capture(TEXT("Void"));Go();}
    else if(Proof==4 && Wait>.58f)
    {
        if(!Expect(Units[0]->Life<Units[0]->MaxLife && C->Start(2,On(Units[0])) && Units[0]->Disrupted>0,TEXT("bolt impact and disruptive Soul")))return;
        SetCorruption(0);
        Subject=Unit({-630,210,0});
        Subject->Life=1;
        C->Mana=40;
        if(!Expect(C->Start(0,On(Subject.Get())),TEXT("kill shot")))return;
        Go();
    }
    else if(Proof==5 && Wait>.6f)
    {
        if(!Expect(Subject->Life<=0 && C->Mana==40-C->Library[Bolt].Cost+Hunger,TEXT("Void Hunger")))return;
        if(!Expect(!C->Start(1,On(Stones[2])) && C->Start(1,On(Stones[0])),TEXT("puzzle safety and light prop")))return;
        Sample=-1;
        Go();
    }
    else if(Proof==6 && Wait>.16f)
    {
        C->Restore();
        Sample=Stones[0]->GetVelocity().Size();
        UE_LOG(LogTemp,Display,TEXT("TRIAL light %s speed %.1f"),*Stones[0]->GetActorLocation().ToString(),Sample);
        Capture(TEXT("Gravity"));
        if(!Expect(FVector::Dist2D(Stones[0]->GetActorLocation(),FVector(-1050,70,0))>75 && C->Start(1,On(Stones[1])),TEXT("Chaos displacement and heavy pull")))return;
        Go();
    }
    else if(Proof==7 && Wait>.16f)
    {
        UE_LOG(LogTemp,Display,TEXT("TRIAL speed light %.1f heavy %.1f"),Sample,Stones[1]->GetVelocity().Size());
        if(!Expect(Stones[1]->GetVelocity().Size()<Sample && C->ManaCost(Gravity,On(Stones[0]))<C->ManaCost(Gravity,On(Stones[1])),TEXT("mass affects cost and speed")))return;
        Select(2);
        C->Life=55;
        SetCorruption(100);
        if(!Expect(C->Start(0,On(Units[0])) && C->Life==55-BloodToll && C->Mana==100-C->Library[Lance].Cost,TEXT("high Blood charge")))return;
        Go();
    }
    else if(Proof==8 && Wait>.25f){Capture(TEXT("Blood"));Go();}
    else if(Proof==9 && Wait>.52f)
    {
        if(!Expect(C->Life>55-BloodToll && C->Start(1,On(Units[0])),TEXT("Forbidden Vitality and Sovereign Soul")))return;
        Select(1);
        if(!Expect(C->Start(1,On(Unit({-850,-655,0}))),TEXT("Shadow Lash")))return;
        Go();
    }
    else if(Proof==10 && Wait>.31f)
    {
        if(!Expect(Units.Last()->Life<BeastLife && C->Start(2,On(Units[0])) && Units[0]->Decay>0,TEXT("lash damage and decaying Soul")))return;
        if(!Expect(C->Start(0,{FVector(-840,145,0),nullptr}),TEXT("direct raise")))return;
        Go();
    }
    else if(Proof==11 && Wait>1.5f && Sample>=0){Capture(TEXT("Servant"));Sample=-1;}
    else if(Proof==11 && Wait>1.9f)
    {
        Pet=Units.Last();
        if(!Expect(Used()==1 && Pet->Power>C->Library[Raise].Power && Pet->Life>72 && Pet->Pieces.Num()==9,TEXT("Death's Servant")))return;
        Sample=Pet->MaxLife;
        Subject=Units[3];
        Strike(-1,*Subject,500);
        C->Restore();
        if(!Expect(!C->Start(0,On(Subject.Get())),TEXT("capacity enforced")))return;
        Dismiss();
        if(!Expect(!Used() && C->Start(0,On(Subject.Get())),TEXT("dismiss then raise remains")))return;
        Go();
    }
    else if(Proof==12 && Wait>1)
    {
        Pet=Units.Last();
        if(!Expect(Used()==2 && Pet->Life>Sample && !Subject.IsValid(),TEXT("stronger and consumes one corpse")))return;
        Freeze=false;
        Hero->SetActorLocation({315,-540,92});
        God=true;
        Go();
    }
    else if(Proof==13 && Wait>1)
    {
        if(Pet.IsValid() && Pet->GetActorLocation().X>50 && FVector::Dist2D(Pet->GetActorLocation(),Hero->GetActorLocation())<280)
        {
            Subject=Unit(Hero->GetActorLocation()+FVector(100,-230,-90));
            Go();
        }
        else if(Wait>6)Expect(false,TEXT("follow around doorway"));
    }
    else if(Proof==14 && Wait>.6f)
    {
        if(Subject->Life>=BeastLife && Wait<4)return;
        UE_LOG(LogTemp,Display,TEXT("TRIAL ally %s hp %.1f enemy %s hp %.1f"),Pet.IsValid()?*Pet->GetActorLocation().ToString():TEXT("lost"),Pet.IsValid()?Pet->Life:0,*Subject->GetActorLocation().ToString(),Subject->Life);
        if(!Expect(Subject->Life<BeastLife,TEXT("follow around doorway and attack")))return;
        Capture(TEXT("Battle"));
        Proof=20;Wait=0;
    }
    else if(Proof==20 && Wait>.18f)
    {
        Proof=14;
        Strike(-1,*Pet,600);
        if(!Expect(!Used(),TEXT("destruction frees capacity")))return;
        God=false;
        C->Life=1;
        Go();
    }
    else if(Proof==15 && Wait>2 && Deaths>0 && C->Life>0)
    {
        if(!Expect(C->Life==C->MaxLife && Used()==0,TEXT("death resets isolated court")))return;
        UE_LOG(LogTemp,Display,TEXT("TRIAL PASS three bonds"));
        bVerify=false;
        FPlatformMisc::RequestExit(false);
    }
}
void ATrialRange::Profile(float Dt)
{
    const double Now=FPlatformTime::Seconds();
    Wait+=Dt;
    if(Proof==0)
    {
        Select(1);God=true;Numbers=true;C->Regen=80;
        Unit({-920,20,0},1);Unit({-460,-205,0},1);
        Wave();Wave();
        Hero->DesiredArm=1070;
        ++Proof;
    }
    Sample-=Dt;
    if(Sample<=0)
    {
        Sample=.78f;
        APracticeUnit* Foe=nullptr;
        for(auto& U:Units)if(!U->Load && !U->bDummy && U->Life>0 && FVector::Dist2D(U->GetActorLocation(),Hero->GetActorLocation())<840){Foe=U;break;}
        if(!Foe)Wave();
        else
        {
            C->Start(1,On(Foe));
            C->Start(2,On(Foe));
        }
        if(!Used())Unit({-780,-150,0},1);
    }
    if(Wait<5){LastFrame=Now;return;}
    if(LastFrame>0)Frames.Add((Now-LastFrame)*1000.);
    LastFrame=Now;
    // Capture is kept out of the sampling interval to avoid PNG readback stalls.
    if(Wait<25)return;
    double Sum=0;int Missed=0;
    for(double X:Frames){Sum+=X;Missed+=X>1000./60;}
    Frames.Sort();
    auto Var=[](const TCHAR* Name){auto* V=IConsoleManager::Get().FindConsoleVariable(Name);return V?V->GetFloat():-1.f;};
    auto Size=GetWorld()->GetGameViewport()->Viewport->GetSizeXY();
    UE_LOG(LogTemp,Display,TEXT("TRIAL PASS perf %dx%d scale %.0f AA %.0f frames %d seconds %.2f FPS %.2f mean %.2f median %.2f p95 %.2f p99 %.2f max %.2f ms late %d casts %d"),
        Size.X,Size.Y,Var(TEXT("r.ScreenPercentage")),Var(TEXT("r.AntiAliasingMethod")),Frames.Num(),Sum*.001,Frames.Num()*1000./Sum,Sum/Frames.Num(),
        Frames[Frames.Num()/2],Frames[int(Frames.Num()*.95)],Frames[int(Frames.Num()*.99)],Frames.Last(),Missed,C->Releases);
    bMeasure=false;
    FPlatformMisc::RequestExit(false);
}
