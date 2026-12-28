#include "DemoJourney.h"
#include "ValeMarch.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "NavigationSystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UnrealClient.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"

// Only reached from the isolated DemoCheck driver on the completed route.
void UDemoJourney::CheckMarch(float Dt)
{
    static TArray<FVector> Walk;
    static int I=0,Returned=-1,Orders=0,Hits=0,Surveyed=0;
    static bool Loaded=false,Reloading=false;
    static double Wait=0,Stall=0,Time=0,Distance=0,Previous=0,Progress=0;
    static FVector Last;
    static TArray<double> Frames;
    static uint64 Peak=0;
    static TSet<FIntPoint> Samples;
    static TSet<int> Shots;
    const FVector P=W->GetActorLocation();
    const bool Long=FParse::Param(FCommandLine::Get(),TEXT("LongMarch"));
    if(!Marches || !Won() || !Escaped() || !State.Claimed || State.XP!=205 || !C->Allowed(StarterId()) ||
        !C->Allowed(Starter::Soul) || !State.Equipped || HasGuide || P.Z< -2300 || P.Z>2700)
    {Fail(TEXT("outdoor continuity"));return;}
    if(Walk.IsEmpty())
    {
        auto Add=[](double X,double Y){Walk.Add({X*100,Y*100,March::Height(X,Y)*100});};
        Add(14,-.2);Add(22,.5);Add(35,-1);
        for(int X=48;X<=128;X+=16)Add(X,March::Lane(X));
        double Y=FValeMarch::Bridges()[1], X=March::River(Y);
        Add(X-11,Y);Add(X,Y);Walk.Last().Z=139;Add(X+12,Y);Add(183,March::Lane(183));
        if(Long)for(int T=202;T<=470;T+=20)Add(T,March::Lane(T));
        Returned=Walk.Num();
        for(int K=Returned-2;K>=0;--K){FVector Q=Walk[K];Walk.Add(Q);}
        Add(8,4.16);
        if(Long)
        {
            for(int Side:{-1,1})
            {
                int Start=Walk.Num();
                Add(-2,0);Add(March::Spur(Side*19),Side*19);
                for(int T=33;T<476;T+=20)Add(March::Spur(Side*T),Side*T);
                for(int K=Walk.Num()-2;K>=Start;--K){FVector Q=Walk[K];Walk.Add(Q);}
                Add(8,4.16);
            }
            int Start=Walk.Num();
            for(int T=0;T<478;T+=18)Add(-T,March::Lane(-T));
            for(int K=Walk.Num()-2;K>=Start;--K){FVector Q=Walk[K];Walk.Add(Q);}
            Add(8,4.16);
        }
        Last=P;
        if(FValeMarch::Safe({50100,0,0}) || FValeMarch::Safe({March::River(71)*100,7100,0}) || W->Route({50100,0,0}))
        {Fail(TEXT("boundary acceptance"));return;}
    }
    if(Reloading)
    {
        if(!P.Equals(Last,48) || !Known(FMath::RoundToInt(P.X/Cell),FMath::RoundToInt(P.Y/Cell)))
        {Fail(TEXT("survey restore"));return;}
        Reloading=false;Loaded=true;Previous=0;
        FString Folder;
        if(FParse::Value(FCommandLine::Get(),TEXT("ReviewDir="),Folder))
        {
            auto* PC=Cast<AGroundsPC>(W->GetController());
            if(!PC){Fail(TEXT("restore controller"));return;}
            PC->Controls(*W,AtlasKey);
            if(!Atlas || !PC->IsPaused()){Fail(TEXT("restored atlas"));return;}
            Magnify=4.f;
            FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(PC,[this,PC,Folder,Captured=false](float)mutable{
                if(!Captured)
                {
                    FScreenshotRequest::RequestScreenshot(Folder/TEXT("ChartRestored.png"),true,false);
                    Captured=true;
                    return true;
                }
                PC->Controls(*W,EKeys::Escape);
                if(Atlas || PC->IsPaused())Fail(TEXT("restored atlas resume"));
                return false;
            }),.18f);
            return;
        }
    }
    const double Now=FPlatformTime::Seconds();
    if(Previous>0 && FApp::CanEverRender())Frames.Add(1000*(Now-Previous));
    Previous=Now;
    Time+=Dt;Distance+=FVector::Dist2D(P,Last)*.01;Last=P;
    auto* Nav=UNavigationSystemV1::GetCurrent(W->GetWorld());
    if(I>=Walk.Num())
    {
        if(!Loaded || Orders<5 || FVector::Dist2D(P,FVector(800,416,0))>120 || Surveyed<300)
        {Fail(TEXT("march return"));return;}
        if(Frames.Num()>0)
        {
            Frames.Sort();double Total=0;int Hitches=0;
            for(auto Ms:Frames){Total+=Ms;if(Ms>50)++Hitches;}
            UE_LOG(LogTemp,Display,TEXT("MARCH rendered n=%d fps=%.2f mean=%.2f p95=%.2f worst=%.2f over50=%d peakProcessMB=%llu"),
                Frames.Num(),Frames.Num()*1000/Total,Total/Frames.Num(),Frames[int(.95*Frames.Num())],Frames.Last(),Hitches,static_cast<unsigned long long>(Peak/1048576));
        }
        UE_LOG(LogTemp,Display,TEXT("MARCH return %.1fm in %.2fs orders=%d reachable=%d/%d tiles=%d"),Distance,Time,Orders,Hits,Surveyed,Marches->Tiles.Num());
        Finish(TEXT("march return after saved crossing"));return;
    }
    if((Wait-=Dt)>0)return;
    Wait=.15;
    if(W->GetCharacterMovement()->IsFalling() && P.Z<March::Height(P.X*.01,P.Y*.01)*100-90)
    {Fail(TEXT("terrain fall"));return;}
    FVector Goal=Walk[I];
    const double D=FVector::Dist2D(P,Goal);
    if(D<87)
    {
        UE_LOG(LogTemp,Display,TEXT("MARCH stop %d at %s simulated %.2f"),I,*P.ToString(),Time);
        Peak=FMath::Max(Peak,uint64(FPlatformMemory::GetStats().PeakUsedPhysical));
        for(int X=-4;X<=4;++X)for(int Y=-4;Y<=4;++Y)
        {
            FIntPoint Key(FMath::RoundToInt(P.X/300.)+X,FMath::RoundToInt(P.Y/300.)+Y);
            if(Samples.Contains(Key))continue;
            Samples.Add(Key);++Surveyed;
            FVector A(Key.X*300,Key.Y*300,P.Z);
            FNavLocation G;
            if(Nav->ProjectPointToNavigation(A,G,FVector(38,38,1200)) && FVector::Dist2D(A,G.Location)<38)++Hits;
        }
        FString Dir;
        if(FParse::Value(FCommandLine::Get(),TEXT("ReviewDir="),Dir) && !Shots.Contains(I))
        {
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("March%03d.png"),I),true,false);
            Shots.Add(I);
        }
        ++I;Stall=Progress=0;
        if(I==8 && !Loaded)
        {
            W->StopRoute();
            if(!Save(State.Stage) || !Load()){Fail(TEXT("wilderness reload"));return;}
            Reloading=true;
        }
        return;
    }
    if(Progress==0 || D<Progress-20){Progress=D;Stall=Time;}
    if(Time-Stall>10 || Time>1750)
    {Fail(FString::Printf(TEXT("march step %d goal %s"),I,*Goal.ToString()));return;}
    if(!W->Walking())
    {
        auto* PC=CastChecked<AGroundsPC>(W->GetController());
        if(PC->GroundOrder(*W,Goal,true))++Orders;
        else if(Time-Stall>1)
        {
            FNavLocation Site;
            if(Nav->ProjectPointToNavigation(Goal,Site,FVector(160,160,550)))
            {
                if(FVector::Dist2D(P,Site.Location)<80){++I;Progress=0;}
                else if(PC->GroundOrder(*W,Site.Location,true))++Orders;
            }
        }
    }
}
