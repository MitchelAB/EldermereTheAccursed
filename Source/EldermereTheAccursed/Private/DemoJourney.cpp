#include "DemoJourney.h"
#include "Crossing.h"
#include "BloodFlow.h"
#include "TrialRange.h"
#include "Grounds.h"
#include "Animation/SkeletalMeshActor.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"

using EJ=EJourney;
int UDemoJourney::StarterId() const {return Crimson()?Starter::Drain:Starter::Bolt;}
bool UDemoJourney::Combat() const
{
    return State.Stage==EJ::Stag || R->Units.ContainsByPredicate([](const auto& Unit){return Unit->Life>0;});
}
bool UDemoJourney::CanEquip(int Index) const
{
    return !Combat() && !Dead && !StoryLocked() && Learned() && (Index==0 || Escaped());
}
bool UDemoJourney::CanUse(int Id) const
{
    return Learned() && (Id==StarterId() || (Escaped() && ((Id==Starter::Soul && (LearnedSoul() || (State.Equipped && State.Claimed))) || (Id==NativeSpell() && State.Road.Known==NativeKey()))));
}
FVector UDemoJourney::Objective() const
{
    switch(State.Stage)
    {
        case EJ::Farm:return {-781,-773,0};
        case EJ::Request:return {-21,-228,0};
        case EJ::Escort:return {-158,2240,0};
        case EJ::Flight:return {1300,100,0};
        case EJ::Arrival:return {-5870,0,0};
        case EJ::First:return {-4800,0,0};
        case EJ::Seal:return {-2130,0,0};
        case EJ::Gallery:return {-400,0,0};
        case EJ::Threshold:return {1660,0,0};
        case EJ::Victory:return WaitingRobe()?FVector(4120,0,0):FVector(5520,0,160);
        case EJ::Surface:return {800,416,0};
        case EJ::Settlement:return RoadGoal();
        default:return W->GetActorLocation();
    }
}
FString UDemoJourney::Task() const
{
    if(Crimson())return ActionText();
    if(Won() && !State.Claimed)return TEXT("Void Hunger awakened    /    E   Take the conduit");
    switch(State.Stage)
    {
        case EJ::Farm:return TEXT("Briarhaven    •    E   Lift the last sack from the byre");
        case EJ::Request:return TEXT("Meet your neighbour by the well    •    E   Speak");
        case EJ::Escort:return TEXT("Walk together to the old mill path beyond the trees");
        case EJ::Flight:return TEXT("Run for the old stone arch across the clearing");
        case EJ::Arrival:return TEXT("Follow the whisper to the next chamber    •    E   Listen");
        case EJ::First:return TEXT("Catacombs    •    Cast Void Bolt at the beast");
        case EJ::Seal:return TEXT("Ritual hall    •    Break the violet seal with Void Bolt");
        case EJ::Gallery:return TEXT("Cross the threshold and clear the funeral gallery");
        case EJ::Threshold:return TEXT("Burial chamber    •    E   Face the stag guarding the ascent");
        case EJ::Stag:return TEXT("Evade the gold marks. Strike while the stag recovers.");
        case EJ::Victory:return TEXT("Follow the daylight up the steps    •    I   Pack");
        case EJ::Surface:return TEXT("Find the houses below the ridge    •    E   Ask for help");
        case EJ::Settlement:return TEXT("Find shelter by the well    •    E   Speak again");
        default:return TEXT("");
    }
}
void UDemoJourney::Interact()
{
    if(StoryLocked() || Dead || W->IsRolling() || FailedSave)return;
    if(Won() && !State.Claimed)
    {
        State.Claimed=true;State.Gold+=15;State.Tonics++;
        if(Save(State.Stage))
        {
            Feedback=TEXT("Burial conduit claimed");FeedbackTime=3;
            Notify(Escaped()?TEXT("Conduit stored   /   Open your pack with I to equip it."):TEXT("Conduit stored   /   Its Soul Strike rune sleeps until escape."));
        }
        return;
    }
    if(WaitingRobe() && !Escaped() && FVector::Dist2D(W->GetActorLocation(),Objective())<190)
    {WearRobe();return;}
    if(!Combat() && Learned() && !Escaped())
    {
        const auto Here=W->GetActorLocation();
        if(!State.Cache && FVector::Dist2D(Here,FVector(-4500,2290,0))<252)
        {
            State.Cache=true;State.Gold+=6;State.Tonics++;
            if(Save(State.Stage))Notify(TEXT("Six burial coins and a health draught. Someone still tends these lamps."));
            return;
        }
        if(!State.Vault && FVector::Dist2D(Here,FVector(-2400,-2100,0))<245)
        {
            State.Vault=true;State.Phials++;
            if(Save(State.Stage))Notify(TEXT("A vial of mana. Scratched into the lid    /    Follow the cold air up."));
            return;
        }
    }
    if(State.Stage==EJ::Settlement)
    {
        if(!Combat()){int Who=Nearby();if(Who>=0)ShowTalk(Who);else Notify(TEXT("Move closer to speak or investigate."));}
        return;
    }
    if(FVector::Dist2D(W->GetActorLocation(),Objective())>145){Notify(TEXT("Move closer to the marker"));return;}
    if(Escaped())
    {
        if(State.Stage==EJ::Surface && !Save(EJ::Settlement))return;
        Notify(TEXT("Resident    /    Blood on your cuffs. Come in by the well. We can send help at dawn."));
        return;
    }
    if(State.Stage==EJ::Threshold && Save(EJ::Threshold))
    {
        HintTime=0;State.Stage=EJ::Stag;
        Encounter();return;
    }
    if(State.Stage==EJ::Arrival && Save(EJ::First))
    {
        RefreshAccess();
        Encounter();
        Notify(Crimson()?TEXT("A whisper    /    Such a faint little pulse. Borrow a stronger one. Hold on, darling."):
            TEXT("A whisper    /    Hold out your hand. Let the dark in. Now, before it feeds."));
        return;
    }
    if(State.Stage==EJ::Farm && Save(EJ::Request))
    {
        Sack();
        Notify(TEXT("Farmer    /    Last sack of rye. If I hurry, we can still make the mill by dusk."));
    }
    else if(State.Stage==EJ::Request && Save(EJ::Escort))Notify(TEXT("Neighbour    /    You carried mine last winter. My turn. We'll take the mill path."));
}
bool UDemoJourney::Input(AGroundsPC& PC,FKey Key)
{
    if(Travelling)return true;
    if(Talk>=0)return TalkKey(Key);
    if(PC.Binding>=0 || PC.bBook)return false;
    if(Key==EKeys::F9){Diagnostics=!Diagnostics;FrameMs=1000.f*W->GetWorld()->GetDeltaSeconds();return true;}
    if(State.Stage==EJ::Create && Key==EKeys::F11){Load(true);return true;}
    if(Key==EKeys::F1 || Key==EKeys::F2 || Key==EKeys::F3 || Key==EKeys::F4 || Key==EKeys::F5 ||
        Key==EKeys::F6 || Key==EKeys::F7 || Key==EKeys::F8 || Key==EKeys::F9)return true;
    if(Dead){if(Key==EKeys::Enter)Load(false,true);else if(Key==EKeys::Escape)Menu();return true;}
    if(Journal)
    {
        if(Key==EKeys::Escape || Key==EKeys::F)Journal=false;
        return true;
    }
    if(Key==EKeys::Escape && Pack){Pack=false;return true;}
    if(Key==EKeys::Escape)return false;
    if(State.Stage==EJ::Create)
    {
        if(Key==EKeys::Up || Key==EKeys::Down){Slot=(Slot+(Key==EKeys::Up?1:3))%3+1;HintTime=0;}
        else if(Key==EKeys::Left || Key==EKeys::Right)State.Difficulty=(State.Difficulty+(Key==EKeys::Left?2:1))%3;
        else if(Key==EKeys::PageUp || Key==EKeys::PageDown)
        {
            if(DescribeSlot()==TEXT("Empty"))
            {
                State.Bond=Key==EKeys::PageDown?TEXT("CrimsonSovereign"):TEXT("UnboundVoid");
                C->Profile=BondName();
            }
        }
        else if(Key==EKeys::Tab){State.Cloth=(State.Cloth+1)%3;Place();}
        else if(Key==EKeys::Enter)Begin();
        else if(Key==EKeys::F12)Load();
        else if(Key==EKeys::BackSpace && !State.Name.IsEmpty())State.Name.LeftChopInline(1);
        else if(Key.GetFName().ToString().Len()==1 && State.Name.Len()<18)
        {
            FString Ch=Key.GetFName().ToString();
            if(FChar::IsAlpha(Ch[0]))State.Name+=State.Name.IsEmpty()?Ch.ToUpper():Ch.ToLower();
        }
        return true;
    }
    if(!StoryLocked() && !Dead && !FailedSave && Key==EKeys::J)
    {
        HiddenTips=!HiddenTips;
        Notify(HiddenTips?TEXT("Hints hidden    /    J to restore"):TEXT("Hints visible"));
        return true;
    }
    if(!FailedSave && Key==EKeys::K){LessFlash=!LessFlash;Notify(LessFlash?TEXT("Reduced flashes"):TEXT("Normal effects"));return true;}
    if(StoryLocked() || Dead || FailedSave)return true;
    if(Key==EKeys::F && !Pack){C->Interrupt();Journal=true;W->StopRoute();return true;}
    if(Key==EKeys::I){C->Interrupt();Pack=!Pack;W->StopRoute();return true;}
    if(Key==EKeys::F10)
    {
        if(Save(State.Stage,true))Notify(TEXT("Manual record saved   /   F11 on the character screen to load"));
        else if(!FailedSave)Notify(TEXT("Finish combat before saving"));
        return true;
    }
    if(Key==EKeys::H || Key==EKeys::M)
    {
        const bool HP=Key==EKeys::H;
        auto& Count=HP?State.Tonics:State.Phials;
        auto& Pool=HP?C->Life:C->Mana;
        if(Count>0 && Pool<100)
        {
            float Before=Pool;
            if(HP)Pool=FMath::Min(100.f,Pool+35.f);
            else GrantMana(30);
            if(Pool>Before){--Count;Notify(HP?TEXT("Health restored"):TEXT("Mana restored within the recovery limit"));}
            else Notify(TEXT("Wait for mana recovery capacity"));
        }
        else Notify(TEXT("Empty pouch or already full"));
        return true;
    }
    if(Pack && State.Stage==EJ::Settlement && Key==EKeys::T){ShowTalk(CrossingData::Study);return true;}
    if(Pack && State.Stage==EJ::Settlement && Key==EKeys::R)
    {
        if(!Combat() && (State.Road.Ring==1 || State.Road.Ring==2))
        {
            auto Before=State;
            State.Road.Ring=3-State.Road.Ring;
            CommitRoad(Before,State.Road.Ring==2?TEXT("Amber ring equipped"):TEXT("Amber ring stowed"));
        }
        return true;
    }
    if(Pack && Key==EKeys::B)
    {
        if(Won() && (Escaped() || !WaitingRobe() || FVector::Dist2D(W->GetActorLocation(),Objective())<190))WearRobe();
        else Notify(TEXT("Find the hooded robes on the path beyond the stag."));
        return true;
    }
    if(Key==EKeys::Q)
    {
        if(!State.Claimed || !Won() || Combat()){Notify(TEXT("Requires a claimed conduit and safety"));return true;}
        State.Equipped=!State.Equipped;
        if(!State.Equipped && !LearnedSoul())
        {
            for(int& Id:C->Slots)if(Id==Starter::Soul)Id=-1;
            C->Available.Remove(Starter::Soul);
        }
        else if(CanUse(Starter::Soul) && !C->Slots.Contains(Starter::Soul))
        {
            C->Available.AddUnique(Starter::Soul);
            int Index=C->Slots.Find(-1);
            if(Index>=0)C->Equip(Index,Starter::Soul);
        }
        if(State.Stage==EJ::Settlement && !Save(State.Stage))return true;
        Notify(!State.Equipped?TEXT("Conduit removed"):Escaped()?TEXT("Soul Strike   /   Temporary access"):TEXT("Conduit equipped   /   Rune dormant until escape"));
        return true;
    }
    if(Pack)return true;
    if(Key==EKeys::E){Interact();return true;}
    if(Key==EKeys::Tab && !Learned())return true;
    return false;
}
void UDemoJourney::Step(float Dt)
{
    if(Travelling || !W->HasAuthority())return;
    if(IsCheck() && FParse::Param(FCommandLine::Get(),TEXT("RoadProfile")))
    {
        extern void RoadProfile(UDemoJourney&);
        RoadProfile(*this);
    }
    if(Age==0 && RiseOnArrival && State.Stage==EJ::Arrival)Foley(2);
    Age+=Dt;HintTime-=Dt;
    if(Diagnostics)FrameMs=FMath::Lerp(FrameMs,1000.f*Dt,FMath::Min(1.f,Dt*4));
    if(C->Life<=0 && !Dead){Dead=true;Journal=Pack=false;
        UE_LOG(LogTemp,Display,TEXT("JOURNEY death at stage %d"),int(State.Stage));
        if(auto* PC=Cast<AGroundsPC>(W->GetController())){PC->bBook=false;PC->Binding=-1;}
        W->StopRoute();C->Interrupt();Notify(TEXT("Defeated   /   Enter to retry or Esc for menu"));}
    if(Dead || FailedSave){if(Crimson())BloodFlow::Reset(*this);if(IsCheck())Check(Dt);return;}
    Clock+=Dt; CastLock=FMath::Max(0.f,CastLock-Dt);
    GrantMana((Combat()?FightRegen:PeaceRegen)*Dt);
    if(State.Stage<EJ::Arrival)Opening(Dt);
    else
    {
        R->Volley(Dt);
        if(NextPulse>0 && (NextPulse-=Dt)<=0)Pulse();
        for(auto& U:R->Units)if(U->Life>0 && U.Get()!=Boss.Get())R->Think(*U,Dt);
        for(auto& N:R->Hits)N.Time-=Dt;
        R->Hits.RemoveAll([](const auto& N){return N.Time<=0;});
        if(C->Life>0 && !Escaped())Crypt(Dt);
        else if(Escaped())Surface(Dt);
        if(State.Stage==EJ::Victory && WaitingRobe() && !Stand.IsValid())RobeStand();
        if(State.Stage==EJ::Victory && !W->IsRolling() && FVector::Dist(W->GetActorLocation(),FVector(5520,0,252))<145)
        {
            if(Save(EJ::Surface))Travel();
        }
    }
    if(!Travelling && Crimson())
    {
        DrainPulse=FMath::Max(0.f,DrainPulse-4.35f*Dt);
        PulseHeart();
        BloodFlow::Tick(*this,Dt);
    }
    if(!Travelling)UpdateGuide(Dt);
    if(IsCheck() && !Travelling)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("CrossingCheck")) && State.Stage==EJ::Settlement)CheckRoad(Dt);
        else Check(Dt);
    }
}
void UDemoJourney::Draw(AGroundsHUD& H,UCanvas& Screen)
{
    // Keep projected hazard geometry in the world HUD. UVellum owns screen-space chrome.
    const float S=FMath::Min(Screen.SizeX/1200.f,Screen.SizeY/760.f);
    const FLinearColor Gold(.94f,.65f,.28f);
    if(State.Stage==EJ::Stag && Boss.IsValid() && !Dead)
    {
        if(Windup>0 || Heat>0)
        {
            int Type=Heat>0?3:Pattern%4;
            auto Ring=[&](FVector P,float Radius)
            {
                FVector Prev=FVector::ZeroVector;
                for(int I=0;I<=40;++I)
                {
                    FVector Pt=H.Project(FVector(P.X,P.Y,14)+FRotator(0,9*I,0).Vector()*Radius);
                    if(I && Prev.Z>0 && Pt.Z>0)H.DrawLine(Prev.X,Prev.Y,Pt.X,Pt.Y,Gold,2*S);
                    Prev=Pt;
                }
            };
            Ring(Danger,Type==0?232:Type==1?121:Type==2?330:225);
            if(Type==1)
            {
                for(double Side:{-121.,121.})
                {
                    FVector Offset=(Danger-ChargeStart).GetSafeNormal2D().RotateAngleAxis(90,FVector::UpVector)*Side-FVector(0,0,76);
                    auto A=H.Project(ChargeStart+Offset),B=H.Project(Danger+Offset);
                    H.DrawLine(A.X,A.Y,B.X,B.Y,Gold,3*S);
                }
            }
        }
    }
}
