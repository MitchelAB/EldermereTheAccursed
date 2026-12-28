#include "DemoJourney.h"
#include "TrialRange.h"
#include "Grounds.h"
#include "Animation/SkeletalMeshActor.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"

using EJ=EJourney;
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
    return Learned() && (Id==Starter::Bolt || (Escaped() && State.Equipped && State.Claimed && Id==Starter::Soul));
}
FVector UDemoJourney::Objective() const
{
    switch(State.Stage)
    {
        case EJ::Farm:return {-781,-773,0};
        case EJ::Request:return {-21,-228,0};
        case EJ::Escort:return {-465,1230,0};
        case EJ::Flight:return {1300,100,0};
        case EJ::Seal:return {-60,0,0};
        case EJ::Gallery:return {685,0,0};
        case EJ::Threshold:return {1090,0,0};
        default:return W->GetActorLocation();
    }
}
FString UDemoJourney::Task() const
{
    switch(State.Stage)
    {
        case EJ::Farm:return TEXT("Briarhaven   /   Collect grain at the byre door   [E]");
        case EJ::Request:return TEXT("Take the grain to the traveller by the well   [E]");
        case EJ::Escort:return TEXT("Escort the traveller up the woodland path");
        case EJ::Flight:return TEXT("Run! Cross the clearing towards the ruined arch");
        case EJ::Arrival:return TEXT("A whisper in the burial crypt   /   Listen   [E]");
        case EJ::First:return TEXT("Aim at the beast   /   Cast Void Bolt   /   Space to evade");
        case EJ::Seal:return TEXT("Strike the violet seal with Void Bolt");
        case EJ::Gallery:return TEXT("Through the arch   /   Defeat both guardians");
        case EJ::Threshold:return TEXT("Gallery clear   /   The heart of the crypt awaits");
        default:return TEXT("");
    }
}
void UDemoJourney::Interact()
{
    if(StoryLocked() || Dead || W->IsRolling() || FailedSave)return;
    if(!State.Cache && !Combat() && Learned() && !Escaped() &&
        FVector::Dist(W->GetActorLocation(),FVector(-1550,1450,252))<332)
    {
        State.Cache=true;State.Gold+=6;State.Tonics++;State.Phials++;
        if(Save(State.Stage))Notify(TEXT("An offering for the dead   /   Two draughts and six coins"));
        return;
    }
    if(FVector::Dist2D(W->GetActorLocation(),Objective())>145){Notify(TEXT("Move closer to the marker"));return;}
    if(State.Stage==EJ::Arrival && Save(EJ::First))
    {
        RefreshAccess();
        Encounter();
        Notify(TEXT("The Void    /    Reach through the dark. Let it strike."));
        return;
    }
    if(State.Stage==EJ::Farm && Save(EJ::Request))Notify(TEXT("You lift a sack of grain from the byre."));
    else if(State.Stage==EJ::Request && Save(EJ::Escort))Notify(TEXT("Traveller    /    Walk with me to the old wood. The track is unsafe."));
}
bool UDemoJourney::Input(AGroundsPC& PC,FKey Key)
{
    if(Travelling)return true;
    if(PC.Binding>=0 || PC.bBook)return false;
    if(Key==EKeys::F1 || Key==EKeys::F2 || Key==EKeys::F3 || Key==EKeys::F4 || Key==EKeys::F5 ||
        Key==EKeys::F6 || Key==EKeys::F7 || Key==EKeys::F8 || Key==EKeys::F9)return true;
    if(Dead){if(Key==EKeys::Enter)Load(false,true);else if(Key==EKeys::Escape)Menu();return true;}
    if(Key==EKeys::Escape)return false;
    if(State.Stage==EJ::Create)
    {
        if(Key==EKeys::Up || Key==EKeys::Down){Slot=(Slot+(Key==EKeys::Up?1:3))%3+1;HintTime=0;}
        else if(Key==EKeys::Left || Key==EKeys::Right)State.Difficulty=(State.Difficulty+(Key==EKeys::Left?2:1))%3;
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
    if(StoryLocked() || Dead || FailedSave)return true;
    if(Key==EKeys::E){Interact();return true;}
    if(Key==EKeys::J){HiddenTips=!HiddenTips;return true;}
    if(Key==EKeys::K){LessFlash=!LessFlash;Notify(LessFlash?TEXT("Reduced flashes"):TEXT("Normal effects"));return true;}
    if(Key==EKeys::Tab && !Learned())return true;
    return false;
}
void UDemoJourney::Step(float Dt)
{
    if(Travelling || !W->HasAuthority())return;
    Age+=Dt;HintTime-=Dt;
    if(C->Life<=0 && !Dead){Dead=true;W->StopRoute();C->Interrupt();Notify(TEXT("Defeated   /   Enter to retry or Esc for menu"));}
    if(Dead || FailedSave)return;
    Clock+=Dt; CastLock=FMath::Max(0.f,CastLock-Dt);
    GrantMana((Combat()?FightRegen:PeaceRegen)*Dt);
    if(State.Stage<EJ::Arrival)Opening(Dt);
    else
    {
        R->Volley(Dt);
        for(auto& U:R->Units)R->Think(*U,Dt);
        for(auto& N:R->Hits)N.Time-=Dt;
        R->Hits.RemoveAll([](const auto& N){return N.Time<=0;});
        if(C->Life>0 && !Escaped())Crypt(Dt);
    }
    if(IsCheck() && !Travelling)Check(Dt);
}
void UDemoJourney::Draw(AGroundsHUD& H,UCanvas& Screen)
{
    const float X=Screen.SizeX*.5f,Y=Screen.SizeY*.5f;
    const float S=FMath::Min(X/600,Y/380);
    const FLinearColor Gold(.94f,.65f,.28f),Paper(.94f,.88f,.74f),Ink(.012f,.015f,.022f,.94f);
    auto Box=[&](float L,float T,float Width,float Height,FLinearColor Color){
        H.DrawRect(Color,X+L*S,Y+T*S,Width*S,Height*S);
    };
    auto Label=[&](FString Value,float Mid,float Top,float K,FLinearColor Color,float Max=730.f){
        auto* Font=GEngine->GetMediumFont();
        float A,B;H.GetTextSize(Value,A,B,Font,1);
        float Z=S*FMath::Min(K,Max/FMath::Max(A,1.f));
        H.DrawText(Value,Color,X+Mid*S-A*Z*.5f,Y+Top*S-B*Z*.5f,Font,Z);
    };
    if(State.Stage==EJ::Create)
    {
        Box(-566,-299,433,597,Ink);Box(-566,-299,433,2,Gold);Box(-566,296,433,2,Gold);
        const float L=-350;
        Label(TEXT("E L D E R M E R E"),L,-255,1.85f,Gold);
        Label(TEXT("T H E   A C C U R S E D"),L,-223,.96f,Paper);
        Label(FString::Printf(TEXT("Up / Down     •     Character  %d / 3"),Slot),L,-168,1,Paper);
        Box(-527,-141,354,46,FLinearColor(.06f,.046f,.04f,.95f));
        Label(State.Name.IsEmpty()?TEXT("Type a name ..."):State.Name+TEXT("_"),L,-119,1.4f,Paper,320);
        static const TCHAR* Difficulties[]={TEXT("Story"),TEXT("Standard"),TEXT("Hard")};
        Label(FString(TEXT("<    "))+Difficulties[State.Difficulty]+TEXT("    >      /      Tab   Cloth"),L,-66,1.15f,Gold);
        Label(TEXT("Farmer   •   Briarhaven"),L,-19,1.2f,Paper);
        Label(TEXT("The Unbound Void"),L,14,1.65f,Gold);
        Label(TEXT("Void    /    Gravity    /    Soul"),L,49,1,Paper);
        Label(TEXT("Ranged attacks   •   Void Bolt in the crypt"),L,84,1,Paper,382);
        Label(TEXT("Void Hunger   /   kills restore mana after victory"),L,109,.98f,Paper,390);
        Box(-528,145,354,46,FLinearColor(.24f,.102f,.043f));
        Label(TEXT("Enter    •    Bind permanently"),L,168,1.2f,Paper);
        Label(TEXT("F12    Continue selected character"),L,218,1,Paper);
        Label(TEXT("v0.1   /   Temporary cast, clothing and scenes"),L,259,.9f,Gold,396);
    }
    else if(!StoryLocked() && !Dead)
    {
        Box(-267,-332,534,40,Ink);Label(Task(),0,-312,1.1f,Gold,504);
        FVector Delta=Objective()-W->GetActorLocation();
        auto Point=H.Project(Floor(Objective())+FVector(0,0,118));
        if(Delta.Size2D()>4)
        {
            float A=(Point.X-X)/S,B=(Point.Y-Y)/S;
            float Div=FMath::Max3(1.f,FMath::Abs(A)/520,FMath::Abs(B)/211);
            A/=Div;B/=Div;
            Box(A-29,B-14,58,27,Ink);
            Label(FString::Printf(TEXT("%.0f m"),Delta.Size2D()/100),A,B,1.03f,Gold);
            Label(TEXT("V"),A,B+21,1.2f,Gold);
        }
        if(!HiddenTips && State.Stage<=EJ::Flight)
            Label(TEXT("Click   Move     /     Wheel   Zoom     /     Space   Dodge     /     J   Hide hints"),0,222,.94f,Paper);
    }
    if(!HiddenTips && !Dead && State.Stage>=EJ::Arrival && State.Stage<=EJ::Threshold)
    {
        FString Tip=State.Stage==EJ::Arrival?TEXT("A cold whisper    /    Still alive? Good. Listen."):
            Combat()?TEXT("Gold warns of a strike. Dodge with Space. Stone blocks a bolt."):
            !State.Cache?TEXT("Optional   /   Climb the west steps and search the altar with E."):
            TEXT("Click ground to move. Aim through the arch. Tab opens the grimoire.");
        Box(-330,177,660,34,Ink);Label(Tip,0,194,1,Paper,630);
    }
    if(Dead){Box(-300,-75,600,150,Ink);Label(TEXT("You fell    /    Enter   Retry     Esc   Characters"),0,0,1.4f,Gold);}
    if(!Line.IsEmpty())
    {
        Box(-430,190,860,66,Ink);
        Label(Line,0,222,1.36f,Paper,828);
    }
    if(HintTime>0 || FailedSave){Box(-385,-269,770,36,Ink);Label(Notice,0,-251,1.1f,Paper);}
}
