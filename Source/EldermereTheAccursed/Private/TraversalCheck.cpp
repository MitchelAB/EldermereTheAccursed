#include "Grounds.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

void AGroundsPC::WalkTest(AWalker& W, float Dt)
{
    Elapsed+=Dt;
    const FVector Here=W.GetActorLocation();
    auto Fail=[&](const TCHAR* Why){
        UE_LOG(LogTemp,Error,TEXT("TRIAL FAIL %s step %d at %s faded %d"),Why,Check,*Here.ToString(),W.Faded);
        bWalkTest=false;
        FPlatformMisc::RequestExitWithStatus(false,1);
    };
    auto Next=[&](){
        UE_LOG(LogTemp,Display,TEXT("TRIAL passed %d at %s fade %d"),Check,*Here.ToString(),W.Faded);
        if(FApp::CanEverRender() && (Check==0 || Check==4 || Check==7))
        {
            FString Root;
            if(FParse::Value(FCommandLine::Get(),TEXT("ReviewDir="),Root))
                FScreenshotRequest::RequestScreenshot(Root/FString::Printf(TEXT("Walk-%d.png"),Check),true,false);
        }
        ++Check;
        Elapsed=0;
    };
    if(Elapsed>15){Fail(TEXT("timeout"));return;}
    if(Check==0)
    {
        if(Elapsed<2.f)return;
        if(!W.Idle || !W.Jog || !W.GetMesh()->GetSkeletalMeshAsset()){Fail(TEXT("rig"));return;}
        FVector P; FVector2D Pixel; AActor* Hit=nullptr;
        if(AtScreen({40,30},P,Hit) || W.Route(FVector(8000,8000,0)) || W.Route(FVector(-1400,1120,550))){Fail(TEXT("invalid click"));return;}
        FVector Test(-900,-350,0);
        const bool Projected=ProjectWorldLocationToScreen(Test,Pixel);
        const bool Picked=Projected && AtScreen(Pixel,P,Hit);
        UE_LOG(LogTemp,Display,TEXT("TRIAL pick projected %d pixel %s picked %d at %s actor %s"),Projected,*Pixel.ToString(),Picked,*P.ToString(),*GetNameSafe(Hit));
        if(!Picked || FVector::Dist2D(P,Test)>16 || !W.Route(P))
        {Fail(TEXT("screen picking"));return;}
        W.Zoom(50);
        Next();
    }
    else if(Check==1 && Elapsed>.8f)
    {
        if(FMath::Abs(W.Arm-W.NearZoom)>2){Fail(TEXT("zoom in"));return;}
        W.Zoom(-50);
        Next();
    }
    else if(Check==2 && Elapsed>.9f)
    {
        if(FMath::Abs(W.Arm-W.FarZoom)>2){Fail(TEXT("zoom out"));return;}
        W.DesiredArm=1470;
        Next();
    }
    else if(Check>=3 && Check<=9)
    {
        static const FVector Marks[]={{620,520,0},{150,560,0},{-780,340,0},{-1550,460,0},{-1550,1180,162},{-1080,1190,162},{-1080,240,0}};
        const FVector Goal=Marks[Check-3];
        if(FVector::Dist2D(Goal,Here)<40 && FMath::Abs(Here.Z-Goal.Z-90)<25)
        {
            if(Check==4 && W.Faded==0)return;
            if(Check==6 && W.Faded!=0)return;
            Next();
        }
        else if(!W.Walking() && !W.Route(Goal) && Elapsed>2)Fail(TEXT("navigation"));
    }
    else if(Check==10)
    {
        const FVector Goal=Here+FVector(0,-800,0);
        if(!W.Dodge(Goal) || W.Dodge(Goal)){Fail(TEXT("dodge"));return;}
        Next();
    }
    else if(Check==11 && Elapsed>.5f)
    {
        if(Here.Y>0 || W.DodgeLeft<=0){Fail(TEXT("dodge direction"));return;}
        Next();
    }
    else if(Check==12 && Elapsed>1.3f)
    {
        if(W.DodgeLeft>0){Fail(TEXT("cooldown"));return;}
        W.bDodgeUnlocked=false;
        if(W.Dodge(Here+FVector(550,0,0))){Fail(TEXT("gate"));return;}
        W.bDodgeUnlocked=true;
        Next();
    }
    else if(Check>=13 && Check<=17)
    {
        static const FVector More[]={{-1080,1180,162},{-1550,1150,162},{-1550,350,0},{-198,540,0},{0,0,0}};
        const FVector Goal=More[Check-13];
        if(W.Walking() || W.IsRolling())return;
        if(Check==17 && Elapsed<.5f && Here.X>-45){Fail(TEXT("wall breach"));return;}
        if(FVector::Dist2D(Here,Goal)>45)
        {
            if(!W.Route(Goal))Fail(TEXT("return route"));
            return;
        }
        if(Check==16 && !W.Dodge(Here+FVector(500,0,0))){Fail(TEXT("wall dodge"));return;}
        if(Check==17)W.Zoom(50);
        Next();
    }
    else if(Check==18 && Elapsed>.8f)
    {
        if(W.Faded==0){Fail(TEXT("near roof"));return;}
        W.Zoom(-50);
        Next();
    }
    else if(Check==19 && Elapsed>.9f)
    {
        if(W.Faded==0){Fail(TEXT("far roof"));return;}
        UE_LOG(LogTemp,Display,TEXT("TRIAL PASS traversal"));
        bWalkTest=false;
        FPlatformMisc::RequestExit(false);
    }
}
