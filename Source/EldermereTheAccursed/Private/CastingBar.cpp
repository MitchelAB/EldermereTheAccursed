#include "Vellum.h"
#include "DemoJourney.h"
#include "Arcana.h"
#include "TrialRange.h"
#include "Grounds.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"

float AGroundsPC::Scale() const
{
    int32 W,H;
    GetViewportSize(W,H);
    return FMath::Clamp(FMath::Min(W/950.f,H/820.f),.65f,1.8f);
}
FVector2D AGroundsPC::Layout(FVector2D Pixel) const
{
    int32 W,H;
    GetViewportSize(W,H);
    return FVector2D(Pixel.X-W*.5f,H-Pixel.Y)/Scale();
}
bool AGroundsPC::Controls(AWalker& W,FKey Key)
{
    UArcana& C=*W.Arts;
    if(W.Range && W.Range->Story && Binding<0 && !bMenu && !bBook)
    {
        auto& J=*W.Range->Story;
        if(J.Atlas)
        {
            if(Key==J.AtlasKey || Key==EKeys::Escape){J.Atlas=J.Dragging=false;SetPause(false);}
            else if(Key==EKeys::Home)J.AtlasOffset=FVector2D::ZeroVector;
            else if(Key==EKeys::LeftMouseButton){J.Dragging=true;J.LastPointer=FVector2D(-9999,-9999);}
            else if(Key==EKeys::MouseScrollUp || Key==EKeys::MouseScrollDown)
            {
                const float Before=J.Magnify;
                J.Magnify=FMath::Clamp(Before*(Key==EKeys::MouseScrollUp?1.4f:1/1.4f),1.f,J.Escaped()?72.f:9.f);
                J.AtlasOffset*=J.Magnify/Before;
            }
            return true;
        }
        if(Key==J.AtlasKey && J.Talk<0 && !J.Pack && !J.Journal && !J.StoryLocked() && !J.Dead && !J.FailedSave)
        {
            Following=false;W.StopRoute();C.Interrupt();J.OpenAtlas();SetPause(true);
            return true;
        }
    }
    if(Presentation && W.Range && W.Range->Story && Binding<0)
    {
        float MX,MY;
        if(Key==EKeys::LeftMouseButton && GetMousePosition(MX,MY) && Presentation->Click(*this,W,{MX,MY}))return true;
        if(Presentation->Keyboard(*this,W,Key))return true;
    }
    if(W.Range && W.Range->Story && !bMenu && W.Range->Story->Input(*this,Key))return true;
    if(bMenu || (Key==EKeys::Escape && !bBook && Binding<0 && C.Active<0))return MenuKey(W,Key);
    if(Key==EKeys::Escape && Binding>=0){Binding=-1;return true;}
    if(Key==EKeys::Escape || Key==EKeys::Tab)
    {
        Binding=-1;
        bBook=Key==EKeys::Tab && !bBook;
        C.Interrupt();
        return true;
    }
    if(Binding>=0)
    {
        if(C.Bind(Binding,Key))Binding=-1;
        else Note(TEXT("Reserved key   /   choose another"));
        return true;
    }
    if(W.Range && !W.Range->Story)
    {
        auto& R=*W.Range;
        if(Key==EKeys::F1 || Key==EKeys::F2 || Key==EKeys::F3)
        {R.Select(Key==EKeys::F1?0:(Key==EKeys::F2?1:2));Note(C.Profile);return true;}
        if(Key==EKeys::F4){R.SetCorruption(C.Corruption>=100?0:C.Corruption+25);Note(TEXT("Corruption changed   /   Tab for details"));return true;}
        if(Key==EKeys::F5){C.Restore();W.DodgeLeft=0;Note(TEXT("Health, mana and cooldowns restored"));return true;}
        if(Key==EKeys::F6){R.Wave();return true;}
        if(Key==EKeys::F7){R.Dismiss();Note(TEXT("Servants dismissed"));return true;}
        if(Key==EKeys::F8){R.ResetCourt();Note(TEXT("Practice court reset"));return true;}
        if(Key==EKeys::F9){R.God=!R.God;Note(R.God?TEXT("Invulnerable"):TEXT("Damage enabled"));return true;}
        if(Key==EKeys::F10){R.ShowBars=!R.ShowBars;return true;}
        if(Key==EKeys::F11){R.Numbers=!R.Numbers;return true;}
        if(C.Life<=0)return true;
    }
    float X=0,Y=0;
    const bool Pointing=GetMousePosition(X,Y);
    auto P=Layout({X,Y});
    if(bBook)
    {
        if(Key==EKeys::LeftMouseButton && Pointing)
        {
            if(P.Y>=24 && P.Y<96 && FMath::Abs(P.X)<250)
                Selected=FMath::Min(3,int((P.X+250)/100));
            if(P.Y>149 && P.Y<=389)
            {
                int Row=int((389-P.Y)/48);
                if(P.X>=64 && P.X<=288)Binding=Row;
                if(P.X>=-285 && P.X<36 && C.Available.IsValidIndex(Row) && !C.Equip(Selected,C.Available[Row]))
                    Note(W.Range && W.Range->Story && W.Range->Story->Combat()?TEXT("Finish combat to change spells"):TEXT("Slot locked or spell unavailable"));
            }
        }
        return true;
    }
    if(!Presentation && (!W.Range || !W.Range->Story || W.Range->Story->Learned()) && Key==EKeys::LeftMouseButton && Pointing && FMath::Abs(P.X)<250 && P.Y>=24 && P.Y<=96)
    {
        Selected=FMath::Min(3,int((P.X+250)/100));
        bBook=true;
        return true;
    }
    int Slot=C.Keys.Find(Key);
    if(Slot<0)return false;
    FVector Place;
    AActor* Obj=nullptr;
    if(Slot==4)Note(TEXT("Ultimate locked"));
    else if(!Cursor(Place,Obj))Note(TEXT("Point at a clear target"));
    else if(!C.Start(Slot,{Place,Obj && Obj->ActorHasTag("Selectable")?Obj:nullptr}))Note(C.Hint);
    return true;
}
static FString Legend(FKey Key)
{
    if(Key==EKeys::RightMouseButton)return TEXT("RMB");
    if(Key==EKeys::MiddleMouseButton)return TEXT("MMB");
    if(Key==EKeys::ThumbMouseButton)return TEXT("M4");
    if(Key==EKeys::ThumbMouseButton2)return TEXT("M5");
    return Key.GetDisplayName(false).ToString();
}
void AGroundsHUD::Bar(AGroundsPC& PC,AWalker& W)
{
    auto& C=*W.Arts;
    const float S=PC.Scale(),X=Canvas->SizeX*.5f,Y=Canvas->SizeY;
    FLinearColor Gold(.91f,.66f,.34f),Ash(.55f,.56f,.62f),Ink(.012f,.009f,.016f,.96f),White(.97f,.91f,.79f);
    auto Box=[&](float Left,float Bottom,float Width,float Height,FLinearColor Col){
        DrawRect(Col,X+Left*S,Y-(Bottom+Height)*S,Width*S,Height*S);
    };
    auto Label=[&](FString Str,float Mid,float Base,float Size,FLinearColor Col,float Limit=300.f){
        float Tw,Th;
        UFont* Font=GEngine->GetMediumFont();
        GetTextSize(Str,Tw,Th,Font,1);
        float K=S*FMath::Min(Size,Limit/FMath::Max(1.f,Tw));
        DrawText(Str,Col,X+Mid*S-Tw*K/2,Y-Base*S-Th*K/2,Font,K);
    };
    if(W.Range)
    {
        auto& R=*W.Range;
        if(R.ShowBars)for(auto& U:R.Units)
        {
            if(U->IsHidden() || (R.Story && U.Get()==R.Story->Boss.Get()))continue;
            const FVector PT=Project(U->GetActorLocation()+FVector(0,0,U->Life>0?120:12));
            if(PT.Z<=0)continue;
            if(U->Life<=0)
            {
                if(R.BondId==1)DrawText(TEXT("Remains"),Gold,PT.X-22*S,PT.Y,GEngine->GetMediumFont(),S);
                continue;
            }
            if(R.Story)
            {
                DrawRect(FLinearColor(.37f,.23f,.09f),PT.X-34*S,PT.Y-S,68*S,9*S);
                DrawLine(PT.X-40*S,PT.Y+3*S,PT.X-32*S,PT.Y+3*S,Gold,S);
                DrawLine(PT.X+32*S,PT.Y+3*S,PT.X+40*S,PT.Y+3*S,Gold,S);
            }
            DrawRect(Ink,PT.X-32*S,PT.Y,64*S,7*S);
            DrawRect(U->Tell>0?Gold:U->Load?FLinearColor(.27f,.76f,.55f):FLinearColor(.74f,.09f,.07f),PT.X-30*S,PT.Y+2*S,60*S*U->Life/U->MaxLife,3*S);
        }
        for(auto& N:R.Hits)
        {
            auto PT=Project(N.Point+FVector(0,0,90*(.72f-N.Time)));
            if(PT.Z>0)DrawText(FString::FromInt(FMath::RoundToInt(N.Damage)),White,PT.X,PT.Y,GEngine->GetMediumFont(),1.35f*S);
        }
        if(!R.Story){
        FString Guide=TEXT("F1  Void    F2  King    F3  Sovereign");
        DrawRect(Ink,Canvas->SizeX-290*S-14,13,290*S,60*S);
        DrawText(Guide,Gold,Canvas->SizeX-288*S,13+9*S,GEngine->GetMediumFont(),S);
        DrawText(R.God?TEXT("Invulnerable   /   F9  Disable"):TEXT("F6  Call beast     F8  Reset court"),White,Canvas->SizeX-288*S,13+32*S,GEngine->GetMediumFont(),S);
        if(C.Life<=0)Label(TEXT("Defeated    /    Returning to the court"),0,235,1.45f,Gold,540);
        }
    }
    if(PC.Presentation)return;
    DrawRect(Ink,14,13,325*S,32*S);
    DrawText(C.Profile+(W.Range && W.Range->Story && !W.Range->Story->Learned()?TEXT("    /    Esc  Pause"):TEXT("    /    Tab  Spells    Esc  Pause")),Gold,25,13+8*S,GEngine->GetMediumFont(),S);
    Box(-348,10,696,98,Ink);
    Box(-348,108,696,1,Gold);
    Box(-240,86,233,8,FLinearColor(.12f,.04f,.04f));
    Box(-240,86,233*C.Life/C.MaxLife,8,FLinearColor(.71f,.05f,.04f));
    Box(7,86,233,8,FLinearColor(.03f,.06f,.12f));
    Box(7,86,233*C.Mana/C.MaxMana,8,FLinearColor(.07f,.42f,.78f));
    Label(FString::Printf(TEXT("%d HP"),int(C.Life)),-293,90,1,White);
    Label(FString::Printf(TEXT("%d MP"),int(C.Mana)),293,90,1,White);
    Label(TEXT("SPACE"),-293,56,1,Gold);
    Label(W.DodgeLeft>0?FString::Printf(TEXT("%.1fs"),W.DodgeLeft):TEXT("Dodge"),-293,35,1,White);
    const bool BeforeGrant=W.Range && W.Range->Story && !W.Range->Story->Learned();
    Label(BeforeGrant?TEXT("E"):TEXT("TAB"),293,56,1,Gold);
    Label(BeforeGrant?TEXT("Interact"):TEXT("Grimoire"),293,35,1,White);
    for(int I=0;I<5;++I)
    {
        int Id=I<4?C.Slots[I]:-1;
        bool Ready=C.Allowed(Id);
        float M=I*100-200;
        auto Hue=Ready?C.Library[Id].Hue:Ash;
        Box(M-48,20,96,56,PC.bBook && PC.Selected==I?Gold:Hue*.27f+FLinearColor(0,0,0,.75f));
        Box(M-47,21,94,54,Ink);
        if(Ready)Box(M-43,22,86,2,Hue);
        Label(Legend(C.Keys[I]),M,61,1,Gold,85);
        Label(Ready?C.Library[Id].Label:(I==4?TEXT("Ult / locked"):(W.Range && W.Range->Story && !W.Range->Story->Escaped()?TEXT("Locked"):TEXT("Empty"))),M,39,1.05f,Ready?White:Ash,88);
        if(Ready && C.Cool[Id]>0)
        {
            Box(M-46,21,92,52,FLinearColor(.01f,.01f,.03f,.82f));
            Label(FString::Printf(TEXT("%.1f"),C.Cool[Id]),M,46,1.3f,White);
        }
    }
    if(C.Active>=0)
    {
        Box(-142,126,284,29,Ink);
        Box(-140,126,280*C.Clock/C.Library[C.Active].Duration,3,C.Library[C.Active].Hue);
        Label(C.Library[C.Active].Label+TEXT("    /    Esc  cancel"),0,143,1,White);
    }
    if(!PC.bBook)
    {
        FVector Place;
        AActor* Hover=nullptr;
        if(PC.Cursor(Place,Hover) && Hover && Hover->ActorHasTag("Selectable"))
        {
            FString Name;
            if(Hover->ActorHasTag("Stone"))
                Name=Hover->ActorHasTag("Protected")?TEXT("Fixed stone"):TEXT("Loose stone   /   Gravitational Pull");
            else if(Hover->ActorHasTag("Remains"))Name=TEXT("Remains   /   Raise the Dead");
            else if(Hover->ActorHasTag("Ally"))Name=TEXT("Undead servant");
            else Name=TEXT("Hostile target");
            if(W.Range && W.Range->Story && Hover->ActorHasTag("Remains"))Name=TEXT("Remains");
            if(W.Range && W.Range->Story && W.Range->Story->Sigil.Get()==Hover)Name=TEXT("Unstable seal");
            if(C.Active<0){Box(-153,122,306,30,Ink);Label(Name,0,137,1,Gold,295);}
        }
        return;
    }
    Box(-322,122,644,404,Gold);
    Box(-321,123,642,402,Ink);
    Label(TEXT("G R I M O I R E"),0,493,1.6f,Gold);
    if(W.Range && !W.Range->Story)
    {
        Box(-322,529,644,86,Ink);
        Label(TEXT("F4  Corruption     F5  Refill     F6  Call beast     F7  Dismiss servants"),0,594,1,White,620);
        Label(TEXT("F8  Reset     F9  Invulnerable     F10  Life bars     F11  Damage numbers"),0,569,1,White,620);
        Label(TEXT("Left click  Move    /    Wheel  Zoom    /    Space  Dodge    /    Esc  Cancel"),0,545,1,Gold,620);
    }
    Label(C.Profile+FString::Printf(TEXT("    /    Corruption  %d%%"),int(C.Corruption)),0,457,1,White,500);
    Label(FString::Printf(TEXT("Equip to slot  %d"),PC.Selected+1),-120,414,1.13f,Gold);
    Label(TEXT("Click to rebind"),176,414,1.13f,Gold);
    for(int I=0;I<5;++I)
    {
        float B=348-I*48;
        if(C.Available.IsValidIndex(I))
        {
            auto& A=C.Library[C.Available[I]];
            Box(-285,B,321,40,FLinearColor(.054f,.043f,.048f));
            Box(-285,B,3,40,A.Hue);
            Label(A.Label+FString::Printf(TEXT("    %g MP    %.1fs"),A.Cost,A.Recharge),-125,B+20,1,White);
        }
        Box(64,B,224,40,FLinearColor(.045f,.041f,.048f));
        Label(PC.Binding==I?FString(TEXT("Press a key ...")):(I==4?FString(TEXT("Ultimate")):FString::Printf(TEXT("Slot %d"),I+1))+TEXT("     ")+Legend(C.Keys[I]),176,B+20,1,PC.Binding==I?Gold:White,210);
    }
    Label(TEXT("Select a slot below, then a spell.    Tab closes."),0,140,.95f,Ash,580);
}
