#include "DemoJourney.h"
#include "Crossing.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "ValeMarch.h"
#include "UnrealClient.h"
#include "Containers/Ticker.h"
using namespace CrossingData;
// Opt-in only through IsCheck and a fresh Route- UserDir. Exercise the same requests as gameplay.
void UDemoJourney::CheckRoad(float Dt)
{
    if(Age<1 || Travelling || Dead)return;
    auto* PC=Cast<AGroundsPC>(W->GetController());
    auto& T=State.Road;
    static float Timer=0;
    if((Timer-=Dt)>0)return;
    Timer=.14f;
    static int Last=-1;
    static double Start=0;
    if(TrialStep!=Last)
    {
        Last=TrialStep;Start=Age;
        UE_LOG(LogTemp,Display,TEXT("CROSS step %d cart %d talk %d offered %d xp %d"),TrialStep,T.Cart,Talk,T.Offered,State.XP);
    }
    if(Age-Start>85 || FailedSave){Fail(TEXT("crossing timeout"));return;}
    auto Visit=[&](int Site)
    {
        if(Nearby()==Site){W->StopRoute();return true;}
        if(!W->Walking())
        {
            FVector Target=Point(Site);
            const auto P=W->GetActorLocation();
            if(Site==Resident && P.X>5000)Target=Point(Fork);
            if(Site==Shrine && P.Y>5500)Target=FVector(March::Spur(44)*100,4400,0);
            else if(Site==Shrine && P.Y>2100)Target=Point(Resident);
            else if(Site==Shrine && P.X>-4300)Target=FVector(-4700,March::Lane(-47)*100,0);
            if(Site==Camp && P.Y<4200)Target=FVector(March::Spur(48)*100,4800,0);
            W->Route(Floor(Target));
        }
        return false;
    };
    auto Press=[&](FKey K){PC->Controls(*W,K);};
    auto Picture=[&](const TCHAR* Label)
    {
        FString Dir;
        if(FParse::Value(FCommandLine::Get(),TEXT("ReviewDir="),Dir))
        {FScreenshotRequest::RequestScreenshot(Dir/(FString(Label)+TEXT(".png")),true,false);Timer=.52f;}
    };
    switch(TrialStep)
    {
    case 0:
        if(!Visit(Resident))return;
        if(FParse::Param(FCommandLine::Get(),TEXT("CheckRotation")) && !Save(State.Stage,true)){Fail(TEXT("pre-cart snapshot"));return;}
        Picture(TEXT("Crossing"));TrialStep=42;return;
    case 42:
        Press(EKeys::E);Press(EKeys::Escape);
        if(T.Cart || Talk!=-1 || T.Offered!=-1){Fail(TEXT("postpone"));return;}
        Press(EKeys::E);TrialStep=1;return;
    case 1: Picture(TEXT("Offer"));++TrialStep;return;
    case 2:
        Press(EKeys::Enter);
        if(T.Cart!=1){Fail(TEXT("accept"));return;}
        ++TrialStep;return;
    case 3:
        if(!Visit(Shop))return;
        Press(EKeys::E);++TrialStep;return;
    case 4: Picture(TEXT("Merchant"));++TrialStep;return;
    case 5:
    {
        int Money=State.Gold;
        Press(EKeys::One);Press(EKeys::Three);
        if(State.Gold!=Money-Price){Fail(TEXT("confirmation"));return;}
        Press(EKeys::Three);Press(EKeys::Escape);
        if(State.Gold!=Money-Price+FMath::Max(1,Price/2)){Fail(TEXT("sale"));return;}
        Press(EKeys::I);Press(EKeys::T);Press(EKeys::Enter);
        if(!T.Known.IsEmpty()){Fail(TEXT("early acquisition"));return;}
        ++TrialStep;return;
    }
    case 6:case 7:case 8:
        if(!Visit(Fork+TrialStep-6))return;
        if(TrialStep==7 || TrialStep==8)
        {
            Picture(TrialStep==7?TEXT("Tracks"):TEXT("Wreck"));TrialStep+=36;return;
        }
        [[fallthrough]];
    case 43:case 44:
        if(TrialStep>=43)TrialStep-=36;
        Press(EKeys::E);Press(EKeys::Enter);
        if(T.Cart!=TrialStep-4){Fail(TEXT("evidence"));return;}
        ++TrialStep;return;
    case 9:case 20:case 24:
    {
        if(Fighting<0)
        {
            if(TrialStep==9 && T.Cart!=5){Fail(TEXT("no victory"));return;}
            if(TrialStep==24 && (T.Wins!=2 || T.LastSite!=1)){Fail(TEXT("second hunt"));return;}
            if(TrialStep==20 && T.Wins!=1){Fail(TEXT("event reward"));return;}
            ++TrialStep;return;
        }
        if(!Combat())return;
        if(TrialStep==20 && C->Active<0 && !T.Practice && !LearnedSoul() && Age-Start<5)
        {
            for(auto& U:R->Units)if(U->Life>0 && FVector::Dist2D(U->GetActorLocation(),W->GetActorLocation())<430)
            {
                int Index=C->Slots.Find(NativeSpell());
                if(Index>=0 && C->Start(Index,{U->GetActorLocation(),U.Get()}))return;
                if(Index<0){Fail(TEXT("missing learned slot"));return;}
            }
            return;
        }
        if(C->Active<0)for(auto& U:R->Units)if(U->Life>0 && C->Start(0,{U->GetActorLocation(),U.Get()}))break;
        return;
    }
    case 10:
        if(!Visit(Resident))return;
        Press(EKeys::E);Press(EKeys::Enter);
        if(T.Cart!=6 || State.XP<300 || T.Ring!=1){Fail(TEXT("cart payment"));return;}
        ++TrialStep;return;
    case 11:
        Press(EKeys::I);Press(EKeys::R);++TrialStep;return;
    case 12:Picture(TEXT("Equipment"));++TrialStep;return;
    case 13:Press(EKeys::T);++TrialStep;return;
    case 14:Picture(TEXT("Learn"));++TrialStep;return;
    case 15:
    {
        auto Key=FParse::Param(FCommandLine::Get(),TEXT("LearnSoul"))?EKeys::Two:EKeys::One;
        Press(Key);Press(Key);
        if(T.Known.IsEmpty() || Points()!=2 || T.Ring!=2){Fail(TEXT("learning"));return;}
        Press(EKeys::Q);
        if(C->Allowed(Starter::Soul)!=LearnedSoul()){Fail(TEXT("knowledge independence"));return;}
        Press(EKeys::Q);Press(EKeys::Tab);++TrialStep;return;
    }
    case 16:Picture(TEXT("Spells"));++TrialStep;return;
    case 17:Press(EKeys::Tab);Press(EKeys::F);++TrialStep;return;
    case 18:Picture(TEXT("Quest"));TrialStep=40;return;
    case 40:Press(EKeys::F);Press(AtlasKey);TrialStep=41;
        // Paused atlas uses a real-time ticker, like the introductory UI probe.
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(PC,[this,PC,Frame=0](float)mutable{
            FString Folder;
            if(!Frame++ && FParse::Value(FCommandLine::Get(),TEXT("ReviewDir="),Folder))
            {
                FScreenshotRequest::RequestScreenshot(Folder/TEXT("CrossingMap.png"),true,false);
                return true;
            }
            PC->Controls(*W,EKeys::Escape);TrialStep=19;return false;
        }),.3f);return;
    case 41:Fail(TEXT("atlas failed to pause"));return;
    case 19:
        if(!Visit(Camp))return;
        Press(EKeys::E);Press(EKeys::Enter);Picture(TEXT("Camp"));++TrialStep;return;
    case 21:
        UE_LOG(LogTemp,Display,TEXT("CROSS mastery %d health %.1f mana %.1f"),T.Practice,C->Life,C->Mana);
        if(!T.Remaining || T.Offered>=0 || !Save(State.Stage)){Fail(TEXT("cooldown"));return;}
        ++TrialStep;Load();return;
    case 22:
        if(T.Cart!=6 || T.Wins!=1 || T.Remaining<1 || T.Known.IsEmpty() || T.Ring!=2 || !State.Robed || !Escaped()){Fail(TEXT("post reload"));return;}
        if(FParse::Param(FCommandLine::Get(),TEXT("CheckRotation")))
        {
            // Advance the clock only in this disposable regression after verifying the persisted cooldown.
            if(T.Offered!=-1 || T.LastSite!=0){Fail(TEXT("immediate respawn"));return;}
            T.Remaining=.2f;++TrialStep;return;
        }
        Finish(TEXT("Beyond the Crypt cart, shop, second spell, event, reload"));return;
    case 23:
        if(!Visit(Shrine))return;
        if(T.Offered!=1){Fail(TEXT("shrine rotation"));return;}
        Press(EKeys::E);Press(EKeys::Enter);++TrialStep;return;
    case 25:
        ++TrialStep;Load();return;
    case 26:
        if(T.Wins!=2 || T.Offered!=-1 || T.Remaining<=0 || T.Cart!=6 || !T.Practice)
        {Fail(TEXT("rotation persistence or mastery"));return;}
        TrialStep=27;
        if(!Load(true))Fail(TEXT("manual restore"));
        return;
    case 27:
        if(T.Wins || T.Cart || T.Ring || T.Practice || !T.Known.IsEmpty() || State.XP!=205 || !State.Robed)
        {Fail(TEXT("manual history contaminated"));return;}
        TrialStep=28;
        if(!Load(false))Fail(TEXT("restore current timeline"));
        return;
    case 28:
        if(T.Wins!=2 || T.Cart!=6 || !T.Practice || T.Ring!=2){Fail(TEXT("automatic history contaminated"));return;}
        Finish(TEXT("Beyond the Crypt recurrence, mastery and manual rollback"));return;
    }
}
