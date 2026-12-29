#include "Vellum.h"
#include "ValeMarch.h"
#include "DemoJourney.h"
#include "Crossing.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Rendering/DrawElements.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/CompositeFont.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "HAL/IConsoleManager.h"
#include "Engine/StaticMeshActor.h"

using EJ=EJourney;
using Action=EPageAction;
namespace
{
FLinearColor Paint(uint32 RGB,float A=1)
{
    auto C=FLinearColor::FromSRGBColor(FColor((RGB>>16)&255,(RGB>>8)&255,RGB&255));
    C.A=A;return C;
}
const auto Ink=Paint(0x0d1015),Soft=Paint(0xc8bbb0),Bronze=Paint(0x957451),Pale=Paint(0xffdf94),Moss=Paint(0x98d6c1);
FString VellumKeyName(FKey K)
{
    if(K==EKeys::RightMouseButton)return TEXT("RMB");
    if(K==EKeys::MiddleMouseButton)return TEXT("MMB");
    if(K==EKeys::ThumbMouseButton)return TEXT("M4");
    if(K==EKeys::ThumbMouseButton2)return TEXT("M5");
    return K.GetDisplayName(false).ToString();
}
FString Icon(int Id){return Id==Starter::Bolt?TEXT("Void"):Id==Starter::Drain?TEXT("Drain"):Id==Starter::Pulse?TEXT("Pulse"):Id==Starter::Lance?TEXT("Lance"):TEXT("Soul");}
int Page(const AGroundsPC& P,const UDemoJourney& J)
{
    return J.Travelling?9:J.Atlas?11:P.bMenu?(P.bOptions?7:P.bQuitConfirm?8:6):J.Dead?5:J.Talk>=0?12:J.State.Stage==EJ::Create?1:J.StoryLocked()?2:J.Journal?10:J.Pack?3:P.bBook?4:0;
}
struct FPage
{
    const UVellum& UI;
    const FGeometry& G;
    FSlateWindowElementList& Out;
    int Layer;
    AGroundsPC& PC;
    UDemoJourney& J;
    UArcana& C;
    FJourneyRecord& D;
    FLinearColor Gold,White;
    FVector2D Mouse;
    float S,Edge,Time;
    FString Tooltip,Detail;
    FPage(const UVellum& In,const FGeometry& Geo,FSlateWindowElementList& Canvas,int L,AGroundsPC& P,UDemoJourney& Story)
        :UI(In),G(Geo),Out(Canvas),Layer(L),PC(P),J(Story),C(*J.C),D(J.State),Gold(UI.Brass),White(UI.Ivory)
    {
        S=UI.Scale(G.GetLocalSize());
        Edge=G.GetLocalSize().X*.5f/S;
        int W,H; PC.GetViewportSize(W,H);UI.Screen=FVector2D(W,H);
        float X=0,Y=0;
        Mouse=PC.GetMousePosition(X,Y)?(FVector2D(X,Y)-UI.Screen*.5f)/UI.Scale(UI.Screen):FVector2D(-9999,-9999);
        if(UI.ReviewPointer && J.IsCheck())Mouse=(UI.ReviewPointer.GetValue()-UI.Screen*.5)/UI.Scale(UI.Screen);
        Time=float(FPlatformTime::Seconds()-UI.Since);
        UI.Targets.Reset();
    }
    FPaintGeometry Geo(float X,float Y,float W,float H) const
    {
        return G.ToPaintGeometry(FVector2f(W*S,H*S),FSlateLayoutTransform(FVector2f(G.GetLocalSize().X*.5f+(X-W*.5f)*S,G.GetLocalSize().Y*.5f+(Y-H*.5f)*S)));
    }
    void Box(float X,float Y,float W,float H,FLinearColor Color)
    {
        if(W>0 && H>0)FSlateDrawElement::MakeBox(Out,Layer++,Geo(X,Y,W,H),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Color);
    }
    void Image(FName Key,float X,float Y,float W,float H,FLinearColor Color=FLinearColor::White,float Angle=0)
    {
        if(auto* Brush=UI.Art.Find(Key))
        {
            if(Angle==0)FSlateDrawElement::MakeBox(Out,Layer++,Geo(X,Y,W,H),Brush,ESlateDrawEffect::None,Color);
            else FSlateDrawElement::MakeRotatedBox(Out,Layer++,Geo(X,Y,W,H),Brush,ESlateDrawEffect::None,Angle,TOptional<FVector2f>(),FSlateDrawElement::RelativeToElement,Color);
        }
    }
    void Text(FString Value,float X,float Y,float Size,FLinearColor Color,float Width=600,bool Title=false,int Align=0)
    {
        if(Value.IsEmpty())return;
        static auto Heading=MakeShared<FStandaloneCompositeFont>(NAME_None,FPaths::ProjectContentDir()/TEXT("Vellum/Cinzel.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        auto Font=Title?FSlateFontInfo(Heading,Size*.75f):FCoreStyle::GetDefaultFontStyle(Size>16?"Regular":"Medium",FMath::RoundToInt(Size*.75f));
        auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        auto Dim=Measure->Measure(Value,Font);
        if(Dim.X>Width){Font.Size=FMath::Max(8.f,Font.Size*Width/Dim.X);Dim=Measure->Measure(Value,Font);}
        FVector2f Offset(G.GetLocalSize().X*.5f+(X-(1+Align)*Dim.X*.5f)*S,G.GetLocalSize().Y*.5f+(Y-Dim.Y*.5f)*S);
        FSlateDrawElement::MakeText(Out,Layer++,G.ToPaintGeometry(FVector2f(Dim),FSlateLayoutTransform(S,Offset)),Value,Font,ESlateDrawEffect::None,Color);
    }
    void Plate(float X,float Y,float W,float H,bool Emboss=true)
    {
        Box(X,Y+4,W+8,H+8,Paint(0x000000,.58f));
        Box(X,Y,W,H,Bronze);Image("Hide",X,Y,W-2,H-2);
        if(!Emboss)return;
        for(int DX:{-1,1})for(int DY:{-1,1})
            Image("Corner",X+DX*(W/2-37),Y+DY*(H/2-37),74,74,FLinearColor::White,DY<0?(DX<0?0:HALF_PI):(DX<0?-HALF_PI:PI));
    }
    bool Hit(float X,float Y,float W,float H,Action A,int Index=0,FKey Key=EKeys::Invalid)
    {
        const FBox2D B({X-W/2,Y-H/2},{X+W/2,Y+H/2});
        UI.Targets.Add({B,A,Index,Key});
        return B.IsInside(Mouse);
    }
    bool Button(FString Value,float X,float Y,float W,float H,Action A,int Index=0,FKey Key=EKeys::Invalid,bool Selected=false)
    {
        const bool Hot=Hit(X,Y,W,H,A,Index,Key);
        Box(X,Y,W,H,Hot?Pale:Selected?Gold:Bronze);
        Image("Hide",X,Y,W-2,H-2,Hot?FLinearColor(6,3.4f,1.7f):Selected?FLinearColor(3.9f,1.9f,.95f):FLinearColor(.63f,.58f,.64f));
        if(Hot || Selected)Image("Line",X,Y+H/2-2,FMath::Min(96.f,W*.72f),10);
        Text(Value,X,Y,16,Hot?Pale:White,W-15);
        return Hot;
    }
    void Tile(FName Key,float X,float Y,float W,bool Selected=false)
    {
        Box(X,Y,W-5,W-5,Ink);
        Image(Key,X,Y,W-8,W-8);
        Image("Socket",X,Y,W,W,Selected?FLinearColor(2,2,1.75):FLinearColor(.7f,.7f,.7f));
    }
    void Resource(bool Life,float X)
    {
        const float F=FMath::Clamp(Life?C.Life/C.MaxLife:C.Mana/C.MaxMana,0.f,1.f);
        float W=176*F;
        Plate(X,361,199,74,false);
        Box(X,371,181,24,Bronze);Box(X,371,179,22,Ink);
        const auto Fill=Life?Paint(0x8c2533):Paint(0x214b86);
        Box(X-88+W/2,371,W,19,Fill);
        Box(X-88+W/2,363,W,2,Life?Paint(0xec8f74):Paint(0x85cbed));
        Text(Life?TEXT("Life"):TEXT("Mana"),X,342,16,Gold,157,true);
        Text(FString::Printf(TEXT("%d / %d"),FMath::CeilToInt(Life?C.Life:C.Mana),int(Life?C.MaxLife:C.MaxMana)),X,371,15,White,154);
        Image("Line",X,392,134,10);
    }
    void Tip(FString Heading,FString Body){Tooltip=Heading;Detail=Body;}
    void Experience(float X,float Y,float Width)
    {
        const float W=(D.XP%100)*Width*.01f;
        Box(X,Y,Width,5,Ink);Box(X-Width/2+W/2,Y,W,3,Gold);
        for(int I=1;I<10;++I)Box(X+(I-5)*Width/10,Y,1,5,Bronze);
    }
    void Bar()
    {
        Hit(0,365,918,130,Action::None);
        Plate(0,366,500,108,false);
        Box(0,430,228,27,Ink);
        Experience(0,414,463);
        Text(FString::Printf(TEXT("Level %d    •    %d / 100 XP"),1+D.XP/100,D.XP%100),0,431,13,White,250);
        for(int Sign:{-1,1})
        {
            bool HP=Sign<0;
            Resource(HP,Sign*351);
            float X=Sign*493;
            const bool Hover=Hit(X,363,53,72,Action::Key,0,HP?EKeys::H:EKeys::M);
            Tile(HP?"Tonic":"Phial",X,356,53,Hover);
            Box(X,391,62,21,Ink);
            Text(FString::Printf(TEXT("%s   ×%d"),HP?TEXT("H"):TEXT("M"),HP?D.Tonics:D.Phials),X,391,14,White,58);
            if(Hover)Tip(HP?TEXT("Health draught"):TEXT("Mana phial"),HP?TEXT("Restores up to 35 life."):TEXT("Restores up to 30 mana within your recovery limit."));
            X=Sign*202;
            const bool HoverKey=Hit(X,362,65,78,Action::Key,0,HP?EKeys::SpaceBar:EKeys::I);
            Tile(HP?"Dodge":"Bag",X,351,56,HoverKey);
            Text(HP?TEXT("Space"):TEXT("I"),X,392,14,Gold,62);
            if(HP && J.W->DodgeLeft>0){Box(X,351,48,24,Ink);Text(FString::Printf(TEXT("%.1f"),J.W->DodgeLeft),X,351,16,White);}
            if(HoverKey)Tip(HP?TEXT("Dodge"):TEXT("Inventory"),HP?TEXT("Aim at the ground and press Space to dodge."):TEXT("Inspect your conduit, gold and supplies."));
        }
        for(int i=0;i<4;++i)
        {
            float X=(i-1.5f)*76;
            int Id=C.Slots.IsValidIndex(i)?C.Slots[i]:-1;
            const bool Ready=C.Allowed(Id),Locked=!J.Learned() || (i>0 && !J.Escaped());
            const bool Hot=Hit(X,362,72,86,Action::Slot,i);
            Tile(Ready?FName(*Icon(Id)):Locked?FName("Lock"):FName("Hide"),X,351,70,Hot || (PC.bBook && PC.Selected==i));
            Text(VellumKeyName(C.Keys[i]),X,395,15,Hot?Pale:White,66);
            if(Ready && C.Cool[Id]>0){Box(X,351,61,43,Paint(0x080912,.85f));Text(FString::Printf(TEXT("%.1f"),C.Cool[Id]),X,351,20,White);}
            if(Hot)Tip(Ready?C.Library[Id].Label:Locked?TEXT("Sealed"):TEXT("Empty slot"),
                Locked?(J.Learned()?TEXT("Escape the crypt to unlock this slot."):TEXT("Your magic has yet to awaken.")):
                Ready?(Id==Starter::Drain?TEXT("Hold on a living foe. Release to stop draining."):Id==Starter::Bolt?TEXT("Aim a bolt of void energy. Hits restore mana."):Id==Starter::Pulse?TEXT("Spend mana for a close burst."):Id==Starter::Lance?TEXT("Aim a lance of supernatural blood."):TEXT("Strike one enemy with spiritual energy.")):TEXT("Select a spell from your grimoire."));
        }
        if(C.Active==Starter::Drain)
        {
            const bool Growth=J.Sigil.IsValid() && J.DrainTarget==J.Sigil;
            const float Fraction=Growth?J.DrainElapsed/FMath::Max(.1f,J.DrainSealSeconds):J.DrainSinceTick/C.Library[Starter::Drain].Duration;
            const float Fill=318*FMath::Clamp(Fraction,0.f,1.f);
            Box(0,270,342,54,Ink);
            Text(Growth?TEXT("Draining the living seal"):TEXT("Sanguine Drain    •    Release to stop"),0,258,16,White,322);
            Box(0,281,320,8,Bronze);Box(-159+Fill*.5f,281,Fill,6,Paint(0xe1484e));
        }
        else if(C.Active>=0)
        {
            const auto& Spell=C.Library[C.Active];float W=246*FMath::Clamp(C.Clock/FMath::Max(Spell.Duration,.01f),0.f,1.f);
            Box(0,287,260,34,Ink);Box(-123+W/2,300,W,3,Spell.Hue);
            Text(Spell.Label+TEXT("    ·    Esc to cancel"),0,284,14,White,242);
        }
    }
    void Recovery()
    {
        if(!J.Crimson() || !J.Learned() || (C.Active==Starter::Drain && J.Sigil.IsValid()))return;
        const auto& Drain=C.Library[Starter::Drain];
        if(J.FeedbackUntil>J.Clock && (J.RecoveredHP!=0 || J.RecoveredMP>0))
        {
            Box(0,-151,275,30,Paint(0x090910,.89f));
            Text(FString::Printf(TEXT("%+.1f life     •     +%.1f mana"),J.RecoveredHP,J.RecoveredMP),0,-151,16,J.RecoveredHP<0?Paint(0xff847a):Moss,255);
        }
        else if(C.Active<0 && C.Mana<Drain.Cost)
        {
            Box(0,283,440,32,Ink);
            Text(FString::Printf(TEXT("Mana recovering    •    Dodge until you have %.0f"),Drain.Cost),0,283,16,Pale,410);
        }
    }
    void Service()
    {
        using namespace CrossingData;
        Box(0,0,Edge*2,901,Paint(0x06080b,.56f));
        Plate(0,0,685,593);
        FName Emblem=J.Talk==Study?"Talent":J.Talk==Shop?"Shop":J.Talk==Smith?"Hammer":
            J.Talk==Inn || J.Talk==Shelter?"Hearth":J.Talk>=Camp?"Skirmish":J.Talk>=Fork?"Clue":"Errand";
        Tile(Emblem,0,-240,74,true);
        Text(J.TalkTitle(),0,-178,26,Pale,545,true);
        Image("Line",0,-150,411,14);
        FString Body=J.Words();
        int Split=Body.Len();
        if(Split>61){Split=57;while(Split>20 && Body[Split]!=' ')--Split;}
        Text(Body.Left(Split),0,-117,18,White,587);
        Text(Body.Mid(Split),0,-90,18,White,587);
        const auto Options=J.Choices();
        if(Options.Num()<=2)
        {
            Image("Line",0,-56,290,12);
            if(J.Talk==Resident && D.Road.Cart<6)
                Text(TEXT("THE MISSING CART"),0,-21,15,Gold,480,true);
            else if(J.Talk>=Camp && J.Talk<Study)
                Text(TEXT("OPTIONAL   /   ROAD ENCOUNTER"),0,-21,14,Gold,480);
        }
        static const FKey Binds[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
        for(int I=0;I<Options.Num();++I)
        {
            float Y=-33+(4-Options.Num())*26+I*52;
            FString Label=FString::FromInt(I+1)+TEXT("    ")+Options[I];
            if(J.ConfirmSale && J.Row==I)Label=TEXT("Confirm    •    ")+Options[I];
            Button(Label,0,Y,481,43,Action::Key,0,Binds[I],I==J.Row);
            if(J.Talk==Shop)Image(I%2?"Phial":"Tonic",-269,Y,37,37);
            if(J.Talk==Study && Options.Num()==2)Image(I?"Soul":J.Crimson()?"Lance":"Pulse",-269,Y,40,40);
        }
        if(J.HintTime>0)Text(J.Notice,0,166,16,Gold,561);
        else Text(TEXT("↑  ↓    Choose      •      Enter    Select      •      Esc    Leave"),0,166,15,Soft,533);
        Button(J.Talk==Resident && !D.Road.Cart?TEXT("Not now"):TEXT("Leave"),0,223,231,43,Action::Key,0,EKeys::Escape);
    }
    void Inventory()
    {
        Box(0,0,Edge*2,902,Paint(0x040508,.57f));
        Plate(0,0,794,624);
        Image(J.Won()?(J.Crimson()?"Vitality":"Hunger"):"Seal",0,-268,64,64);
        Image("XP",-357,-146,26,26);
        if(J.Won())Image("Hood",-355,146,36,36);
        Text(TEXT("Inventory"),0,-211,34,White,580,true);
        Text(D.Name+FString::Printf(TEXT("    •    Farmer    •    Level %d    •    %d XP"),1+D.XP/100,D.XP),0,-170,16,Gold);
        if(Hit(0,-163,666,44,Action::None))Tip(TEXT("Experience"),FString::Printf(TEXT("Further learning requires escape and level %d."),J.NextLevel));
        Experience(0,-145,684);
        Text(TEXT("Equipment"),-188,-106,22,Gold,300,true);
        Text(TEXT("Supplies"),190,-106,22,Gold,300,true);
        Box(0,40,1,292,Bronze);
        const bool Hover=Hit(-188,-37,108,82,Action::Key,0,EKeys::Q);
        Tile(D.Claimed?"Conduit":"Lock",-188,-37,83,Hover || D.Equipped);
        Text(D.Claimed?TEXT("Burial conduit"):TEXT("No conduit"),-188,20,19,White,310,true);
        Text(!D.Claimed?TEXT("An empty equipment slot"):!D.Equipped?TEXT("Carried in your pack"):J.Escaped()?TEXT("Soul Strike   •   Temporary rune"):TEXT("Rune dormant until escape"),-188,46,15,Moss,310);
        if(Button(D.Equipped?TEXT("Q     Unequip"):TEXT("Q     Equip"),-188,86,236,38,Action::Key,0,EKeys::Q,D.Equipped) || Hover)
            Tip(TEXT("Conduit"),D.Claimed?TEXT("Removing this item also removes its temporary spell."):TEXT("Defeat the stag and claim the conduit first."));
        if(J.Won())
        {
            FString Robe=J.WaitingRobe()?(J.Escaped()?TEXT("B     Claim hooded robes"):TEXT("B     Take robes at the stand")):
                D.Robed?TEXT("B     Stow Accursed robes"):TEXT("B     Wear Accursed robes");
            if(Button(Robe,-188,146,312,43,Action::Key,0,EKeys::B,D.Robed))
                Tip(TEXT("Accursed robes"),TEXT("Appearance only. Your conduit and spell access are unchanged."));
        }
        for(int i=0;i<3;++i)
        {
            float Y=-33+i*84;
            const bool Hot=Hit(189,Y,318,75,i==2?Action::None:Action::Key,0,i==0?EKeys::H:EKeys::M);
            Tile(i==0?"Tonic":i==1?"Phial":"Coin",78,Y,66,Hot);
            Text(i==0?TEXT("Health draught"):i==1?TEXT("Mana phial"):TEXT("Gold"),132,Y-12,17,White,152,false,-1);
            Text(FString::FromInt(i==0?D.Tonics:i==1?D.Phials:D.Gold),332,Y-12,21,Gold,50,false,1);
            Text(i==0?TEXT("H    Drink"):i==1?TEXT("M    Drink"):TEXT("Trade currency"),132,Y+13,14,Hot?Pale:Soft,160,false,-1);
            if(Hot)Tip(i==0?TEXT("Health draught"):i==1?TEXT("Mana phial"):TEXT("Gold"),i==0?TEXT("Restores up to 35 life."):i==1?TEXT("Restores up to 30 mana within your recovery limit."):TEXT("Coins found during your journey."));
        }
        if(D.Stage==EJ::Settlement)
        {
            const int R=D.Road.Ring;
            if(R==1 || R==2)
            {
                Image("Ring",-321,190,31,31);
                if(Button(R==2?TEXT("R    Stow ring"):TEXT("R    Wear ring"),-188,191,214,33,Action::Key,0,EKeys::R,R==2))
                    Tip(TEXT("Amber ring"),FString::Printf(TEXT("Spell power   %.0f%%  →  %.0f%%"),J.PowerScale()*100,R==2?100.:J.AccessoryPower*100.));
            }
            Image("Talent",38,191,31,31);
            Button(D.Road.Known.IsEmpty()?TEXT("T   Learn a spell"):TEXT("T   Spell mastery"),190,191,222,33,Action::Key,0,EKeys::T);
        }
        else Image("Line",0,196,540,16);
        Text(FString::Printf(TEXT("Skill points   %d     •     Mastery    %d %s   /   %d Soul     •     %s"),J.Points(),J.Crimson()?D.DrainMastery:D.BoltMastery,J.Crimson()?TEXT("Blood"):TEXT("Void"),D.SoulMastery,J.Won()?J.PassiveName():TEXT("Passive dormant")),0,222,15,White,668);
        Button(TEXT("F10     Save in safety"),-134,265,232,39,Action::Key,0,EKeys::F10);
        Button(TEXT("I     Close"),134,265,232,39,Action::Key,0,EKeys::I);
    }
    void Creation()
    {
        if(J.ShownSlot!=J.Slot){J.PreviewBond.Empty();J.SlotSummary=J.DescribeSlot(&J.PreviewBond);J.ShownSlot=J.Slot;}
        const bool Empty=J.SlotSummary==TEXT("Empty");
        Box(0,0,Edge*2,904,Paint(0x03070a,.31f));
        Plate(0,-313,480,178,false);
        Image("Seal",0,-394,74,74);
        Text(TEXT("Eldermere"),0,-326,49,White,436,true);
        Text(TEXT("T H E    A C C U R S E D"),0,-277,16,Gold,376,true);
        Image("Line",0,-246,400,17);
        Image("Crossing",-181,-319,72,72);
        Image("Crossing",181,-319,72,72);
        Box(0,-214,338,29,Paint(0x090d10,.90f));
        Text(TEXT("B E Y O N D    T H E    C R Y P T"),0,-214,14,Pale,328,true);
        const float X=-425;
        Plate(X,12,356,616);
        Text(TEXT("Characters"),X,-238,28,White,312,true);
        Image("Line",X,-200,274,15);
        Text(TEXT("SELECT A RECORD"),X,-168,13,Gold);
        Button(TEXT("<"),X-122,-122,42,43,Action::Key,0,EKeys::Up);
        Button(TEXT(">"),X+122,-122,42,43,Action::Key,0,EKeys::Down);
        Text(FString::Printf(TEXT("Slot %d     /     3"),J.Slot),X,-138,15,Soft);
        Text(J.SlotSummary,X,-109,21,White,186,true);
        if(Empty)
        {
            Text(TEXT("CHARACTER NAME"),X,-50,13,Gold);
            Box(X,-5,280,48,Bronze);Box(X,-5,278,46,Ink);
            const FString Name=D.Name.IsEmpty()?TEXT("Type a name"):D.Name;
            Text(Name,X,-5,20,D.Name.IsEmpty()?Soft:White,265);
            Text(TEXT("DIFFICULTY"),X,55,13,Gold);
            Button(TEXT("<"),X-116,96,40,40,Action::Key,0,EKeys::Left);
            Button(TEXT(">"),X+116,96,40,40,Action::Key,0,EKeys::Right);
            Text(D.Difficulty==1?TEXT("Standard"):D.Difficulty?TEXT("Hard"):TEXT("Story"),X,96,20,White,184,true);
            Button(TEXT("Tab     Change clothing"),X,163,271,42,Action::Key,0,EKeys::Tab);
            Button(TEXT("Enter     Begin journey"),X,244,282,57,Action::Key,0,EKeys::Enter,true);
        }
        else
        {
            Image("Quill",X,-10,100,100);
            Text(TEXT("Farmer    •    Briarhaven"),X,69,17,White);
            Button(TEXT("F12     Continue"),X,139,273,50,Action::Key,0,EKeys::F12,true);
            Button(TEXT("F11     Load manual save"),X,200,273,48,Action::Key,0,EKeys::F11);
            Text(TEXT("Choose an empty slot to start anew."),X,259,14,Soft,282);
        }
        const float R=425;
        Plate(R,12,356,616);
        const bool Red=Empty?J.Crimson():J.PreviewBond==TEXT("CrimsonSovereign");
        Text(Empty?TEXT("Choose your bond"):TEXT("Permanent bond"),R,-244,24,White,308,true);
        if(Empty)
        {
            Button(TEXT("Unbound Void"),R-76,-192,145,42,Action::Key,0,EKeys::PageUp,!Red);
            Button(TEXT("Crimson Sovereign"),R+76,-192,151,42,Action::Key,0,EKeys::PageDown,Red);
        }
        else Text(TEXT("This character is already bound."),R,-192,15,Soft,292);
        if(Empty || !J.PreviewBond.IsEmpty())
        {
            Image(Red?"Drain":"Void",R,-83,107,107);
            Image("Seal",R,-83,153,153,Gold,J.LessFlash?0:Time*.038f);
            Text(Red?TEXT("The Crimson Sovereign"):TEXT("The Unbound Void"),R,9,23,White,309,true);
            Text(Red?TEXT("Blood    •    Gravity    •    Soul"):TEXT("Void    •    Gravity    •    Soul"),R,42,15,Gold,288);
            Text(Red?TEXT("Steal vitality to survive at close range."):TEXT("Strike from range with precise bolts."),R,73,15,Soft,300);
            Image("Line",R,97,204,14);
            Text(Red?TEXT("Sanguine Drain"):TEXT("Void Bolt"),R,126,20,White,300,true);
            Text(Red?TEXT("Hold to draw life and mana from a foe."):TEXT("Hits restore mana."),R,153,15,Soft,302);
            Image(Red?"Vitality":"Hunger",R-108,192,31,31);
            Text(Red?TEXT("Forbidden Vitality"):TEXT("Void Hunger"),R,193,19,White,236,true);
            Text(Red?TEXT("After victory, Blood damage heals you."):TEXT("After victory, kills restore mana."),R,220,15,Soft,305);
        }
        if(Empty)Text(TEXT("This bond is permanent."),R,265,15,Gold);
        Plate(0,242,336,92,false);
        Text(!Empty?J.SlotSummary:D.Name.IsEmpty()?TEXT("The Farmer"):D.Name,0,225,23,White,298,true);
        Text(TEXT("Briarhaven    •    Valemere"),0,261,16,Gold);
        Button(TEXT("Esc     Menu"),0,364,225,48,Action::Key,0,EKeys::Escape);
    }
    void Grimoire()
    {
        Box(0,0,Edge*2,901,Paint(0x07070b,.6f));
        Plate(0,-64,844,627);
        Image(J.Escaped()?"Corruption":"Seal",0,-329,68,68);
        Text(TEXT("Grimoire"),0,-269,34,White,540,true);
        Text(J.Escaped()?FString::Printf(TEXT("%s     •     Corruption %d%%"),J.BondName(),int(C.Corruption)):J.BondName(),0,-227,16,Gold);
        Image("Line",0,-195,685,16);
        Text(FString::Printf(TEXT("Equip to slot %d"),PC.Selected+1),-148,-151,21,Gold,326,true);
        Text(TEXT("Key bindings"),243,-151,21,Gold,240,true);
        Box(94,12,1,291,Bronze);
        for(int i=0;i<5;++i)
        {
            float Y=-94+i*52;
            FString Title=i==4?TEXT("Ultimate (sealed)"):FString::Printf(TEXT("Slot %d"),i+1);
            Button(PC.Binding==i?TEXT("Press a key..."):Title+TEXT("     ·     ")+VellumKeyName(C.Keys[i]),244,Y,239,43,Action::Bind,i,EKeys::Invalid,PC.Binding==i);
        }
        for(int i=0;i<C.Available.Num();++i)
        {
            const int Id=C.Available[i];
            if(!C.Allowed(Id))continue;
            const auto& Art=C.Library[Id];
            float Y=C.Available.Num()>2?-87+i*94:-62+i*134;
            float RowH=C.Available.Num()>2?89:123;
            bool Selected=C.Slots.IsValidIndex(PC.Selected) && C.Slots[PC.Selected]==Id;
            bool Hot=Hit(-150,Y,444,RowH,Action::Ability,i);
            Box(-150,Y,444,RowH,Hot?Gold:Selected?Bronze:Paint(0x39332e));
            Box(-150,Y,442,RowH-2,Hot?Paint(0x302735):Ink);
            if(i==UI.Focus)Box(-370,Y,4,RowH-13,Gold);
            Tile(*Icon(Id),-317,Y,83,Hot || Selected);
            Text(Art.Label,-256,Y-31,20,White,252,true,-1);
            Text(Id==Starter::Drain?FString::Printf(TEXT("Generator   •   %.0f mana to begin"),Art.Cost):Id==Starter::Bolt?TEXT("Learned    •    Generator"):FString::Printf(TEXT("%s   •   %.0f mana   •   %.1fs"),Id==Starter::Soul && !J.LearnedSoul()?TEXT("Rune"):TEXT("Learned spender"),Art.Cost,Art.Recharge),-256,Y+1,14,Gold,308,false,-1);
            Text(Id==Starter::Drain?TEXT("Hold to siphon life and mana."):Id==Starter::Bolt?TEXT("Aim a bolt. Hits restore mana."):Id==Starter::Pulse?TEXT("Burst around your body."):Id==Starter::Lance?TEXT("Aim a blood lance."):TEXT("Target an enemy to strike its soul."),-256,Y+30,15,Soft,306,false,-1);
            if(Hot)Tip(Art.Label,Id==Starter::Drain?TEXT("Keep your target in sight. Release or dodge to break contact."):Id==Starter::Bolt?FString::Printf(TEXT("Restores up to %.0f mana on hit. Misses give no mana."),J.HitMana):Id==Starter::Soul && !J.LearnedSoul()?TEXT("Temporary until learned. Lost on unequip."):Id==Starter::Lance?TEXT("High corruption also costs health."):TEXT("Permanently learned. Costs mana."));
        }
        if(!J.Escaped())Text(TEXT("Only the first slot is open in the crypt."),-150,80,15,Soft,404);
        else if(!D.Equipped && !J.LearnedSoul() && C.Available.Num()<2)Text(TEXT("Equip the conduit in your pack for Soul Strike."),-150,80,15,Soft,410);
        if(Tooltip.IsEmpty())Text(J.Combat()?TEXT("Leave combat to change spells."):TEXT("Choose a slot below, then select a spell. Click a key to change it."),0,169,15,White,720);
        if(Tooltip.IsEmpty())Text(TEXT("Left / Right    Slot      •      Up / Down    Spell      •      Enter    Assign      •      Tab    Close"),0,207,14,Gold,739);
        Bar();
    }
    void Pause()
    {
        const bool Options=PC.bOptions,Quit=PC.bQuitConfirm;
        Box(0,0,Edge*2,901,Paint(0x04060b,.7f));
        const int Rows=PC.MenuRows();
        const float H=Options?796:Quit?391:542,T=-H/2;
        Plate(0,0,525,H);
        Image(Options?"Steps":D.Stage==EJ::Settlement?"Crossing":"Seal",0,T+48,73,73);
        Text(Quit?TEXT("Quit to desktop?"):Options?TEXT("Settings"):TEXT("Eldermere"),0,T+109,32,White,435,true);
        Text(Options?TEXT("DISPLAY   /   ACCESSIBILITY"):Quit?TEXT("Progress since your last save will be lost."):J.State.Stage==EJ::Create?TEXT("THE ACCURSED"):TEXT("PAUSED"),0,T+147,15,Gold,440);
        Image("Line",0,T+172,374,16);
        TArray<FString> Labels={D.Stage==EJ::Create?TEXT("Back"):TEXT("Resume"),TEXT("Settings"),TEXT("Return to characters"),TEXT("Quit to desktop")};
        if(Quit)Labels={TEXT("Stay"),TEXT("Quit to desktop")};
        if(Options)
        {
            auto Flag=[](const TCHAR* Name,bool On){return FString(Name)+(On?TEXT("     /     On"):TEXT("     /     Off"));};
            auto* Percent=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
            Labels={FString::Printf(TEXT("TSR render scale     /     %.0f%%"),Percent?Percent->GetFloat():100.f),
              Flag(TEXT("Enemy health bars"),J.R->ShowBars),Flag(TEXT("Damage numbers"),J.R->Numbers),
              J.Learned()?TEXT("Spell bindings     /     Resume"):TEXT("Bindings unlock with your starter"),
              Flag(TEXT("Context hints"),!J.HiddenTips),Flag(TEXT("Reduce flashes"),J.LessFlash),
              Flag(TEXT("Minimal HUD"),J.ReducedHUD),Flag(TEXT("Large subtitles"),J.LargeText),
              Flag(TEXT("Minimap"),J.ShowMap),Flag(TEXT("Quest tracker"),J.ShowTracker),TEXT("World map    /    ")+J.AtlasKey.ToString(),TEXT("Back")};
        }
        for(int i=0;i<Rows;++i)
            Button(Labels[i],0,T+212+i*(Options?46:51),390,Options?39:43,Action::Option,i,EKeys::Invalid,PC.Highlight==i);
        if(!Quit && !Options && D.Stage!=EJ::Create)
        {
            Button(TEXT("F10     Save in safety"),0,148,296,41,Action::Key,0,EKeys::F10);
            Text(TEXT("Leaving keeps only your last save."),0,195,14,Soft);
        }
        Text(TEXT("Esc    Back     •     Arrows    Select     •     Enter    Confirm"),0,H/2-40,14,Gold,425);
    }
    void Death()
    {
        Box(0,0,Edge*2,902,Paint(0x11080b,.76f));
        Plate(0,0,590,392);
        Image("Stag",0,-124,91,91);
        Text(TEXT("You have fallen"),0,-41,34,White,526,true);
        Text(TEXT("Return to your last safe checkpoint with full life and mana."),0,11,16,Soft,500);
        Image("Line",0,49,410,17);
        Button(TEXT("Enter     Retry"),-116,116,207,50,Action::Key,0,EKeys::Enter,true);
        Button(TEXT("Esc     Characters"),116,116,207,50,Action::Key,0,EKeys::Escape);
    }
    void Subtitle(const FString& Line,float Y)
    {
        FString Speaker,Words;
        if(!Line.Split(TEXT("    /    "),&Speaker,&Words))Words=Line;
        const bool Named=!Speaker.IsEmpty();
        float Size=J.LargeText?23:UI.SubtitleSize;
        auto Font=FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(Size*.75f));
        const bool Wrap=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Words,Font).X>822;
        FString Rest;
        if(Wrap)
        {
            int Split=Words.Len()/2;
            while(Split>0 && Words[Split]!=' ')--Split;
            if(Split>0){Rest=Words.Mid(Split+1);Words.LeftInline(Split);}
        }
        const float H=60+(Named?25:0)+(Wrap?31:0);
        Box(0,Y,899,H,Paint(0x07090e,.9f));
        Image("Line",0,Y-H/2,636,12);
        float B=Y-H/2+26;
        if(Named){Text(Speaker,0,B,17,Gold,750,true);B+=28;}
        Text(Words,0,B,Size,White,837);
        if(Wrap)Text(Rest,0,B+31,Size,White,837);
    }
    void Cinematic()
    {
        Box(0,-415,Edge*2,70,Ink);Box(0,415,Edge*2,70,Ink);
        if(D.Stage==EJ::Dawn)
        {
            float Opacity=FMath::SmoothStep(0.f,1.4f,J.SceneTime)*(1-FMath::SmoothStep(16.f,19.f,J.SceneTime));
            auto Tint=Gold;Tint.A=Opacity;
            Image("Seal",0,-180,144,144,Tint,J.LessFlash?0:J.SceneTime*.024f);
            Text(TEXT("The Black Dawn"),0,-52,43,Tint,720,true);
            Image("Line",0,-2,390,21,Tint);
            Text(TEXT("Everlight     •     Fifteen years earlier"),0,43,19,Tint);
        }
        if(!J.Line.IsEmpty())Subtitle(J.Line,283);
        if(D.Stage==EJ::Fall || D.Stage==EJ::Arrival)
        {
            float Darkness=D.Stage==EJ::Fall?FMath::SmoothStep(1.73f,2.36f,J.SceneTime):1-FMath::SmoothStep(.02f,.34f,J.Age);
            if(Darkness>0)Box(0,0,Edge*2,902,FLinearColor(0,0,0,Darkness));
        }
    }
    void Stroke(TArray<FVector2f> Points,FLinearColor Colour,float Width=1)
    {
        for(auto& V:Points)V=V*S+FVector2f(G.GetLocalSize()*.5);
        FSlateDrawElement::MakeLines(Out,Layer++,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,Colour,true,Width*S);
    }
    void Needle(float X,float Y,float Size,float Angle)
    {
        const FVector2f P(X,Y),F(FMath::Sin(Angle)*Size,-FMath::Cos(Angle)*Size),R(-F.Y*.61f,F.X*.61f);
        TArray<FVector2f> Arrow{P+F,P-F+R,P-F*.48f,P-F-R,P+F};
        Stroke(Arrow,Ink,5);Stroke(Arrow,White,2.6f);
    }
    void Diamond(float X,float Y,float Size)
    {
        TArray<FVector2f> Mark{{X,Y-Size},{X+Size*.78f,Y},{X,Y+Size},{X-Size*.78f,Y},{X,Y-Size}};
        Stroke(Mark,Ink,5);Stroke(Mark,Pale,2);
        Box(X,Y,4,4,Pale);
    }
    void WorldChart()
    {
        Box(0,0,Edge*2,900,Paint(0x070a0d,.97f));
        const float Half=FMath::Min(Edge-46,872.f);
        Plate(0,0,Half*2+48,842);
        Box(0,0,Half*2,650,Paint(0x10151a));
        const auto Here=J.W->GetActorLocation();
        const float Step=J.Magnify*(J.Escaped()?.375f:2.55f);
        if(J.Dragging && Mouse.X>-9000)
        {
            if(J.LastPointer.X>-9000)J.AtlasOffset+=Mouse-J.LastPointer;
            J.LastPointer=Mouse;
        }
        const double Limit=(J.Escaped()?840.:128.)*Step;
        auto Offset=J.AtlasOffset+FVector2D(-Here.Y,Here.X)*(Step/J.Cell);
        Offset.X=FMath::Clamp(Offset.X,-Limit,Limit);
        Offset.Y=FMath::Clamp(Offset.Y,-Limit,Limit);
        J.AtlasOffset=Offset-FVector2D(-Here.Y,Here.X)*(Step/J.Cell);
        for(int I=-4;I<=4;++I)
        {
            Box(Half*I*.2f,0,1,650,Paint(0x22282a));
            Box(0,65*I,Half*2,1,Paint(0x22282a));
        }
        Box(0,-324,Half*2,1,Bronze);Box(0,324,Half*2,1,Bronze);
        const FLinearColor Palette[]={Paint(0x657260),Paint(0xc09b65),Paint(0x456d7a),Paint(0x776b59)};
        for(auto Run:J.InkRuns)
        {
            const float Y=Offset.Y-Step*Run.X;
            const float Left=FMath::Max(-Half,float(Offset.X+Step*(Run.Y-.5)));
            const float Right=FMath::Min(Half,float(Offset.X+Step*(Run.Y+(Run.Z>>2)-.5)));
            if(Right<=Left || fabs(Y)+Step*.5>322)continue;
            FSlateDrawElement::MakeBox(Out,Layer,Geo((Left+Right)/2,Y,Right-Left+.23f,Step+.26f),
               FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Palette[Run.Z&3]);
        }
        ++Layer;
        auto Pin=[&](FVector Point,FString Caption,bool Quest=false)
        {
            const int N=FMath::RoundToInt(Point.X/J.Cell),E=FMath::RoundToInt(Point.Y/J.Cell);
            if(!J.Known(N,E))return;
            float X=Offset.X+E*Step,Y=Offset.Y-N*Step;
            if(fabs(X)>Half-10 || fabs(Y)>302)return;
            FName Emblem=Quest?"Errand":Caption.Contains(TEXT("Crypt"))?"Steps":Caption==TEXT("Ruins")?"Relic":
                Caption.Contains(TEXT("Optional"))?"Skirmish":Caption.Contains(TEXT("Shop"))?"Shop":"Crossing";
            Box(X,Y,23,23,Ink);Image(Emblem,X,Y,22,22);
            if((J.Magnify>=6 || FVector2D::Distance(Mouse,{X,Y})<14) && fabs(X)<Half-87)
            {
                Box(X,Y-23,164,22,Ink);
                Text(Caption,X,Y-23,14,Quest?Pale:White,159);
            }
        };
        if(J.Escaped())
        {
            Pin({800,416,0},TEXT("Ashford Crossing"));
            if(D.Road.Offered>=0)Pin(CrossingData::Point(CrossingData::Camp+D.Road.Offered),TEXT("Optional hunt"));
            if(J.Magnify>22)Pin(CrossingData::Point(CrossingData::Shop),TEXT("Shop"));
            Pin({3014,736,0},TEXT("Crypt steps"));
            for(auto Pt:{FVector(-64,-9,0),FVector(-214,79,0),FVector(-131,217,0),FVector(-18,-104,0),FVector(125,-244,0),FVector(303,141,0),FVector(437,49,0)})Pin(Pt*100,TEXT("Farmstead"));
            for(auto Pt:{FVector(-96,111,0),FVector(-346,-246,0),FVector(-206,-153,0),FVector(58,8,0),FVector(197,19,0),FVector(379,-235,0),FVector(315,-76,0),FVector(-35,334,0),FVector(-20,-408,0)})Pin(Pt*100,TEXT("Ruins"));
            for(auto E:FValeMarch::Bridges())Pin({March::River(E)*100,E*100,0},TEXT("Bridge"));
        }
        else if(J.R->bVale){Pin({-21,-228,0},TEXT("Briarhaven"));Pin({1300,100,0},TEXT("Old arch"));}
        else {Pin({-6450,-1800,0},TEXT("Landing"));Pin({1660,0,0},TEXT("Burial chamber"));Pin({5520,0,0},TEXT("Ascent"));}
        if(J.HasGuide)
        {
            FVector Goal=J.Objective();
            if(!J.Known(FMath::RoundToInt(Goal.X/J.Cell),FMath::RoundToInt(Goal.Y/J.Cell)))Goal=J.NextPoint;
            Pin(Goal,TEXT("Objective"),true);
        }
        if(fabs(J.AtlasOffset.X)<Half-16 && fabs(J.AtlasOffset.Y)<304)
            Needle(J.AtlasOffset.X,J.AtlasOffset.Y,13,FMath::DegreesToRadians(J.W->GetActorRotation().Yaw));
        Text(J.Escaped()?TEXT("Valemere"):J.R->bVale?TEXT("Briarhaven"):TEXT("Burial crypt"),0,-373,32,White,490,true);
        Text(TEXT("N   ↑"),Half-56,-366,19,Gold,106,true);
        Text(FString::Printf(TEXT("%.1f ×"),J.Magnify),-Half+65,-366,17,Gold);
        Text(TEXT("Drag to pan    •    Wheel to zoom    •    Home to centre    •    Esc to close"),0,357,17,White,780);
        Text(TEXT("Arrow   You     /     Diamond   Objective     /     Square   Known place     /     Hover for names"),0,389,14,Gold,820);
    }
    void Compass()
    {
        const float X=Edge-156,Y=-296,Radius=105,Scale=.069f;
        const FVector Here=J.W->GetActorLocation();
        const bool Outside=J.R->bVale;
        const int A=FMath::RoundToInt(Here.X/J.Cell),B=FMath::RoundToInt(Here.Y/J.Cell);
        Hit(X,Y,248,248,Action::None);
        // Each span on the same layer uses the white brush, so Slate can batch the chart.
        auto Band=[&](float CX,float CY,float Width,float Height,FLinearColor Colour)
        {
            if(Width>0)FSlateDrawElement::MakeBox(Out,Layer,Geo(CX,CY,Width,Height),FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Colour);
        };
        for(int I=-55;I<=55;++I)
            Band(X,Y+I*2,2*FMath::Sqrt(111.f*111-I*I*4),2.2f,Paint(0x0c1014,.96f));
        ++Layer;
        const FLinearColor Swatches[]={Ink,Paint(0x42524b),Paint(0x907557),Paint(0x585555),Paint(0x877469)};
        for(int I=A-26;I<=A+26;++I)
        {
            float DY=(Here.X-I*J.Cell)*Scale;
            if(FMath::Abs(DY)>=Radius)continue;
            float Limit=FMath::Sqrt(Radius*Radius-DY*DY);
            int Run=0;
            float Start=-Limit;
            for(int K=B-27;K<=B+27;++K)
            {
                float DX=((K-.5f)*J.Cell-Here.Y)*Scale;
                if(DX< -Limit-J.Cell*Scale)continue;
                int Colour=0;
                if(DX<Limit && J.Known(I,K))
                {
                    // Same centreline and north spur as ValeTerrain.py, in metres.
                    double N=I*J.Cell*.01,E=K*J.Cell*.01;
                    bool Road=FMath::Abs(E-3.6*FMath::Sin(.26*N)-.13*N)<1.45 ||
                        (E> -6 && FMath::Abs(N+3-1.55*FMath::Sin(.33*E))<1.05);
                    if(J.Escaped())Road=March::Road(N,E)<1.6;
                    Colour=Outside?(Road?2:1):(N>35.5 && N<44?4:3);
                }
                if(Colour!=Run)
                {
                    const float End=FMath::Clamp(DX,-Limit,Limit);
                    if(Run)Band(X+(Start+End)*.5f,Y+DY,End-Start+.24f,J.Cell*Scale+.29f,Swatches[Run]);
                    Run=Colour;Start=End;
                }
                if(DX>=Limit)break;
            }
        }
        ++Layer;
        auto Local=[&](FVector Pt){return FVector2f((Pt.Y-Here.Y)*Scale,(Here.X-Pt.X)*Scale);};
        if(J.HasGuide)
        {
            FVector Start=Here;
            for(int I=1;I<J.GuidePath.Num();++I)
            {
                auto End=J.GuidePath[I];
                const int Steps=FMath::CeilToInt(FVector::Dist2D(Start,End)/112);
                for(int K=1;K<=Steps;++K)
                {
                    auto Pt=FMath::Lerp(Start,End,double(K)/Steps);
                    auto Dot=Local(Pt);
                    if(Dot.Size()>92 || !J.Known(FMath::RoundToInt(Pt.X/J.Cell),FMath::RoundToInt(Pt.Y/J.Cell)))break;
                    Band(X+Dot.X,Y+Dot.Y,2.6f,2.6f,Pale);
                }
                Start=End;
            }
            ++Layer;
            auto P=Local(J.NextPoint);
            if(P.Size()>93)P=P.GetSafeNormal()*93.f;
            if(P.Size()<18)P=P.IsNearlyZero()?FVector2f(0,-18):P.GetSafeNormal()*18.f;
            Diamond(X+P.X,Y+P.Y,8);
        }
        if(!Outside)
        {
            for(auto Place:{FVector(-6450,-1800,0),FVector(5520,0,160)})
            {
                auto P=Local(Place);
                if(P.Size()<94 && P.Size()>15 && J.Known(FMath::RoundToInt(Place.X/J.Cell),FMath::RoundToInt(Place.Y/J.Cell)) &&
                   (!J.HasGuide || FVector::Dist2D(Place,J.NextPoint)>200))
                    Stroke({{X+P.X-5,Y+P.Y+6},{X+P.X-5,Y+P.Y-2},{X+P.X,Y+P.Y-7},{X+P.X+5,Y+P.Y-2},{X+P.X+5,Y+P.Y+6}},White,2);
            }
        }
        if(D.Stage==EJ::Settlement)
        {
            if(D.Road.Offered>=0)
            {
                const auto Point=CrossingData::Point(CrossingData::Camp+D.Road.Offered);
                auto Q=Local(Point);
                if(Q.Size()<97 && J.Known(FMath::RoundToInt(Point.X/J.Cell),FMath::RoundToInt(Point.Y/J.Cell)))
                    Image("Skirmish",X+Q.X,Y+Q.Y,23,23);
            }
            auto Home=Local(FVector(800,416,0));
            if(Home.Size()>93)Home=Home.GetSafeNormal()*93.f;
            if(Home.Size()>16)
            {
                float HX=X+Home.X,HY=Y+Home.Y;
                Box(HX,HY,19,19,Ink);
                Stroke({{HX-5,HY+5},{HX-5,HY-1},{HX,HY-6},{HX+5,HY-1},{HX+5,HY+5},{HX-5,HY+5}},Pale,2);
            }
        }
        Needle(X,Y,10,FMath::DegreesToRadians(float(J.W->GetActorRotation().Yaw)));
        Image("Rim",X,Y,303,303);
        Box(X,Y-109,27,22,Ink);Text(TEXT("N"),X,Y-109,17,Pale,23,true);
        Box(X,Y+116,197,27,Ink);Text(J.Area(),X,Y+116,16,White,185,true);
    }
    void Ledger()
    {
        Box(0,0,Edge*2,902,Paint(0x030609,.54f));
        Plate(0,0,596,688);
        Image("Quill",0,-297,60,60);
        Text(TEXT("Journal"),0,-240,33,White,455,true);
        Image("Line",0,-207,407,15);
        Text(J.Quest(),0,-169,23,Gold,510,true);
        Text(J.ActionText(),0,-129,18,White,510);
        Text(J.Won() && !D.Claimed?TEXT("E    Claim your conduit at any time"):J.Area(),0,-96,15,Moss,510);
        Image("Line",0,-67,366,13);
        Text(TEXT("YOUR JOURNEY"),0,-36,14,Gold);
        int N=0;
        if(D.Stage==EJ::Settlement)
        {
            const TCHAR* Entries[]={TEXT("Elin needs help by the well"),TEXT("Agreed to find the missing cart"),TEXT("Found the broken fence"),TEXT("Traced the spilled rye"),TEXT("Recovered the harness"),TEXT("Cleared the woodland road"),TEXT("Returned the harness   •   Amber ring awarded")};
            for(int K=D.Road.Cart;K>0 && N<5;--K)Text(Entries[K],0,-2+33*N++,17,White,489);
            if(!D.Road.Cart)Text(Entries[0],0,-2+33*N++,17,White,489);
            if(D.Road.Offered>=0)Text(FString(TEXT("Optional   •   "))+CrossingData::Places[CrossingData::Camp+D.Road.Offered].Title,0,-2+33*N++,17,Gold,465);
        }
        if(D.Claimed){Text(TEXT("Claimed the burial conduit"),0,-2+33*N,17,White);++N;}
        for(int I=int(D.Stage)-1;I>=int(EJ::Farm) && N<7;--I)
        {
            auto Entry=J.Accomplished(EJ(I));
            if(!Entry.IsEmpty()){Text(Entry,0,-2+N*33,17,Soft,480);++N;}
        }
        if(!N)Text(TEXT("Your journey begins in Briarhaven."),0,22,17,Soft);
        Image("Line",0,229,407,15);
        Button(TEXT("F    Close journal"),0,278,227,42,Action::Key,0,EKeys::F);
    }
    void Guide()
    {
        if(J.ShowMap)
        {
            Compass();
            Button(J.AtlasKey.ToString()+TEXT("    World map"),Edge-156,-167,161,31,Action::Key,0,J.AtlasKey);
        }
        if(D.Stage==EJ::Settlement && D.Road.Offered>=0 && !J.ReducedHUD)
        {
            int Site=CrossingData::Camp+D.Road.Offered;
            Plate(0,-298,395,64,false);
            Image("Skirmish",-165,-298,38,38);
            Text(CrossingData::Places[Site].Title,13,-310,17,Gold,320,true);
            Text(J.Fighting>=0?TEXT("Clear the beasts"):FString::Printf(TEXT("Optional   •   %.0f m    /    E to investigate"),FVector::Dist2D(J.W->GetActorLocation(),CrossingData::Point(Site))*.01),13,-286,15,White,312);
        }
        const bool Claim=J.Won() && !D.Claimed;
        const float X=Edge-196,Y=J.ShowMap?-79:-357;
        if(J.ShowTracker)
        {
            Plate(X,Y,350,141,false);
            Text(J.Quest(),X,Y-46,20,Pale,326,true);
            Image("Line",X,Y-25,221,10);
            Text(J.ActionText(),X,Y-3,16,White,328);
            FString Cue;
            if(Claim)Cue=TEXT("E   Claim conduit   •   Optional");
            else if(D.Stage==EJ::First || D.Stage==EJ::Seal || D.Stage==EJ::Gallery || D.Stage==EJ::Stag)
                Cue=(J.Crimson()?FString(TEXT("Hold ")):FString())+VellumKeyName(C.Keys[0])+TEXT("   ")+J.SpellName();
            else if(J.HasGuide && J.DistanceLeft>145)Cue=FString::Printf(TEXT("%.0f m along the path"),J.DistanceLeft/100);
            else Cue=J.InteractText();
            Text(Cue,X-60,Y+36,15,Moss,191);
            Button(TEXT("F    Journal"),X+101,Y+37,113,33,Action::Key,0,EKeys::F);
            Hit(X-73,Y+30,195,68,Action::None);
            Hit(X,Y-24,350,87,Action::None);
        }
        if(J.FeedbackTime>0 && J.ShowTracker && D.Stage!=EJ::Stag)
        {
            Box(0,-379,448,49,Paint(0x071010,.92f));
            Text(J.Feedback,0,-380,17,Moss,428);
            Image("Line",0,-354,251,12);
        }
        auto Prompt=J.InteractText();
        if(!Prompt.IsEmpty())Button(TEXT("E      ")+Prompt,0,111,303,42,Action::Key,0,EKeys::E,true);
        if(!J.HasGuide || (!Prompt.IsEmpty() && !Claim && !Prompt.StartsWith(TEXT("Optional"))))return;
        const bool NPC=D.Stage==EJ::Request || D.Stage==EJ::Surface;
        const bool Hunt=D.Stage==EJ::First || D.Stage==EJ::Gallery;
        FVector2D P;
        if(!PC.ProjectWorldLocationToScreen(J.NextPoint+FVector(0,0,J.AtCorner?50:NPC?220:Hunt?188:117),P))return;
        P=(P-UI.Screen*.5f)/UI.Scale(UI.Screen);
        const double Clamp=FMath::Max3(1.,FMath::Abs(P.X)/FMath::Min(Edge-385.f,670.f),FMath::Abs(P.Y)/174);
        P/=Clamp;
        if(P.Size()<62)P.Y=-74;
        if(Prompt.Len() && FMath::Abs(P.X)<180 && P.Y>60)P.X=190;
        const bool TravelPin=!Hunt && D.Stage!=EJ::Seal && !J.GuidePath.IsEmpty();
        const bool Hot=TravelPin && Hit(P.X,P.Y-7,122,51,Action::Waypoint,int(D.Stage));
        Box(P.X,P.Y-19,122,24,Hot?Paint(0x644122):Paint(0x06080a,.89f));
        FString Name=D.Stage==EJ::Settlement?TEXT("Cart trail"):J.AtCorner?TEXT("Path"):D.Stage==EJ::Seal?(J.Crimson()?TEXT("Living seal"):TEXT("Violet seal")):NPC?TEXT("Speak"):Hunt?TEXT("Defeat"):D.Stage==EJ::Farm?TEXT("Grain"):D.Stage==EJ::Arrival?TEXT("Whisper"):D.Stage==EJ::Escort?TEXT("Mill path"):D.Stage==EJ::Flight?TEXT("Old arch"):D.Stage==EJ::Victory?(J.WaitingRobe()?TEXT("Robes"):TEXT("Daylight")):TEXT("Vigil");
        if(Hot)Name=J.DistanceLeft>3200?TEXT("Walk closer"):TEXT("Walk here");
        else if(Clamp>1)Name+=FString::Printf(TEXT("  %.0f m"),J.DistanceLeft/100);
        Text(Name,P.X,P.Y-19,14,Pale,102);
        if(Clamp>1)Needle(P.X,P.Y+6,9,FMath::Atan2(P.X,-P.Y));
        else Diamond(P.X,P.Y+6,10);
    }
    void Objectives()
    {
        const bool Stag=D.Stage==EJ::Stag && J.Boss.IsValid();
        if(!J.ReducedHUD && !Stag)
        {
            const float L=178-Edge;
            Hit(L,-385,302,84,Action::None);
            Plate(L,-385,302,84,false);
            Image("Seal",L-108,-386,65,65);
            Text(D.Name,L+32,-401,21,White,203,true);
            Text(J.BondName(),L+32,-370,15,Gold,198);
            Button(TEXT("Esc    Menu"),L-90,-316,121,34,Action::Key,0,EKeys::Escape);
            if(J.Learned())Button(TEXT("Tab    Spells"),L+54,-316,143,34,Action::Key,0,EKeys::Tab);
        }
        Guide();
        if(Stag)
        {
            float W=476*FMath::Clamp(J.Boss->Life/J.Boss->MaxLife,0.f,1.f);
            Plate(0,-380,610,86,false);
            Tile("Stag",-258,-381,75,true);
            Text(TEXT("Corrupted stag"),24,-395,23,White,457,true);
            Box(25,-361,480,18,Bronze);Box(25,-361,478,16,Ink);
            Box(-213+W*.5f,-361,W,14,Paint(0xa82b32));
            Box(-213+W*.5f,-367,W,2,Paint(0xe67357));
            for(int i=1;i<4;++i)Box(-213+i*119,-361,2,14,Ink);
            static const TCHAR* Titles[]={TEXT("Antler sweep"),TEXT("Charge"),TEXT("Stomp"),TEXT("Rupture")};
            if(J.Windup>0 || J.Heat>0){Plate(0,-308,240,39,false);Text(Titles[J.Heat>0?3:J.Pattern%4],0,-308,17,Pale,214,true);}
        }
        auto Here=J.W->GetActorLocation();
        const FString Prompt=J.InteractText();
        if(!J.ReducedHUD && !Stag && Prompt.IsEmpty() && J.Learned() && Tooltip.IsEmpty())
        {
            FVector Ground;
            AActor* Target=nullptr;
            if(PC.Cursor(Ground,Target) && Target && Target->ActorHasTag("Selectable"))
            {
                const bool Seal=J.Sigil.Get()==Target;
                const bool Remains=Target->ActorHasTag("Remains");
                Box(0,145,252,33,Paint(0x08090e,.89f));
                Text(Seal?(J.Crimson()?TEXT("Living seal"):TEXT("Unstable seal")):Remains?TEXT("Remains"):TEXT("Hostile creature"),0,145,16,Gold,225,true);
            }
        }
        if(!J.HiddenTips && !J.ReducedHUD && J.HintTime<=0 && C.Active<0 && Tooltip.IsEmpty())
        {
            FString TipText;
            if(D.Stage<=EJ::Flight)TipText=TEXT("Click or hold to walk    •    Wheel to zoom    •    Space to dodge    •    J to hide hints");
            else if(D.Stage==EJ::Arrival)TipText=TEXT("My ribs... I can't climb back. Where is that voice coming from?");
            else if(D.Stage==EJ::Seal)TipText=Here.Y>1300?(D.Cache?TEXT("The offering is gone. Return to the hall."):TEXT("Search beyond the rows of urns.")):
                Here.Y<-1300?(D.Vault?TEXT("Return to the doors."):TEXT("Examine the inscribed tomb between the lamps.")):J.Crimson()?TEXT("Hold ")+VellumKeyName(C.Keys[0])+TEXT(" on the pulsing growth until it withers. Release resets it."):VellumKeyName(C.Keys[0])+TEXT("    Aim at the violet seal. Explore the side tombs before leaving.");
            else if(D.Stage==EJ::First || D.Stage==EJ::Gallery)TipText=J.Crimson()?FString::Printf(TEXT("Hold %s on a foe   •   %.0f mana to begin   •   Release or dodge to stop   •   Keep in sight"),*VellumKeyName(C.Keys[0]),C.Library[Starter::Drain].Cost):VellumKeyName(C.Keys[0])+TEXT("    Aim at an enemy and cast. Dodge a gold warning with Space.");
            else if(Stag)TipText=J.Crimson()?TEXT("Space to dodge. Hold your cast during the stag’s recovery."):J.Task();
            else if(J.Escaped())TipText=FString::Printf(TEXT("Tab    Four spell slots    •    Corruption awakened    •    %s active"),J.PassiveName());
            else if(J.Won())TipText=TEXT("I    Pack    •    Q    Conduit    •    F10    Save in safety");
            else TipText=TEXT("Press E to face the stag. A checkpoint protects your progress.");
            Box(0,236,698,41,Paint(0x090b0f,.86f));Text(TipText,0,236,16,White,672);
        }
    }
    void Messages()
    {
        if(J.Diagnostics && UI.LastPage==0)
        {
            Box(0,-253,605,33,Ink);
            Text(FString::Printf(TEXT("%s   /   %s    %.0f FPS   %.1f ms   %s"),*J.W->GetWorld()->GetMapName(),*UEnum::GetValueAsString(D.Stage),1000.f/FMath::Max(J.FrameMs,1.f),J.FrameMs,*J.LastIssue),0,-253,14,White,582);
        }
        const bool Banner=J.ShowTracker && !J.ReducedHUD && J.FeedbackTime>0 && J.Feedback==J.Notice;
        if(UI.LastPage==0 && J.HintTime>0 && Tooltip.IsEmpty() && !J.FailedSave && !Banner)Subtitle(J.Notice,218);
        else if((J.HintTime>0 && (J.Pack || UI.LastPage==1)) || J.FailedSave)
        {
            const float Y=UI.LastPage==1?414:-355;
            Plate(0,Y,682,45,false);Text(J.Notice,0,Y,16,Gold,664);
        }
        if(PC.Until>J.W->GetWorld()->GetTimeSeconds() && (UI.LastPage==0 || PC.bBook))
        {
            float Y=PC.bBook?-410:-209;
            Box(0,Y,580,40,Ink);Text(PC.Message,0,Y,16,Pale,549);
        }
    }
    void Finish()
    {
        if(!Tooltip.IsEmpty())
        {
            const float Y=J.Pack?370:PC.bBook?193:213;
            Plate(0,Y,506,76,false);
            Text(Tooltip,0,Y-15,18,Gold,468,true);
            Text(Detail,0,Y+13,15,White,480);
        }
    }
};
}
void UVellum::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    SetVisibility(ESlateVisibility::HitTestInvisible);
    for(const TCHAR* Name:{TEXT("Rim"),TEXT("Line"),TEXT("Corner"),TEXT("Hide"),TEXT("Seal"),TEXT("Socket"),TEXT("Drain"),TEXT("Void"),TEXT("Soul"),TEXT("Tonic"),TEXT("Phial"),TEXT("Bag"),TEXT("Dodge"),TEXT("Conduit"),TEXT("Stag"),TEXT("Lock"),TEXT("Coin"),TEXT("Quill"),TEXT("Pulse"),TEXT("Lance"),TEXT("Hunger"),TEXT("Vitality"),TEXT("Hood"),TEXT("Ring"),TEXT("XP"),TEXT("Talent"),TEXT("Errand"),TEXT("Skirmish"),TEXT("Crossing"),TEXT("Shop"),TEXT("Relic"),TEXT("Steps"),TEXT("Corruption"),TEXT("Hearth"),TEXT("Hammer"),TEXT("Clue")})
    {
        auto* Texture=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Vellum")/(FString(Name)+TEXT(".png")));
        if(!Texture){UE_LOG(LogTemp,Error,TEXT("Missing Vellum image %s"),Name);continue;}
        Images.Add(Texture);
        auto& Brush=Art.Add(Name);
        Brush.SetResourceObject(Texture);
        Brush.DrawAs=ESlateBrushDrawType::Image;
    }
}
int32 UVellum::NativePaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Clip,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled) const
{
    auto* P=Cast<AGroundsPC>(GetOwningPlayer());
    auto* W=P?P->GetPawn<AWalker>():nullptr;
    auto* J=W && W->Range?W->Range->Story.Get():nullptr;
    if(!J || !J->C || !J->W || G.GetLocalSize().GetMin()<=0)return Layer;
    if(LastPage!=Page(*P,*J)){LastPage=Page(*P,*J);Since=FPlatformTime::Seconds();}
    FPage Draw(*this,G,Out,Layer+1,*P,*J);
    if(LastPage==0)
    {
        if(!J->ReducedHUD)Draw.Bar();
        Draw.Objectives();
        Draw.Recovery();
    }
    else if(LastPage==1)Draw.Creation();
    else if(LastPage==2)Draw.Cinematic();
    else if(LastPage==12)Draw.Service();
    else if(LastPage==3)Draw.Inventory();
    else if(LastPage==4)Draw.Grimoire();
    else if(LastPage==5)Draw.Death();
    else if(LastPage==11)Draw.WorldChart();
    else if(LastPage==10)Draw.Ledger();
    else if(LastPage==9)
    {
        Draw.Box(0,0,Draw.Edge*2,906,Ink);
        Draw.Image("Seal",0,-50,148,148);
        Draw.Text(TEXT("Eldermere"),0,68,38,Brass,570,true);
        Draw.Text(TEXT("Loading"),0,126,16,Ivory);
    }
    else Draw.Pause();
    Draw.Messages();
    Draw.Finish();
    if(Draw.Time<.25f && !J->LessFlash && (LastPage==1 || LastPage==3 || LastPage==4 || LastPage==6))
        Draw.Box(0,0,Draw.Edge*2,904,Paint(0x060608,.36f*(1-Draw.Time*4)));
    return Draw.Layer;
}

const FPageTarget* UVellum::FindTarget(FVector2D Pixel) const
{
    if(Screen.GetMin()<=0)return nullptr;
    const auto V=(Pixel-Screen*.5f)/Scale(Screen);
    for(int I=Targets.Num()-1;I>=0;--I)if(Targets[I].Bounds.IsInside(V))return &Targets[I];
    return nullptr;
}
bool UVellum::Covers(FVector2D Pixel) const
{
    return FindTarget(Pixel)!=nullptr;
}
bool UVellum::Click(AGroundsPC& P,AWalker& Hero,FVector2D Pixel)
{
    auto& J=*Hero.Range->Story;
    auto* T=FindTarget(Pixel);
    if(LastPage!=Page(P,J))return true;
    if(!T)return LastPage!=0;
    if(J.FailedSave && !P.bMenu)return true;
    if(P.bBook && T->Action==Action::Key)return true;
    const int i=T->Index;
    switch(T->Action)
    {
        case Action::Key:
            if(T->Key==EKeys::SpaceBar){P.Note(TEXT("Aim at the ground and press Space."));break;}
            if(P.bMenu && T->Key==EKeys::F10)P.SetMenu(false);
            P.Controls(Hero,T->Key);
            break;
        case Action::Slot:
            if(J.Learned())
            {
                P.Selected=i;
                if(!P.bBook)J.C->Interrupt();
                P.bBook=true;
            }
            break;
        case Action::Ability:
            if(P.bBook && J.C->Available.IsValidIndex(i))
            {
                Focus=i;
                Keyboard(P,Hero,EKeys::Enter);
            }
            break;
        case Action::Bind:if(P.bBook)P.Binding=i;break;
        case Action::Waypoint:
            if(i==int(J.State.Stage) && J.HasGuide && !J.GuidePath.IsEmpty() && !J.StoryLocked())
            {
                if(!P.GroundOrder(Hero,J.AtCorner?J.NextPoint:J.GuidePath.Last(),false))P.Note(TEXT("Move closer on clear ground"));
                P.Following=false;
            }
            break;
        case Action::Option:P.MenuChoose(i);break;
        default:break;
    }
    return true;
}
bool UVellum::Keyboard(AGroundsPC& P,AWalker& Hero,FKey Key)
{
    if(!P.bBook || P.Binding>=0)return false;
    auto& C=*Hero.Arts;
    const int Count=C.Available.Num();
    if(Key==EKeys::Left || Key==EKeys::Right)P.Selected=(P.Selected+(Key==EKeys::Left?3:1))%4;
    else if(Count && (Key==EKeys::Up || Key==EKeys::Down))Focus=(Focus+Count+(Key==EKeys::Up?-1:1))%Count;
    else if(Key==EKeys::Enter && C.Available.IsValidIndex(Focus))
    {
        const int Id=C.Available[Focus];
        if(!C.Equip(P.Selected,Id))P.Note(Hero.Range->Story->Combat()?TEXT("Finish combat to change spells."):TEXT("Slot sealed or spell unavailable."));
        else P.Note(FString::Printf(TEXT("%s    •    Slot %d"),*C.Library[Id].Label,P.Selected+1));
    }
    else return false;
    return true;
}
