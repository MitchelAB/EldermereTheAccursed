#include "Vellum.h"
#include "DemoJourney.h"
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
FString Legend(FKey K)
{
    if(K==EKeys::RightMouseButton)return TEXT("RMB");
    if(K==EKeys::MiddleMouseButton)return TEXT("MMB");
    if(K==EKeys::ThumbMouseButton)return TEXT("M4");
    if(K==EKeys::ThumbMouseButton2)return TEXT("M5");
    return K.GetDisplayName(false).ToString();
}
FString Icon(int Id){return Id==Starter::Bolt?TEXT("Void"):TEXT("Soul");}
int Page(const AGroundsPC& P,const UDemoJourney& J)
{
    return J.Travelling?9:P.bMenu?(P.bOptions?7:P.bQuitConfirm?8:6):J.Dead?5:J.State.Stage==EJ::Create?1:J.StoryLocked()?2:J.Pack?3:P.bBook?4:0;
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
    void Orb(bool Life,float X)
    {
        const float F=FMath::Clamp(Life?C.Life/C.MaxLife:C.Mana/C.MaxMana,0.f,1.f);
        Image("Glass",X,353,122,122);
        if(F>0)
        {
            auto Rect=Geo(X,414-61*F,124,122*F);
            Out.PushClip(FSlateClippingZone(Rect));
            Image(Life?"Blood":"Azure",X,353,122,122);
            Out.PopClip();
        }
        Image("Rim",X,353,175,175);
        Box(X,356,93,27,Paint(0x070509,.63f));
        Text(FString::Printf(TEXT("%d / %d"),FMath::CeilToInt(Life?C.Life:C.Mana),int(Life?C.MaxLife:C.MaxMana)),X,356,16,White,88);
        Text(Life?TEXT("Life"):TEXT("Mana"),X,332,15,White,80,true);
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
        Hit(0,365,790,130,Action::None);
        Plate(0,366,604,108,false);
        Box(0,430,228,27,Ink);
        Experience(0,414,463);
        Text(FString::Printf(TEXT("Level %d    •    %d / 100 XP"),1+D.XP/100,D.XP%100),0,431,13,White,250);
        for(int Sign:{-1,1})
        {
            bool HP=Sign<0;
            Orb(HP,Sign*317);
            float X=Sign*426;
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
            Text(Legend(C.Keys[i]),X,395,15,Hot?Pale:White,66);
            if(Ready && C.Cool[Id]>0){Box(X,351,61,43,Paint(0x080912,.85f));Text(FString::Printf(TEXT("%.1f"),C.Cool[Id]),X,351,20,White);}
            if(Hot)Tip(Ready?C.Library[Id].Label:Locked?TEXT("Sealed"):TEXT("Empty slot"),
                Locked?(J.Learned()?TEXT("Escape the crypt to unlock this slot."):TEXT("Your magic has yet to awaken.")):
                Ready?(Id==Starter::Bolt?TEXT("Aim a bolt of void energy. Hits restore mana."):TEXT("Strike one enemy with the equipped conduit.")):TEXT("Select a spell from your grimoire."));
        }
        if(C.Active>=0)
        {
            const auto& Spell=C.Library[C.Active];float W=246*FMath::Clamp(C.Clock/FMath::Max(Spell.Duration,.01f),0.f,1.f);
            Box(0,287,260,34,Ink);Box(-123+W/2,300,W,3,Spell.Hue);
            Text(Spell.Label+TEXT("    ·    Esc to cancel"),0,284,14,White,242);
        }
    }
    void Inventory()
    {
        Box(0,0,Edge*2,902,Paint(0x040508,.57f));
        Plate(0,0,794,624);
        Image("Seal",0,-268,64,64);
        Text(TEXT("Inventory"),0,-211,34,White,580,true);
        Text(D.Name+FString::Printf(TEXT("    •    Farmer    •    Level %d    •    %d XP"),1+D.XP/100,D.XP),0,-170,16,Gold);
        if(Hit(0,-163,666,44,Action::None))Tip(TEXT("Experience"),FString::Printf(TEXT("Further learning requires escape and level %d."),J.NextLevel));
        Experience(0,-145,684);
        Text(TEXT("Equipment"),-188,-106,22,Gold,300,true);
        Text(TEXT("Supplies"),190,-106,22,Gold,300,true);
        Box(0,40,1,292,Bronze);
        const bool Hover=Hit(-188,-17,124,120,Action::Key,0,EKeys::Q);
        Tile(D.Claimed?"Conduit":"Lock",-188,-17,116,Hover || D.Equipped);
        Text(D.Claimed?TEXT("Burial conduit"):TEXT("No conduit"),-188,70,21,White,310,true);
        Text(!D.Claimed?TEXT("An empty equipment slot"):!D.Equipped?TEXT("Carried in your pack"):J.Escaped()?TEXT("Soul Strike   •   Temporary rune"):TEXT("Rune dormant until escape"),-188,103,15,Moss,310);
        if(Button(D.Equipped?TEXT("Q     Unequip"):TEXT("Q     Equip"),-188,151,216,42,Action::Key,0,EKeys::Q,D.Equipped) || Hover)
            Tip(TEXT("Conduit"),D.Claimed?TEXT("Removing this item also removes its temporary spell."):TEXT("Defeat the stag and claim the conduit first."));
        for(int i=0;i<3;++i)
        {
            float Y=-33+i*84;
            const bool Hot=Hit(189,Y,318,75,i==2?Action::None:Action::Key,0,i==0?EKeys::H:EKeys::M);
            Tile(i==0?"Tonic":i==1?"Phial":"Coin",78,Y,66,Hot);
            Text(i==0?TEXT("Health draught"):i==1?TEXT("Mana phial"):TEXT("Gold"),132,Y-12,17,White,152,false,-1);
            Text(FString::FromInt(i==0?D.Tonics:i==1?D.Phials:D.Gold),332,Y-12,21,Gold,50,false,1);
            Text(i==0?TEXT("H    Drink"):i==1?TEXT("M    Drink"):TEXT("Burial coins"),132,Y+13,14,Hot?Pale:Soft,160,false,-1);
            if(Hot)Tip(i==0?TEXT("Health draught"):i==1?TEXT("Mana phial"):TEXT("Gold"),i==0?TEXT("Restores up to 35 life."):i==1?TEXT("Restores up to 30 mana within your recovery limit."):TEXT("Coins found during your journey."));
        }
        Image("Line",0,196,540,16);
        Text(FString::Printf(TEXT("Skill points   %d     •     Mastery    %d Void   /   %d Soul     •     %s"),D.XP/100,D.BoltMastery,D.SoulMastery,J.Won()?TEXT("Void Hunger"):TEXT("Passive dormant")),0,222,15,White,668);
        Button(TEXT("F10     Save in safety"),-134,265,232,39,Action::Key,0,EKeys::F10);
        Button(TEXT("I     Close"),134,265,232,39,Action::Key,0,EKeys::I);
    }
    void Creation()
    {
        if(J.ShownSlot!=J.Slot){J.SlotSummary=J.DescribeSlot();J.ShownSlot=J.Slot;}
        const bool Empty=J.SlotSummary==TEXT("Empty");
        Box(0,0,Edge*2,904,Paint(0x03070a,.31f));
        Plate(0,-313,480,178,false);
        Image("Seal",0,-394,74,74);
        Text(TEXT("Eldermere"),0,-326,49,White,436,true);
        Text(TEXT("T H E    A C C U R S E D"),0,-277,16,Gold,376,true);
        Image("Line",0,-246,400,17);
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
        Text(TEXT("The bond"),R,-238,28,White,312,true);
        Image("Line",R,-200,274,15);
        Image("Void",R,-94,137,137);
        Image("Seal",R,-94,192,192,Gold,J.LessFlash?0:Time*.038f);
        Text(TEXT("The Unbound Void"),R,26,24,White,316,true);
        Text(TEXT("Void    •    Gravity    •    Soul"),R,65,16,Gold);
        Image("Line",R,105,185,14);
        Text(TEXT("Void Bolt"),R,145,19,White,300,true);
        Text(TEXT("Learned beneath Briarhaven."),R,176,15,Soft);
        Text(TEXT("Void Hunger"),R,213,19,White,300,true);
        Text(TEXT("After victory, kills restore mana."),R,244,15,Soft);
        Text(TEXT("This bond is permanent."),R,280,14,Gold);
        Plate(0,242,336,92,false);
        Text(!Empty?J.SlotSummary:D.Name.IsEmpty()?TEXT("The Farmer"):D.Name,0,225,23,White,298,true);
        Text(TEXT("Briarhaven    •    Valemere"),0,261,16,Gold);
        Button(TEXT("Esc     Menu"),0,364,225,48,Action::Key,0,EKeys::Escape);
    }
    void Grimoire()
    {
        Box(0,0,Edge*2,901,Paint(0x07070b,.6f));
        Plate(0,-64,844,627);
        Image("Seal",0,-329,68,68);
        Text(TEXT("Grimoire"),0,-269,34,White,540,true);
        Text(J.Escaped()?FString::Printf(TEXT("The Unbound Void     •     Corruption %d%%"),int(C.Corruption)):TEXT("The Unbound Void"),0,-227,16,Gold);
        Image("Line",0,-195,685,16);
        Text(FString::Printf(TEXT("Equip to slot %d"),PC.Selected+1),-148,-151,21,Gold,326,true);
        Text(TEXT("Key bindings"),243,-151,21,Gold,240,true);
        Box(94,12,1,291,Bronze);
        for(int i=0;i<5;++i)
        {
            float Y=-94+i*52;
            FString Title=i==4?TEXT("Ultimate (sealed)"):FString::Printf(TEXT("Slot %d"),i+1);
            Button(PC.Binding==i?TEXT("Press a key..."):Title+TEXT("     ·     ")+Legend(C.Keys[i]),244,Y,239,43,Action::Bind,i,EKeys::Invalid,PC.Binding==i);
        }
        for(int i=0;i<C.Available.Num();++i)
        {
            const int Id=C.Available[i];
            if(!C.Allowed(Id))continue;
            const auto& Art=C.Library[Id];
            float Y=-62+i*134;
            bool Selected=C.Slots.IsValidIndex(PC.Selected) && C.Slots[PC.Selected]==Id;
            bool Hot=Hit(-150,Y,444,123,Action::Ability,i);
            Box(-150,Y,444,123,Hot?Gold:Selected?Bronze:Paint(0x39332e));
            Box(-150,Y,442,121,Hot?Paint(0x302735):Ink);
            if(i==UI.Focus)Box(-370,Y,4,104,Gold);
            Tile(*Icon(Id),-317,Y,83,Hot || Selected);
            Text(Art.Label,-256,Y-31,20,White,252,true,-1);
            Text(Id==Starter::Bolt?TEXT("Learned    •    Generator"):FString::Printf(TEXT("Conduit    •    %.0f mana    •    %.1fs cooldown"),Art.Cost,Art.Recharge),-256,Y+1,14,Gold,308,false,-1);
            Text(Id==Starter::Bolt?TEXT("Aim a bolt. Hits restore mana."):TEXT("Target an enemy to strike its soul."),-256,Y+30,15,Soft,306,false,-1);
            if(Hot)Tip(Art.Label,Id==Starter::Bolt?FString::Printf(TEXT("Restores up to %.0f mana on hit. Misses give no mana."),J.HitMana):TEXT("A temporary spell lost when the conduit is removed."));
        }
        if(!J.Escaped())Text(TEXT("Only the first slot is open in the crypt."),-150,80,15,Soft,404);
        else if(!D.Equipped)Text(TEXT("Equip the conduit in your pack for Soul Strike."),-150,80,15,Soft,410);
        if(Tooltip.IsEmpty())Text(J.Combat()?TEXT("Leave combat to change spells."):TEXT("Choose a slot below, then select a spell. Click a key to change it."),0,169,15,White,720);
        if(Tooltip.IsEmpty())Text(TEXT("Left / Right    Slot      •      Up / Down    Spell      •      Enter    Assign      •      Tab    Close"),0,207,14,Gold,739);
        Bar();
    }
    void Pause()
    {
        const bool Options=PC.bOptions,Quit=PC.bQuitConfirm;
        Box(0,0,Edge*2,901,Paint(0x04060b,.7f));
        const int Rows=PC.MenuRows();
        const float H=Options?700:Quit?391:542,T=-H/2;
        Plate(0,0,525,H);
        Image("Seal",0,T+48,76,76);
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
              J.Learned()?TEXT("Spell bindings     /     Resume"):TEXT("Bindings unlock with Void Bolt"),
              Flag(TEXT("Context hints"),!J.HiddenTips),Flag(TEXT("Reduce flashes"),J.LessFlash),
              Flag(TEXT("Minimal HUD"),J.ReducedHUD),Flag(TEXT("Large subtitles"),J.LargeText),TEXT("Back")};
        }
        for(int i=0;i<Rows;++i)
            Button(Labels[i],0,T+212+i*51,390,43,Action::Option,i,EKeys::Invalid,PC.Highlight==i);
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
            float Opacity=FMath::SmoothStep(0.f,1.4f,J.SceneTime)*(1-FMath::SmoothStep(11.f,13.6f,J.SceneTime));
            auto Tint=Gold;Tint.A=Opacity;
            Image("Seal",0,-180,144,144,Tint,J.LessFlash?0:J.SceneTime*.024f);
            Text(TEXT("The Black Dawn"),0,-52,43,Tint,720,true);
            Image("Line",0,-2,390,21,Tint);
            Text(TEXT("Everlight     •     Fifteen years earlier"),0,43,19,Tint);
        }
        if(!J.Line.IsEmpty())Subtitle(J.Line,283);
    }
    void Objectives()
    {
        const bool Stag=D.Stage==EJ::Stag && J.Boss.IsValid();
        if(!J.ReducedHUD && !Stag)
        {
            const float L=178-Edge,R=Edge-261;
            Plate(L,-385,302,84,false);
            Image("Seal",L-108,-386,65,65);
            Text(D.Name,L+32,-401,21,White,203,true);
            Text(TEXT("The Unbound Void"),L+32,-370,15,Gold,198);
            Button(TEXT("Esc    Menu"),L-90,-316,121,34,Action::Key,0,EKeys::Escape);
            if(J.Learned())Button(TEXT("Tab    Spells"),L+54,-316,143,34,Action::Key,0,EKeys::Tab);
            Plate(R,-376,477,100,false);
            Image("Line",R,-379,248,11);
            Text(D.Stage<=EJ::Escort?TEXT("Briarhaven"):D.Stage==EJ::Flight?TEXT("The mill path"):J.Escaped()?TEXT("Valemere"):TEXT("Burial crypt"),R,-401,20,Gold,406,true);
            FString Task=J.Task();
            Task.RemoveFromStart(TEXT("Briarhaven    •    "));
            Text(Task,R,-353,16,White,452);
        }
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
        const float Dist=FVector::Dist2D(J.Objective(),Here);
        bool Claim=J.Won() && !D.Claimed;
        FString Prompt;
        if(!J.Combat() && !J.Escaped() && J.Learned() && !D.Cache && FVector::Dist2D(Here,FVector(-4500,2290,0))<252)Prompt=TEXT("Take the offering");
        else if(!J.Combat() && !J.Escaped() && J.Learned() && !D.Vault && FVector::Dist2D(Here,FVector(-2400,-2100,0))<245)Prompt=TEXT("Examine the lid");
        else if(Claim)Prompt=TEXT("Claim the conduit");
        else if(Dist<=145 && !Stag)
        {
            switch(D.Stage)
            {
                case EJ::Farm:Prompt=TEXT("Lift the grain");break;
                case EJ::Request:case EJ::Surface:case EJ::Settlement:Prompt=TEXT("Speak");break;
                case EJ::Arrival:Prompt=TEXT("Listen to the whisper");break;
                case EJ::Threshold:Prompt=TEXT("Face the stag");break;
                default:break;
            }
        }
        if(!Prompt.IsEmpty())Button(TEXT("E      ")+Prompt,0,121,272,42,Action::Key,0,EKeys::E,true);
        else if(Dist>105 && !Stag && !J.ReducedHUD)
        {
            if(J.MarkerStage!=D.Stage)
            {
                J.MarkerStage=D.Stage;
                J.Marker=J.Floor(J.Objective())+FVector(0,0,118);
            }
            FVector2D P;
            if(PC.ProjectWorldLocationToScreen(J.Marker,P))
            {
                P=(P-UI.Screen*.5f)/UI.Scale(UI.Screen);
                P/=FMath::Max3(1.,FMath::Abs(P.X)/550,FMath::Abs(P.Y)/146);
                if(P.Size()<58)P.Y=-75;
                Box(P.X,P.Y,65,26,Paint(0x080b0f,.88f));
                Text(FString::Printf(TEXT("%.0f m"),Dist/100),P.X,P.Y,15,Pale,62);
                Image("Line",P.X,P.Y+19,56,14);
            }
        }
        if(!J.ReducedHUD && !Stag && Prompt.IsEmpty() && J.Learned() && Tooltip.IsEmpty())
        {
            FVector Ground;
            AActor* Target=nullptr;
            if(PC.Cursor(Ground,Target) && Target && Target->ActorHasTag("Selectable"))
            {
                const bool Seal=J.Sigil.Get()==Target;
                const bool Remains=Target->ActorHasTag("Remains");
                Box(0,145,252,33,Paint(0x08090e,.89f));
                Text(Seal?TEXT("Unstable seal"):Remains?TEXT("Remains"):TEXT("Hostile creature"),0,145,16,Gold,225,true);
            }
        }
        if(!J.HiddenTips && !J.ReducedHUD && J.HintTime<=0 && C.Active<0 && Tooltip.IsEmpty())
        {
            FString TipText;
            if(D.Stage<=EJ::Flight)TipText=TEXT("Click to walk    •    Wheel to zoom    •    Space to dodge    •    J to hide hints");
            else if(D.Stage==EJ::Arrival)TipText=TEXT("My ribs... I can't climb back. Where is that voice coming from?");
            else if(D.Stage==EJ::Seal)TipText=Here.Y>1300?(D.Cache?TEXT("The offering is gone. Return to the hall."):TEXT("Search beyond the rows of urns.")):
                Here.Y<-1300?(D.Vault?TEXT("Return to the doors."):TEXT("Examine the inscribed tomb between the lamps.")):Legend(C.Keys[0])+TEXT("    Aim at the violet seal. Explore the side tombs before leaving.");
            else if(D.Stage==EJ::First || D.Stage==EJ::Gallery)TipText=Legend(C.Keys[0])+TEXT("    Aim at an enemy and cast. Dodge a gold warning with Space.");
            else if(Stag)TipText=J.Task();
            else if(J.Escaped())TipText=TEXT("Tab    Four spell slots    •    Corruption awakened    •    Void Hunger active");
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
        if(UI.LastPage==0 && J.HintTime>0 && Tooltip.IsEmpty() && !J.FailedSave)Subtitle(J.Notice,218);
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
    for(const TCHAR* Name:{TEXT("Blood"),TEXT("Azure"),TEXT("Glass"),TEXT("Rim"),TEXT("Line"),TEXT("Corner"),TEXT("Hide"),TEXT("Seal"),TEXT("Socket"),TEXT("Void"),TEXT("Soul"),TEXT("Tonic"),TEXT("Phial"),TEXT("Bag"),TEXT("Dodge"),TEXT("Conduit"),TEXT("Stag"),TEXT("Lock"),TEXT("Coin"),TEXT("Quill")})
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
    }
    else if(LastPage==1)Draw.Creation();
    else if(LastPage==2)Draw.Cinematic();
    else if(LastPage==3)Draw.Inventory();
    else if(LastPage==4)Draw.Grimoire();
    else if(LastPage==5)Draw.Death();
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
