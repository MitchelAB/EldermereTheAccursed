#include "DemoJourney.h"
#include "TrialRange.h"
#include "Grounds.h"
#include "Engine/World.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"

using EJ=EJourney;
void UDemoJourney::Stag(float Dt)
{
    auto* U=Boss.Get();
    if(!U)return;
    if(U->Life<=0)
    {
        const float Before=C->Life,Energy=C->Mana;
        State.XP+=120;
        if(!Save(EJ::Victory))return;
        if(Gate.IsValid())Gate->Destroy();
        if(ExitDoor.IsValid())ExitDoor->Destroy();
        Windup=Heat=0;
        Notify(Crimson()?TEXT("The Sovereign    /    Forbidden Vitality. A little more life with every wound you deal in blood."):TEXT("The Void    /    Feel that hunger? What dies now feeds you. Take the conduit."));
        R->Burst(Crimson()?Starter::Lance:Starter::Bolt,W->GetActorLocation());
        UE_LOG(LogTemp,Display,TEXT("JOURNEY victory patterns %d HP %.1f -> %.1f MP %.1f -> %.1f"),Pattern,Before,C->Life,Energy,C->Mana);
        return;
    }
    const FVector P=W->GetActorLocation();
    auto Harm=[&](float Multiplier)
    {
        if(!W->IsRolling())C->Life=FMath::Max(0.f,C->Life-BossPower*(.65f+State.Difficulty*.35f)*Multiplier);
    };
    if(Heat>0)
    {
        Heat-=Dt;
        if(Heat<=0 && FVector::Dist2D(P,Danger)<225)Harm(1.2f);
    }
    if(Rest>0)
    {
        Rest-=Dt;U->Recovery=FMath::Max(0.f,U->Recovery-Dt);U->Motion(Dt,0);return;
    }
    const int Type=Pattern%4;
    if(Windup<=0)
    {
        if(U->Clips.Num()==8)U->Clips[2]=U->Clips[Type==0?7:3+Type];
        ChargeStart=U->GetActorLocation();
        auto D=(P-ChargeStart).GetSafeNormal2D();
        Danger=Type==0?ChargeStart+D*176:Type==2?ChargeStart:P;
        if(Type==1)
        {
            Danger=ChargeStart+D*FMath::Min(920.,FVector::Dist2D(P,ChargeStart)+165);
            Danger.X=FMath::Clamp(Danger.X,1230.,3410.);
            Danger.Y=FMath::Clamp(Danger.Y,-1040.,1040.);
            FHitResult Block;
            if(W->GetWorld()->SweepSingleByObjectType(Block,ChargeStart,Danger,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(65)))
                Danger=Block.Location;
        }
        U->SetActorRotation(D.Rotation());
        Windup=FMath::Max(.72f,TellSeconds-.12f*(State.Difficulty-1));
        UE_LOG(LogTemp,Display,TEXT("JOURNEY stag tell %d"),Type);
    }
    Windup-=Dt;
    // Keep the full warning, but start the strike only one contact interval before damage.
    U->Tell=Windup<=.42f?FMath::Max(0.f,Windup):0.f;
    if(Type==1 && Windup<.32f)U->SetActorLocation(FMath::Lerp(ChargeStart,Danger,1.-FMath::Clamp(double(Windup/.32f),0.,1.)));
    if(Windup<=0)U->Recovery=1.28f;
    U->Motion(Dt,0);
    if(Windup>0)return;
    U->Tell=0;
    switch(Type)
    {
    case 0:if(FVector::Dist2D(P,Danger)<232)Harm(1);break;
    case 1:if(FVector::Dist2D(P,FMath::ClosestPointOnSegment(P,ChargeStart,Danger))<121)Harm(1.2f);break;
    case 2:if(FVector::Dist2D(P,Danger)<330)Harm(1);break;
    default:Heat=.8f;R->Burst(Starter::Bolt,Danger);break;
    }
    Pattern++;
    Rest=FMath::Max(1.f,RestSeconds);
}
