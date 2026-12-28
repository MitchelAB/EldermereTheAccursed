#include "Grounds.h"
#include "Arcana.h"
#include "TrialRange.h"
#include "InputKeyEventArgs.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "Components/SkeletalMeshComponent.h"

void AGroundsPC::StartActionCheck()
{
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,
        [this,Stamp=0.,Before=FVector::ZeroVector,Extended=FVector::ZeroVector,HitAt=0.f](float Dt) mutable
    {
        auto* W=GetPawn<AWalker>();
        if(!W || !W->Range)return true;
        auto& R=*W->Range;
        auto& C=*W->Arts;
        auto Press=[this](FKey Key)
        {
            FInputKeyEventArgs KeyArgs;
            KeyArgs.Key=Key;
            KeyArgs.Event=IE_Pressed;
            return InputKey(KeyArgs);
        };
        auto Record=[](const TCHAR* File)
        {
            FString Dir;
            if(FParse::Value(FCommandLine::Get(),TEXT("ReviewDir="),Dir))
                FScreenshotRequest::RequestScreenshot(Dir/(FString(File)+TEXT(".png")),true,false);
        };
        auto Fail=[this](const TCHAR* Message)
        {
            UE_LOG(LogTemp,Error,TEXT("TRIAL FAIL input %d %s"),Check,Message);
            FPlatformMisc::RequestExitWithStatus(false,1);
            return false;
        };
        Elapsed+=Dt;
        auto Advance=[this](){++Check;Elapsed=0;};
        if(Elapsed>8)return Fail(TEXT("timeout"));
        if(!Check && Elapsed>1.6f)
        {
            W->DesiredArm=810;
            Press(EKeys::Tab);Press(EKeys::Escape);
            if(bBook || IsPaused())return Fail(TEXT("book escape"));
            if(!Press(EKeys::Escape) || !IsPaused() || !bMenu)return Fail(TEXT("pause"));
            Stamp=GetWorld()->GetTimeSeconds();
            Press(EKeys::SpaceBar);Press(EKeys::F2);
            Record(TEXT("Pause"));
            Advance();
        }
        else if(Check==1 && Elapsed>.45f)
        {
            UE_LOG(LogTemp,Display,TEXT("TRIAL pause game delta %.9f real ticker %.3f dodge %.1f bond %d"),GetWorld()->GetTimeSeconds()-Stamp,Elapsed,W->DodgeLeft,R.BondId);
            if(!IsPaused() || W->DodgeLeft>0 || R.BondId!=0 || GetWorld()->GetTimeSeconds()!=Stamp)return Fail(TEXT("freeze"));
            Press(EKeys::Down);Press(EKeys::Enter);
            if(!bOptions)return Fail(TEXT("options"));
            Press(EKeys::Down);Press(EKeys::Enter);
            if(R.ShowBars)return Fail(TEXT("toggle"));
            Press(EKeys::Enter);
            Record(TEXT("Options"));
            Advance();
        }
        else if(Check==2 && Elapsed>.35f)
        {
            Press(EKeys::Escape);Press(EKeys::Escape);
            if(bMenu || IsPaused())return Fail(TEXT("resume"));
            Advance();
        }
        else if(Check==3 && Elapsed>.7f)
        {
            if(GetWorld()->GetTimeSeconds()<=Stamp)return Fail(TEXT("time did not resume"));
            Before=C.Palm();
            if(!C.Start(0,{FVector(-580,510,0),nullptr}))return Fail(TEXT("cast"));
            Advance();
        }
        else if(Check==4 && Elapsed>.14f)
        {
            Extended=C.Palm();
            if(FVector::Dist(Before,Extended)<22)return Fail(TEXT("hand reach"));
            Record(TEXT("Release"));
            Advance();
        }
        else if(Check==5 && Elapsed>.57f)
        {
            UE_LOG(LogTemp,Display,TEXT("TRIAL palm travel %.1f cm recovery %.1f cm"),FVector::Dist(Before,Extended),FVector::Dist(Extended,C.Palm()));
            if(FVector::Dist(Extended,C.Palm())<18)return Fail(TEXT("recovery"));
            R.Subject=R.Unit(W->GetActorLocation()+FVector(0,-139,-90));
            Advance();
        }
        else if(Check==6 && C.Life<C.MaxLife)
        {
            if(!R.Subject.IsValid() || R.Subject->Clip!=2)return Fail(TEXT("beast strike"));
            HitAt=R.Subject->Beast->GetPosition();
            Record(TEXT("Contact"));
            Advance();
        }
        else if(Check==7 && Elapsed>.48f)
        {
            if(!R.Subject.IsValid() || R.Subject->Clip!=2 || R.Subject->Beast->GetPosition()<=HitAt)return Fail(TEXT("follow through"));
            UE_LOG(LogTemp,Display,TEXT("TRIAL PASS Escape freeze, options, resume, casting and beast contact %.2fs recovery %.2fs"),HitAt,R.Subject->Beast->GetPosition());
            FPlatformMisc::RequestExit(false);
            return false;
        }
        return true;
    }));
}
