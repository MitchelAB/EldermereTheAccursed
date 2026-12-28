#include "DemoJourney.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

using EJ=EJourney;

void UDemoJourney::GrantMana(float Amount)
{
    Gains.RemoveAll([this](const FGain& G){return Clock-G.At>=1.f;});
    float Available=ManaLimit;
    for(const auto& G:Gains)Available-=G.Amount;
    float Gain=FMath::Max(0.f,FMath::Min3(Amount,Available,C->MaxMana-C->Mana));
    if(Gain>0){C->Mana+=Gain;Gains.Add({Clock,Gain});}
}

void UDemoJourney::OnHit(int Id,APracticeUnit& Target)
{
    if(!CanUse(Id) || Target.bDummy || Target.Load || !Target.ActorHasTag(TEXT("Enemy")))return;
    if(Id==Starter::Bolt){GrantMana(HitMana);++State.BoltMastery;}
    if(Id==Starter::Soul)++State.SoulMastery;
    if(Target.Life<=0 && Won())GrantMana(R->Hunger);
}

void UDemoJourney::RefreshAccess()
{
    C->Library[Starter::Bolt].Cost=0;
    C->Library[Starter::Bolt].Recharge=0;
    C->Library[Starter::Soul].Hue={.75f,.52f,1};
    C->Available.Reset();C->Slots.Init(-1,4);
    if(Learned())C->Available.Add(Starter::Bolt);
    if(CanUse(Starter::Soul))C->Available.Add(Starter::Soul);
    for(int I=0;I<State.Loadout.Num() && I<4;++I)
    {
        if(!Escaped() && I>0)continue;
        if(State.Loadout[I]==TEXT("VoidBolt") && Learned())C->Slots[I]=Starter::Bolt;
        if(State.Loadout[I]==TEXT("SoulStrike") && CanUse(Starter::Soul))C->Slots[I]=Starter::Soul;
    }
    C->Eligible=[this](int Id,FMark Mark){return !Dead && !StoryLocked() && !FailedSave && CanUse(Id) && CastLock<=0;};
    C->Deliver=[this](int Id,FMark Mark){
        CastLock=FMath::Clamp(CastSeconds,.1f,2.f);
        if(Escaped())C->Corruption=FMath::Clamp(C->Corruption+CorruptionGain,0.f,100.f);
        R->CastSpell(Id,Mark);
    };
}

void UDemoJourney::Encounter()
{
    const float Scale=.75f+.25f*State.Difficulty;
    if(State.Stage==EJ::First)
    {
        auto* U=R->Unit({-798,-972,0});
        U->Life=U->MaxLife=R->BeastLife*.55f*Scale;
        U->Power=R->BeastPower*.6f*Scale;
    }
}
void UDemoJourney::Crypt(float Dt)
{
    if(State.Stage==EJ::First && !Combat())
    {
        State.XP+=25;
        if(Save(EJ::Seal))Notify(TEXT("The creature falls. You feel a pull towards the arch."));
        return;
    }
}
