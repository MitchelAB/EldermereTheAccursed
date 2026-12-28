#include "DemoJourney.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "Kismet/KismetSystemLibrary.h"
#include "HAL/IConsoleManager.h"

void AGroundsPC::SetMenu(bool Open)
{
    if(Open==bMenu)return;
    Following=false;
    if(auto* Walker=GetPawn<AWalker>();Open && Walker && Walker->Arts->Active==Starter::Drain)Walker->Arts->Interrupt();
    SetPause(Open);
    bMenu=IsPaused();
    if(auto* Hero=GetPawn<AWalker>(); Hero && Hero->Range && Hero->Range->Story)
        Hero->Range->Story->PauseVoice(bMenu);
    bOptions=false;
    bQuitConfirm=false;
    Highlight=0;
    Binding=-1;
    bBook=false;
}

int AGroundsPC::MenuRow() const
{
    int W,H;
    GetViewportSize(W,H);
    float X,Y;
    if(!GetMousePosition(X,Y) || FMath::Abs(X-W*.5f)>192*Scale())return -1;
    float Position=(Y-H*.5f)/Scale()+72;
    int Row=FMath::FloorToInt(Position/52);
    return Row>=0 && Row<MenuRows() && Position-Row*52<43?Row:-1;
}
static IConsoleVariable* RenderPercent()
{
    return IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
}
void AGroundsPC::MenuChoose(int Row)
{
    auto* W=GetPawn<AWalker>();
    if(!W || Row<0 || Row>=MenuRows())return;
    auto* R=W->Range.Get();
    Highlight=0;
    if(bQuitConfirm)
    {
        if(Row==1)UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        bQuitConfirm=false;
    }
    else if(bOptions)
    {
        Highlight=Row;
        if(Row==0)
        {
            auto* V=RenderPercent();
            V->Set(V->GetFloat()<90?100.f:75.f,ECVF_SetByConsole);
        }
        if(Row==1 && R)R->ShowBars=!R->ShowBars;
        if(Row==2 && R)R->Numbers=!R->Numbers;
        if(Row==3)
        {
            if(R && R->Story && !R->Story->Learned())return;
            SetMenu(false);bBook=true;
        }
        if(Presentation && R && R->Story)
        {
            auto& J=*R->Story;
            if(Row==4)J.HiddenTips=!J.HiddenTips;
            if(Row==5)J.LessFlash=!J.LessFlash;
            if(Row==6)J.ReducedHUD=!J.ReducedHUD;
            if(Row==7)J.LargeText=!J.LargeText;
            if(Row==8)J.ShowMap=!J.ShowMap;
            if(Row==9)J.ShowTracker=!J.ShowTracker;
            if(Row==10)
            {
                const TArray<FKey> Options{EKeys::G,EKeys::V,EKeys::N,EKeys::U,EKeys::P,EKeys::L,EKeys::Y};
                for(int I=1;I<=Options.Num();++I)
                {
                    FKey K=Options[(Options.IndexOfByKey(J.AtlasKey)+I)%Options.Num()];
                    if(!J.C->Keys.Contains(K)){J.AtlasKey=K;break;}
                }
                GConfig->SetString(TEXT("TrialInput"),TEXT("Atlas"),*J.AtlasKey.ToString(),GGameUserSettingsIni);
                GConfig->Flush(false,GGameUserSettingsIni);
            }
        }
        if(Row==MenuRows()-1){bOptions=false;Highlight=1;}
    }
    else if(Row==0)SetMenu(false);
    else if(Row==1)bOptions=true;
    else if(Row==2){SetMenu(false);if(R && R->Story)R->Story->Menu();else if(R)R->ResetCourt();}
    else bQuitConfirm=true;
}
bool AGroundsPC::MenuKey(AWalker& W,FKey Key)
{
    if(!bMenu){SetMenu(true);return true;}
    if(Key==EKeys::Escape)
    {
        if(bOptions || bQuitConfirm){bOptions=bQuitConfirm=false;Highlight=0;}
        else SetMenu(false);
    }
    else if(Key==EKeys::Down || Key==EKeys::Up)
        Highlight=(Highlight+MenuRows()+(Key==EKeys::Up?-1:1))%MenuRows();
    else if(Key==EKeys::Enter)MenuChoose(Highlight);
    else if(Key==EKeys::LeftMouseButton)MenuChoose(MenuRow());
    return true;
}
void AGroundsHUD::PausePanel(AGroundsPC& PC,AWalker& W)
{
    const float X=Canvas->SizeX*.5f,Y=Canvas->SizeY*.5f,S=PC.Scale();
    FLinearColor Brass(.72f,.46f,.20f),Ivory(1,.87f,.67f),Ink(.012f,.013f,.018f,.98f);
    auto Box=[&](float Width,float At,float Height,FLinearColor Colour)
    {DrawRect(Colour,X-Width*S*.5f,Y+At*S,Width*S,Height*S);};
    auto Text=[&](FString Value,float At,float Size,FLinearColor Col)
    {
        auto* Font=GEngine->GetMediumFont();
        float Tw,Th;
        GetTextSize(Value,Tw,Th,Font,S*Size);
        DrawText(Value,Col,X-Tw*.5f,Y+At*S-Th*.5f,Font,S*Size);
    };
    DrawRect(FLinearColor(.003f,.005f,.01f,.63f),0,0,Canvas->SizeX,Canvas->SizeY);
    Box(460,-226,452,Brass);
    Box(458,-225,450,Ink);
    Box(436,-214,1,Brass);
    Box(436,213,1,Brass);
    Text(TEXT("E L D E R M E R E"),-174,1.18f,Brass);
    Text(PC.bQuitConfirm?TEXT("Leave the grounds?"):PC.bOptions?TEXT("Options"):TEXT("Paused"),-127,2.15f,Ivory);
    TArray<FString> Labels={TEXT("Resume"),TEXT("Options"),TEXT("Reset practice court"),TEXT("Quit to desktop")};
    if(W.Range && W.Range->Story)Labels[2]=TEXT("Return to characters");
    if(PC.bQuitConfirm)Labels={TEXT("Stay"),TEXT("Quit to desktop")};
    if(PC.bOptions)
    {
        auto* R=W.Range.Get();
        Labels={FString::Printf(TEXT("Render scale     %d%%   TSR"),FMath::RoundToInt(RenderPercent()->GetFloat())),
            R && R->ShowBars?TEXT("Health bars     On"):TEXT("Health bars     Off"),
            R && R->Numbers?TEXT("Damage numbers     On"):TEXT("Damage numbers     Off"),
            R && R->Story && !R->Story->Learned()?TEXT("Keys unlock with Void Bolt"):TEXT("Spells and keys   /   resumes play"),TEXT("Back")};
    }
    int Hover=PC.MenuRow();
    for(int I=0;I<Labels.Num();++I)
    {
        float Top=I*52-72;
        bool Active=PC.Highlight==I;
        Box(384,Top,43,Active?Brass:FLinearColor(.13f,.10f,.075f));
        Box(382,Top+1,41,Hover==I?FLinearColor(.17f,.092f,.042f):FLinearColor(.03f,.025f,.027f));
        Text(Labels[I],Top+21,1.22f,Active || Hover==I?Ivory:FLinearColor(.76f,.71f,.63f));
    }
    if(W.Range && W.Range->Story && !PC.bOptions && !PC.bQuitConfirm)
        Text(TEXT("Leaving discards progress since the last save."),-92,.92f,Ivory);
    Text(TEXT("Esc   Back      /      Arrows   Select      /      Enter   Confirm"),192,.9f,Brass);
}
