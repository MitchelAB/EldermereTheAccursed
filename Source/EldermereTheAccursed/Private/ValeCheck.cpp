#include "Grounds.h"
#include "TrialRange.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/GameViewportClient.h"
#include "Components/StaticMeshComponent.h"
#include "UnrealClient.h"
#include "HAL/IConsoleManager.h"

void AGroundsPC::ValeTest(AWalker& W,float Dt)
{
    struct FStop {double X,Y;float Zoom;const TCHAR* Name;bool bOnStairs=false;};
    static const FStop Baseline[]={
        {-5,-4.12,1620,TEXT("Vale01-Approach")},
        {-2.55,-1.83,1350,TEXT("Vale02-Crossroads")},
        {0,0,2150,TEXT("Vale03-Far")},
        {.3,2.81,800,TEXT("Vale04-Near")},
        {-3.9,1.12,1460,TEXT("Vale05-Trade")},
        {-1.82,6.3,1440,TEXT("Vale06-Canopy")},
        {-4.65,12.3,1630,TEXT("Vale07-Forest")},
        {-2.04,1.6,1550,nullptr},
        {4.28,3.48,1550,TEXT("Vale08-Path")},
        {8,4.16,1820,TEXT("Vale09-Settlement")},
        {13,1,1730,TEXT("Vale10-Clearing")},
        {15.5,-.8,1230,TEXT("Vale11-Ruin")},
        {20,-.62,1500,TEXT("Vale12-ThroughArch")},
        {22.55,.93,1620,TEXT("Vale13-Hill")},
        {26,5,1760,TEXT("Vale14-Ridge")},
        {28.25,7.12,1860,TEXT("Vale15-Crypt")},
        {26,5,2040,nullptr},{19.95,-.87,1730,nullptr},{12,1.5,1500,nullptr},{4,3.64,1650,nullptr},{0,0,1520,TEXT("Vale16-Return")}
    };
    // Preserve the original timing run. The optional walk makes the character
    // cross the old fence line, circle the well and climb the crypt slope.
    static const TArray<FStop> DetailPath=[]()
    {
        TArray<FStop> Stops={
            Baseline[0],
            {-6.46,-5.95,1600,nullptr},
            {-7.81,-7.73,980,TEXT("Detail01-ByreDoor")},
            {-7.35,-6.82,1560,nullptr},
            {-5,-4.12,1700,nullptr},
            {-1.76,-2.43,1420,nullptr},
            {-.21,-2.28,800,TEXT("Detail02-Windlass")},
            {.66,-4.03,1540,nullptr},
            {2.82,-3.88,1350,nullptr},
            {3.57,-2.02,1170,TEXT("Detail03-Lantern")},
            {2.03,-.55,2150,TEXT("Detail04-WellGreen")},
            {0,0,1700,nullptr}
        };
        // Join the timing route from the settlement to the foot of the crypt.
        Stops.Append(Baseline+8,8);
        Stops.Add({29.15,7.13,1250,nullptr,true});
        Stops.Add({30.14,7.36,800,TEXT("Detail05-Threshold"),true});
        Stops.Add({29.15,7.13,1850,nullptr,true});
        Stops.Add({28.25,7.12,2150,TEXT("Detail06-Descent")});
        Stops.Append(Baseline+16,UE_ARRAY_COUNT(Baseline)-16);
        return Stops;
    }();
    const bool bDetails=FParse::Param(FCommandLine::Get(),TEXT("ValeDetails"));
    const TConstArrayView<FStop> Path=bDetails ? TConstArrayView<FStop>(DetailPath) : TConstArrayView<FStop>(Baseline);
    FString Dir;
    const bool Pictures=FParse::Value(FCommandLine::Get(),TEXT("ReviewDir="),Dir);
    Elapsed+=Dt;
    if(Check==0 && Elapsed<3)return;
    auto Fail=[this](const TCHAR* Why){
        UE_LOG(LogTemp,Error,TEXT("TRIAL FAIL Vale step %d %s at %s"),Check,Why,*GetPawn()->GetActorLocation().ToString());
        bValeTest=false;
        FPlatformMisc::RequestExitWithStatus(false,1);
    };
    if(!W.Range || !W.Range->bVale){Fail(TEXT("map"));return;}
    FVector Here=W.GetActorLocation();
    if(Elapsed>12 || Here.Z< -750){Fail(TEXT("timeout or fall"));return;}
    double Now=FPlatformTime::Seconds();
    if(ValeFrame && Check>=2 && !Pictures)ValeTimes.Add((Now-ValeFrame)*1000);
    ValeFrame=Now;
    if(W.Faded>0)++Occluded;
    MinHeight=FMath::Min(MinHeight,float(Here.Z));
    MaxHeight=FMath::Max(MaxHeight,float(Here.Z));
    if(bDetails && Check==0 && ElapseStable==0)
    {
        // The editor commandlet can omit complex terrain collision. Require
        // positive game-world floor picks across the entire former fence line.
        const FVector DoorAxis=FRotator(0,64,0).Vector();
        for(int32 Index=0;Index<25;++Index)
        {
            const FVector P=FVector(-940,-1100,0)+DoorAxis*(360.+10.*Index);
            FHitResult Ground;
            FCollisionQueryParams Trace(SCENE_QUERY_STAT(ByreGround),false,&W);
            if(!GetWorld()->LineTraceSingleByChannel(Ground,P+FVector(0,0,500),P-FVector(0,0,500),ECC_Visibility,Trace)
                || !Ground.GetActor() || !Ground.GetActor()->ActorHasTag("Fold")
                || !W.GetCharacterMovement()->IsWalkable(Ground))
            {Fail(TEXT("blocked byre footpath"));return;}
        }
        UE_LOG(LogTemp,Display,TEXT("TRIAL Vale byre 25 walkable floor hits"));
    }
    if(Check==Path.Num())
    {
        if(Occluded<1 || MaxHeight-MinHeight<450 || (!Pictures && ValeTimes.Num()<100)){Fail(TEXT("insufficient coverage"));return;}
        if(!Pictures)
        {
            double Sum=0;int Late=0;
            for(double F:ValeTimes){Sum+=F;Late+=F>1000./60;}
            ValeTimes.Sort();
            int N=ValeTimes.Num();
            auto Size=GetWorld()->GetGameViewport()->Viewport->GetSizeXY();
            auto Var=[](const TCHAR* Name){auto* V=IConsoleManager::Get().FindConsoleVariable(Name);return V?V->GetFloat():-1.f;};
            UE_LOG(LogTemp,Display,TEXT("TRIAL Vale perf %dx%d scale %.0f AA %.0f quality shadow %.0f texture %.0f effects %.0f frames %d seconds %.2f FPS %.2f mean %.2f median %.2f p95 %.2f p99 %.2f max %.2f ms late %d"),
                Size.X,Size.Y,Var(TEXT("r.ScreenPercentage")),Var(TEXT("r.AntiAliasingMethod")),Var(TEXT("sg.ShadowQuality")),Var(TEXT("sg.TextureQuality")),Var(TEXT("sg.EffectsQuality")),N,Sum*.001,1000*N/Sum,Sum/N,ValeTimes[N/2],ValeTimes[int(N*.95)],ValeTimes[int(N*.99)],ValeTimes.Last(),Late);
        }
        UE_LOG(LogTemp,Display,TEXT("TRIAL PASS Vale %d stops, %.1f cm elevation, %d obscured frames"),Check,MaxHeight-MinHeight,Occluded);
        bValeTest=false;
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto& A=Path[Check];
    W.DesiredArm=A.Zoom;
    FVector Goal(A.X*100,A.Y*100,0);
    if(!bIssued && FVector::Dist2D(Here,Goal)>38)
    {
        FHitResult Hit;
        FCollisionQueryParams Trace(SCENE_QUERY_STAT(Vale),false,&W);
        if(!GetWorld()->LineTraceSingleByChannel(Hit,Goal+FVector(0,0,2100),Goal-FVector(0,0,1500),ECC_Visibility,Trace)
            || !Hit.GetActor() || !Hit.GetActor()->ActorHasTag("Fold"))
        {Fail(TEXT("invalid ground"));return;}
        FVector2D Pixel;
        AActor* Hover=nullptr;
        FVector Pick;
        Goal=Hit.Location;
        int X,Y;GetViewportSize(X,Y);
        if(ProjectWorldLocationToScreen(Goal,Pixel) && Pixel.X>5 && Pixel.X<X-5 && Pixel.Y>5 && Pixel.Y<Y-5 && !Covers(Pixel))
        {
            if(!AtScreen(Pixel,Pick,Hover) || FVector::Dist2D(Pick,Goal)>25){Fail(TEXT("cursor ray"));return;}
            Goal=Pick;
        }
        if(!W.Route(Goal)){Fail(TEXT("no path"));return;}
        bIssued=true;
    }
    if(W.Walking()){ElapseStable=0;return;}
    if(FVector::Dist2D(Here,Goal)>50){Fail(TEXT("stuck"));return;}
    ElapseStable+=Dt;
    if(ElapseStable<.42f || FMath::Abs(W.Arm-A.Zoom)>3)return;
    UE_LOG(LogTemp,Display,TEXT("TRIAL Vale stop %d %s zoom %.0f fade %d"),Check,*Here.ToString(),W.Arm,W.Faded);
    if(A.bOnStairs)
    {
        const auto& Floor=W.GetCharacterMovement()->CurrentFloor;
        if(!Floor.IsWalkableFloor() || !Floor.HitResult.GetActor() || !Floor.HitResult.GetActor()->ActorHasTag("CryptSlope"))
        {Fail(TEXT("missing stair contact"));return;}
        UE_LOG(LogTemp,Display,TEXT("TRIAL Vale stair contact %d"),Check);
    }
    if(Pictures && A.Name)FScreenshotRequest::RequestScreenshot(Dir/(FString(A.Name)+TEXT(".png")),true,false);
    ++Check;bIssued=false;Elapsed=0;ElapseStable=0;
}
