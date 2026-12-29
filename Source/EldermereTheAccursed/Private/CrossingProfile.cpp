#include "DemoJourney.h"
#include "Grounds.h"
#include "ValeMarch.h"
#include "Engine/World.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
// Called by isolated driver only. Keep transitions separate from playable frames.
void RoadProfile(UDemoJourney& J)
{
    struct FSection
    {
        TArray<double> Times;
        double Game=0,GPU=0;
    };
    static FSection Data[7];
    static int Prev=-1;
    static double Prior=0;
    static bool Reported=false;
    const double Now=FPlatformTime::Seconds();
    double Elapsed=(Now-Prior)*1000.;
    int Index=J.State.Stage<EJourney::Arrival?0:J.State.Stage<EJourney::Surface?1:
        J.State.Stage==EJourney::Surface?2:J.Fighting>=0?6:J.Talk>=0 || J.Pack || J.Journal?5:
        J.W->GetActorLocation().Size2D()>3200?4:3;
    if(Prior && Elapsed>40)
        UE_LOG(LogTemp,Display,TEXT("SPIKE %.1f ms stage %d move %d to %d age %.3f step %d tiles %d game %.2f gpu %.2f"),Elapsed,int(J.State.Stage),Prev,Index,J.Age,J.TrialStep,J.Marches?J.Marches->Tiles.Num():0,FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
    if(Prev==Index && J.Age>1.5f && J.TrialStep!=41 && !J.StoryLocked())
    {
        FSection& D=Data[Index];
        D.Times.Add(Elapsed);D.Game+=FPlatformTime::ToMilliseconds(GGameThreadTime);
        D.GPU+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
    }
    Prior=Now;Prev=Index;
    if(J.TrialStep!=22 || Reported)return;
    Reported=true;
    const TCHAR* Names[]={TEXT("Village"),TEXT("Crypt"),TEXT("Exit"),TEXT("Market"),TEXT("Road"),TEXT("Service"),TEXT("Encounter")};
    for(int I=0;I<7;++I)
    {
        auto& D=Data[I];
        int N=D.Times.Num();if(!N)continue;
        double Sum=0;D.Times.Sort();
        for(auto T:D.Times)Sum+=T;
        UE_LOG(LogTemp,Display,TEXT("VALLEY %s n %d fps %.2f ms %.2f p95 %.2f worst %.2f game %.2f gpu %.2f"),Names[I],N,N*1000./Sum,Sum/N,D.Times[int(.95*N)],D.Times.Last(),D.Game/N,D.GPU/N);
    }
}
