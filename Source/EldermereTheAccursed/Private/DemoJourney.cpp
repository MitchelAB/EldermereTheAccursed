#include "DemoJourney.h"
#include "TrialRange.h"
#include "Grounds.h"
#include "Animation/SkeletalMeshActor.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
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
        case EJ::Escort:return {-158,2240,0};
        case EJ::Flight:return {1300,100,0};
        case EJ::Arrival:return {-5870,0,0};
        case EJ::First:return {-4800,0,0};
        case EJ::Seal:return {-2130,0,0};
        case EJ::Gallery:return {-400,0,0};
        case EJ::Threshold:return {1660,0,0};
        case EJ::Victory:return {5520,0,160};
        case EJ::Surface:case EJ::Settlement:return {800,416,0};
        default:return W->GetActorLocation();
    }
}
FString UDemoJourney::Task() const
{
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
        if(Save(State.Stage))Notify(TEXT("Conduit stored   /   Its Soul Strike rune sleeps until escape."));
        return;
    }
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
        Notify(TEXT("A whisper    /    Hold out your hand. Let the dark in. Now, before it feeds."));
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
    if(PC.Binding>=0 || PC.bBook)return false;
    if(Key==EKeys::F9){Diagnostics=!Diagnostics;FrameMs=1000.f*W->GetWorld()->GetDeltaSeconds();return true;}
    if(State.Stage==EJ::Create && Key==EKeys::F11){Load(true);return true;}
    if(Key==EKeys::F1 || Key==EKeys::F2 || Key==EKeys::F3 || Key==EKeys::F4 || Key==EKeys::F5 ||
        Key==EKeys::F6 || Key==EKeys::F7 || Key==EKeys::F8 || Key==EKeys::F9)return true;
    if(Dead){if(Key==EKeys::Enter)Load(false,true);else if(Key==EKeys::Escape)Menu();return true;}
    if(Key==EKeys::Escape && Pack){Pack=false;return true;}
    if(Key==EKeys::Escape)return false;
    if(State.Stage==EJ::Create)
    {
        if(Key==EKeys::LeftMouseButton)
        {
            float MX,MY;int SX,SY;PC.GetViewportSize(SX,SY);
            const float Unit=FMath::Min(SX/1200.f,SY/760.f);
            if(PC.GetMousePosition(MX,MY) && Unit>0)
            {
                float X=(MX-SX*.5f)/Unit,Y=(MY-SY*.5f)/Unit;
                if(X>=-530 && X<=-170)
                {
                    if(Y>=145 && Y<=191)Begin();
                    else if(Y>=196 && Y<=243)Load(X>-350);
                    else if(Y>=-193 && Y<=-148)Slot=Slot%3+1;
                    else if(Y>=-89 && Y<=-45)
                    {
                        if(X>-315)State.Cloth=(State.Cloth+1)%3;
                        else State.Difficulty=(State.Difficulty+(X>-430?1:2))%3;
                        Place();
                    }
                }
            }
        }
        else if(Key==EKeys::Up || Key==EKeys::Down){Slot=(Slot+(Key==EKeys::Up?1:3))%3+1;HintTime=0;}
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
    if(!StoryLocked() && !Dead && !FailedSave && Key==EKeys::J)
    {
        HiddenTips=!HiddenTips;
        Notify(HiddenTips?TEXT("Hints hidden    /    J to restore"):TEXT("Hints visible"));
        return true;
    }
    if(!FailedSave && Key==EKeys::K){LessFlash=!LessFlash;Notify(LessFlash?TEXT("Reduced flashes"):TEXT("Normal effects"));return true;}
    if(StoryLocked() || Dead || FailedSave)return true;
    if(Key==EKeys::I){Pack=!Pack;W->StopRoute();return true;}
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
    if(Key==EKeys::Q)
    {
        if(!State.Claimed || !Won() || Combat()){Notify(TEXT("Requires a claimed conduit and safety"));return true;}
        State.Equipped=!State.Equipped;
        if(!State.Equipped)
        {
            for(int& Id:C->Slots)if(Id==Starter::Soul)Id=-1;
            C->Available.Remove(Starter::Soul);
        }
        else if(CanUse(Starter::Soul))
        {
            C->Available.AddUnique(Starter::Soul);
            int Index=C->Slots.Find(-1);
            if(Index>=0)C->Equip(Index,Starter::Soul);
        }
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
    Age+=Dt;HintTime-=Dt;
    if(Diagnostics)FrameMs=FMath::Lerp(FrameMs,1000.f*Dt,FMath::Min(1.f,Dt*4));
    if(C->Life<=0 && !Dead){Dead=true;Pack=false;
        UE_LOG(LogTemp,Display,TEXT("JOURNEY death at stage %d"),int(State.Stage));
        if(auto* PC=Cast<AGroundsPC>(W->GetController())){PC->bBook=false;PC->Binding=-1;}
        W->StopRoute();C->Interrupt();Notify(TEXT("Defeated   /   Enter to retry or Esc for menu"));}
    if(Dead || FailedSave){if(IsCheck())Check(Dt);return;}
    Clock+=Dt; CastLock=FMath::Max(0.f,CastLock-Dt);
    GrantMana((Combat()?FightRegen:PeaceRegen)*Dt);
    if(State.Stage<EJ::Arrival)Opening(Dt);
    else
    {
        R->Volley(Dt);
        for(auto& U:R->Units)if(U->Life>0 && U.Get()!=Boss.Get())R->Think(*U,Dt);
        for(auto& N:R->Hits)N.Time-=Dt;
        R->Hits.RemoveAll([](const auto& N){return N.Time<=0;});
        if(C->Life>0 && !Escaped())Crypt(Dt);
        else if(Escaped())Surface(Dt);
        if(State.Stage==EJ::Victory && !W->IsRolling() && FVector::Dist(W->GetActorLocation(),FVector(5520,0,252))<145)
        {
            if(Save(EJ::Surface))Travel();
        }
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
    if(Diagnostics)
    {
        FString Info=FString::Printf(TEXT("%s   /   %s   /   %.0f FPS   %.1f ms   /   %s"),*W->GetWorld()->GetMapName(),
            *UEnum::GetValueAsString(State.Stage),1000.f/FMath::Max(FrameMs,1.f),FrameMs,*LastIssue);
        Box(48,-373,545,29,Ink);Label(Info,320,-359,.9f,Paper,530);
    }
    if(State.Stage==EJ::Create)
    {
        if(ShownSlot!=Slot){SlotSummary=DescribeSlot();ShownSlot=Slot;}
        Box(-566,-299,433,597,Ink);Box(-566,-299,433,2,Gold);Box(-566,296,433,2,Gold);
        const float L=-350;
        Label(TEXT("E L D E R M E R E"),L,-255,1.85f,Gold);
        Label(TEXT("T H E   A C C U R S E D"),L,-223,.96f,Paper);
        Label(FString::Printf(TEXT("Up / Down    •    Slot %d    /    %s"),Slot,*SlotSummary),L,-168,1,Paper,388);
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
        Label(TEXT("F12   Continue      /      F11   Manual record"),L,218,1,Paper);
        Label(TEXT("The choice of bond lasts for this entire journey."),L,259,.9f,Gold,396);
    }
    else if(!StoryLocked() && !Dead && !Pack)
    {
        Box(-267,-332,534,40,Ink);Label(Task(),0,-312,1.1f,Gold,504);
        FVector Delta=Objective()-W->GetActorLocation();

        if(Delta.Size2D()>105 && !(Won() && !State.Claimed))
        {
            if(MarkerStage!=State.Stage)
            {
                MarkerStage=State.Stage;
                Marker=Floor(Objective())+FVector(0,0,118);
            }
            auto Point=H.Project(Marker);
            float A=(Point.X-X)/S,B=(Point.Y-Y)/S;
            float Div=FMath::Max3(1.f,FMath::Abs(A)/520,FMath::Abs(B)/135);
            A/=Div;B/=Div;
            Box(A-29,B-14,58,27,Ink);
            Label(FString::Printf(TEXT("%.0f m"),Delta.Size2D()/100),A,B,1.03f,Gold);
            Label(TEXT("V"),A,B+21,1.2f,Gold);
        }
        if(!HiddenTips && State.Stage<=EJ::Flight)
        {
            Box(-377,177,754,53,Ink);
            Label(TEXT("Left click   Move to the gold marker    /    Wheel   Zoom    /    Space   Dodge towards cursor"),0,191,1,Paper,726);
            Label(TEXT("J   Hints     /     K   Reduce flashes     /     F10   Save in safety     /     Esc   Pause"),0,215,.95f,Gold);
        }
    }
    if(State.Stage==EJ::Stag && Boss.IsValid() && !Dead)
    {
        Box(-264,-284,528,27,Ink);Box(-258,-279,516*Boss->Life/Boss->MaxLife,17,FLinearColor(.44f,.045f,.02f));
        Label(TEXT("Corrupted Stag"),0,-271,1.12f,Paper);
        if(Windup>0 || Heat>0)
        {
            int Type=Heat>0?3:Pattern%4;
            static const TCHAR* Attack[]={TEXT("Antler sweep"),TEXT("Charge"),TEXT("Stomp"),TEXT("Rupture")};
            Box(-152,-239,304,32,Ink);Label(Attack[Type],0,-223,1.15f,Gold);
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
    if(!HiddenTips && !Pack && !Dead && State.Stage>=EJ::Arrival && State.Stage<=EJ::Threshold)
    {
        FString Tip=State.Stage==EJ::Arrival?TEXT("Farmer    /    My ribs... I can't climb back. Where is that voice coming from?"):
            Combat()?TEXT("Gold warns of a strike. Dodge with Space. Stone blocks a bolt."):
            !State.Cache?TEXT("Explore the side chambers. Press E beside a tomb."):
            TEXT("Click ground to move. Aim through the arch. Tab opens the grimoire.");
        if(State.Stage==EJ::First || State.Stage==EJ::Seal || State.Stage==EJ::Gallery)
        {
            const FString Key=C->Keys[0].GetDisplayName(false).ToString();
            Tip=State.Stage==EJ::Seal?Key+TEXT("   Aim at violet knot    /    Search side tombs with E"):
                Key+TEXT("   Aim at an enemy and cast. Space dodges a gold warning.");
        }
        auto Here=W->GetActorLocation();
        if(State.Stage==EJ::Seal && Here.Y>1300)
            Tip=State.Cache?TEXT("The ossuary    /    The offering is gone. Return to the hall."):TEXT("E   Search beside the tomb beyond the rows of urns");
        if(State.Stage==EJ::Seal && Here.Y<-1300)
            Tip=State.Vault?TEXT("The hidden vault    /    Return to the doors."):TEXT("E   Examine the inscribed tomb between the lamps");
        Box(-330,177,660,34,Ink);Label(Tip,0,194,1,Paper,630);
    }
    if(Dead){Box(-300,-75,600,150,Ink);Label(TEXT("You fell    /    Enter   Retry     Esc   Characters"),0,0,1.4f,Gold);}
    if(State.Stage==EJ::Dawn)
    {
        // A chapter ornament over the remembered landscape. The sky is outside the ARPG view.
        const float Veil=FMath::SmoothStep(0.f,1.4f,SceneTime)*(1-FMath::SmoothStep(11.f,13.6f,SceneTime));
        const float Eclipse=FMath::SmoothStep(6.f,8.f,SceneTime)*(1-FMath::SmoothStep(10.3f,11.8f,SceneTime));
        const FLinearColor Edge(.92f,.61f,.28f,Veil);
        Box(-237,-125,474,1,Edge);
        Label(TEXT("T H E   B L A C K   D A W N"),0,-90,1.75f,Edge);
        Label(TEXT("Everlight     •     Fifteen years earlier"),0,-52,1.08f,FLinearColor(.96,.88,.76,Veil));
        for(int i=0;i<96;++i)
        {
            const FVector2D N=FVector2D(0,-1).GetRotated(3.75*i);
            const FVector2D M(X,Y-202*S);
            const FVector2D A=M+N*(41*S);
            const FVector2D B=M+N*((i%4?45:56)*S);
            H.DrawLine(M.X,M.Y,A.X,A.Y,FLinearColor(.004,.003,.009,Eclipse),3.2f*S);
            H.DrawLine(A.X,A.Y,B.X,B.Y,Edge,(1+Eclipse)*S);
        }
    }
    if(!Line.IsEmpty())
    {
        Box(-430,190,860,66,Ink);
        Label(Line,0,222,1.36f,Paper,828);
    }
    if(!Pack && !Dead && State.Stage>=EJ::Victory)
    {
        if(Escaped() && !HiddenTips)
        {
            Box(-295,140,590,32,Ink);
            Label(TEXT("Tab   Four slots open    /    Corruption awakened    /    Void Hunger active"),0,156,1,Gold,560);
        }
        Box(-243,179,486,34,Ink);
        Label(!State.Claimed?TEXT("E   Unclaimed conduit"):TEXT("I   Pack    /    Q   Conduit    /    F10   Save"),0,196,1,Paper);
    }
    if(Pack && !Dead)
    {
        Box(-314,-195,628,370,Ink);Box(-314,-195,628,2,Gold);
        Label(TEXT("T R A V E L L E R ' S   P A C K"),0,-156,1.4f,Gold);
        const int Level=1+State.XP/100;
        Label(FString::Printf(TEXT("%s    /    Level %d     •     %d XP     •     %d gold"),*State.Name,Level,State.XP,State.Gold),0,-110,1.15f,Paper);
        Label(FString::Printf(TEXT("H    Health draught × %d               M    Mana draught × %d"),State.Tonics,State.Phials),0,-68,1.1f,Paper);
        Label(!State.Claimed?TEXT("No conduit"):State.Equipped?TEXT("Q    Remove conduit"):TEXT("Q    Equip conduit"),0,-27,1.2f,Gold);
        Label(CanUse(Starter::Soul)?TEXT("Soul Strike   •   Temporary rune, uses mana"):TEXT("Rune requires escape and equipped conduit"),0,7,1,Paper);
        Label(FString::Printf(TEXT("Skill points %d    /    Further learning after escape at level %d"),Level-1,NextLevel),0,46,1,Paper);
        Label(FString::Printf(TEXT("Mastery   •   Bolt %d    /    Soul %d    /    %s"),State.BoltMastery,State.SoulMastery,Won()?TEXT("Void Hunger"):TEXT("Passive dormant")),0,76,1,Paper);
        Label(TEXT("F10    Manual save in safety         I    Close"),0,130,1.14f,Gold);
    }
    if((HintTime>0 && !Dead) || FailedSave)
    {
        float YNote=State.Stage==EJ::Stag && !Pack?185.f:State.Stage==EJ::Create?338.f:-251.f;
        Box(-385,YNote-18,770,36,Ink);Label(Notice,0,YNote,1.1f,Paper);
    }
}
