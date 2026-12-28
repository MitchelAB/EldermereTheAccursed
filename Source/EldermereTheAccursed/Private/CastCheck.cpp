#include "Grounds.h"
#include "Arcana.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "Engine/TargetPoint.h"

void AGroundsPC::CastTest(AWalker& W,float Dt)
{
    Elapsed+=Dt;
    auto& C=*W.Arts;
    auto Require=[this](bool OK,const TCHAR* Name)
    {
        UE_LOG(LogTemp,Display,TEXT("TRIAL %s %s"),OK?TEXT("ok"):TEXT("FAIL"),Name);
        if(!OK){bCastTest=false;FPlatformMisc::RequestExitWithStatus(false,1);}
        return OK;
    };
    const FMark Point{FVector(-1450,-680,0),nullptr};
    if(Check==0 && Elapsed>2)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("ReadKeys")))
        {
            if(!Require(C.Keys[0]==EKeys::MiddleMouseButton && C.Keys[1]==EKeys::V,TEXT("persist mouse and keyboard after restart")))return;
            UE_LOG(LogTemp,Display,TEXT("TRIAL PASS restart"));
            bCastTest=false;
            FPlatformMisc::RequestExit(false);
            return;
        }
        if(!Require(!C.Bind(0,EKeys::LeftMouseButton) && C.Bind(0,EKeys::MiddleMouseButton) && C.Bind(1,EKeys::V),TEXT("rebind preserves navigation")))return;
        C.Regen=0;
        C.Channel=[this](int32,FMark,float Time){Until+=Time;};
        Until=0;
        for(int I=0;I<4;++I)
        {
            C.Library.Add(FArt{FString::Printf(TEXT("Timing %d"),I+1),EAim::Direction,ERhythm(I),10,.7f,1100,.34f,0,FLinearColor(.65f,.22f,.95f),I>0});
            C.Available.Add(I);
            C.Equip(I,I);
        }
        C.Restore();
        if(!Require(!C.Start(4,Point) && !C.Equip(4,0) && C.Slots.Num()==4,TEXT("locked ultimate and slot cap")))return;
        if(!Require(C.Validate(EAim::Self,0,{}) && C.Validate(EAim::Floor,1100,Point)
            && !C.Validate(EAim::Floor,50,Point) && !C.Start(0,{FVector(270,-375,0),nullptr}) && C.Mana==100,TEXT("self ground range wall and no spend")))return;
        auto* Mock=GetWorld()->SpawnActor<ATargetPoint>(W.GetActorLocation()+FVector(-130,40,0),FRotator::ZeroRotator);
        if(!Require(Mock!=nullptr,TEXT("target fixture")))return;
        Mock->SetOwner(&W);
        const FMark Target{Mock->GetActorLocation(),Mock};
        for(auto Pair:{TPair<EAim,FName>(EAim::Ally,"Ally"),{EAim::Enemy,"Enemy"},{EAim::Remains,"Remains"},{EAim::Stone,"Stone"}})
        {
            Mock->Tags.Reset();
            if(!Require(!C.Validate(Pair.Key,1000,Target),TEXT("reject wrong class")))return;
            Mock->Tags.Add(Pair.Value);
            if(!Require(C.Validate(Pair.Key,1000,Target),*Pair.Value.ToString()))return;
        }
        Mock->Destroy();
        if(!Require(W.Route(FVector(-1890,-700,0)),TEXT("cast route")))return;
        Check=1;
        Elapsed=0;
    }
    else if(Check==1 && Elapsed>.18f)
    {
        if(!Require(W.GetVelocity().Size2D()>50 && C.Start(0,Point) && !C.Start(0,Point)
            && C.Mana==90 && C.Equip(3,0) && !C.Start(3,Point) && C.Equip(0,0),TEXT("instant duplicate and swapped cooldown")))return;
        for(int I:{1,2})
        {
            if(!Require(C.Start(I,Point) && W.GetCharacterMovement()->MaxWalkSpeed<W.WalkSpeed,TEXT("powerful slowdown")))return;
            Controls(W,EKeys::Escape);
            if(!Require(C.Active==-1 && C.Mana==90 && W.GetCharacterMovement()->MaxWalkSpeed==W.WalkSpeed,TEXT("cancel and recover")))return;
        }
        ++Check;
    }
    else if(Check>=2 && Check<=4 && C.Active<0)
    {
        if(!Require(C.Releases==Check-1 && W.GetVelocity().Size2D()>20 && C.Start(Check-1,Point),TEXT("moving timed cast")))return;
        ++Check;
    }
    else if(Check==5 && C.Active<0)
    {
        if(!Require(C.Releases==4 && C.Mana==60 && W.GetCharacterMovement()->MaxWalkSpeed==W.WalkSpeed,TEXT("four releases and recovery")))return;
        if(!Require(FMath::Abs(Until-.34f)<.01f,TEXT("sustained contact time")))return;
        Controls(W,EKeys::Tab);
        if(!Require(Covers({520,340}) && Controls(W,EKeys::LeftMouseButton),TEXT("book blocks world")))return;
        UE_LOG(LogTemp,Display,TEXT("TRIAL PASS casting"));
        bCastTest=false;
        FPlatformMisc::RequestExit(false);
    }
    if(Elapsed>12)Require(false,TEXT("timeout"));
}
