#include "Preview.h"
#include "RouterLease.h"
#include "ValeMarch.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Styling/CoreStyle.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace Meeting {bool Label(const FString& S);}
namespace Hall
{
const FLinearColor Gold(.86f,.61f,.31f),Bone(.92f,.84f,.69f),Ink(.018f,.018f,.026f);
static FString Address(UPreviewSession* S,bool Public)
{
    FString IP=S->Local;
    if(Public && S->Lease){FScopeLock Guard(&S->Lease->Lock);IP=S->Lease->External;}
    return IP.IsEmpty()?FString():FString::Printf(TEXT("%s:%d"),*IP,S->Port);
}
}
void APreviewPC::HidePanel()
{
    if(Panel && GetWorld() && GetWorld()->GetGameViewport())GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();ShowPanel=false;
}
void APreviewPC::BuildPanel()
{
    using namespace Hall;
    CancelInput();HidePanel();ShowPanel=true;
    auto* View=GetWorld()->GetGameViewport();
    if(!View || !FApp::CanEverRender())return;
    auto* S=GetGameInstance<UPreviewSession>();
    auto Stack=SNew(SVerticalBox);
    auto Line=[&](TFunction<FString()> Value,int Size=13,FLinearColor Hue=Bone)
    {
        Stack->AddSlot().AutoHeight().Padding(4,5)
        [SNew(STextBlock).Text_Lambda([Value]{return FText::FromString(Value());}).AutoWrapText(true)
        .Font(FCoreStyle::GetDefaultFontStyle(Size>=16?"Bold":"Regular",Size)).ColorAndOpacity(Hue)];
    };
    auto Button=[&](TFunction<FString()> Value,TFunction<void()> Fn)
    {
        Stack->AddSlot().AutoHeight().Padding(3,3)
        [SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(12,8))
          .ButtonColorAndOpacity(FLinearColor(.15f,.085f,.056f))
          .OnClicked_Lambda([Fn]{Fn();return FReply::Handled();})
          [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",14)).ColorAndOpacity(Bone)
           .Text_Lambda([Value]{return FText::FromString(Value());})]];
    };
    auto Edit=[&](FString Label,FString Initial,TFunction<void(FString)> Fn,bool Hidden=false)
    {
        Line([Label]{return Label;},11,Gold);
        Stack->AddSlot().AutoHeight().Padding(3,0,3,4)
        [SNew(SEditableTextBox).IsPassword(Hidden).SelectAllTextWhenFocused(true).Text(FText::FromString(Initial))
        .ForegroundColor(Bone).BackgroundColor(FLinearColor(.045f,.04f,.045f))
        .Font(FCoreStyle::GetDefaultFontStyle("Regular",14))
        .OnTextChanged_Lambda([Fn](const FText& T){Fn(T.ToString());})];
    };
    Line([]{return TEXT("E L D E R M E R E     /     0.0.1");},12,Gold);
    Line([S]{return S->Live?S->Room:FString(TEXT("The Accursed"));},25);
    if(!S->Live && !S->Connecting)
    {
        Button([]{return TEXT("Host Multiplayer");},[this]{Choosing=true;JoinPage=false;BuildPanel();});
        Button([]{return TEXT("Join Multiplayer");},[this]{Choosing=true;JoinPage=true;BuildPanel();});
        if(Choosing)
        {
            Edit(TEXT("Test character   /   name locks your bond on first entry"),S->Adventurer,[S](FString V){S->Adventurer=V;});
            Button([S]{return S->Blood?TEXT("Crimson Sovereign   ·   Sanguine Drain"):TEXT("Unbound Void   ·   Void Bolt");},[S]{S->Blood=!S->Blood;});
            if(JoinPage)
            {
                Edit(TEXT("Host IPv4 or IPv4:port"),S->Address,[S](FString V){S->Address=V.TrimStartAndEnd();});
                Edit(TEXT("Private invite key"),TEXT(""),[S](FString V){S->Secret=V.TrimStartAndEnd().ToUpper();},true);
            }
            else
            {
                Edit(TEXT("Session name"),S->Room,[S](FString V){S->Room=V;});
                Button([S]{return FString::Printf(TEXT("Player limit    %d / 2  including host"),S->Limit);},[S]{S->Limit=3-S->Limit;});
                Button([S]{return S->Consent?TEXT("UPnP enabled   ·   click to disable"):TEXT("Allow automatic UDP port forwarding   ·   OFF");},[S]{S->Consent=!S->Consent;});
                Line([]{return TEXT("UPnP requests a temporary Internet-facing router mapping for this port. Use only with a trusted guest. Leave off for LAN or VPN.");},11);
            }
            Edit(TEXT("UDP port"),FString::FromInt(S->Port),[S](FString V){S->Port=V.IsNumeric() && V.Len()<=5?FCString::Atoi(*V):0;});
            Button([this]{return JoinPage?TEXT("Connect privately"):TEXT("Open session");},[this,S]
            {
                if(!Meeting::Label(S->Adventurer)){S->Status=TEXT("Character name must use 1–20 letters or numbers.");return;}
                FString Bond;
                const auto File=FPaths::ProjectSavedDir()/TEXT("PreviewProfiles")/(S->Adventurer+TEXT(".bond"));
                if(FFileHelper::LoadFileToString(Bond,*File) && Bond!=(S->Blood?TEXT("Blood"):TEXT("Void")))
                {S->Status=TEXT("Existing bond. Switch back or enter a different name.");return;}
                if(JoinPage)Join();else Host();
            });
        }
    }
    else if(S->Live)
    {
        Line([this]{
            FString Crew;
            for(TActorIterator<APreviewHero> It(GetWorld());It;++It)
                Crew+=It->Nameplate+(It->Blood?TEXT("    /    Crimson Sovereign\n"):TEXT("    /    Unbound Void\n"));
            return Crew;
        });
        if(S->Hosting)
        {
            Button([S]{return TEXT("Copy LAN    ")+Address(S,false);},[S]{FPlatformApplicationMisc::ClipboardCopy(*Address(S,false));});
            Button([]{return TEXT("Copy private invite key");},[S]{FPlatformApplicationMisc::ClipboardCopy(*S->Secret);S->Status=TEXT("Key copied. Send privately and clear your clipboard.");});
            if(S->Lease)
            {
                Line([S]{if(!S->Lease)return FString();FScopeLock Guard(&S->Lease->Lock);return S->Lease->Status;});
                Button([S]{return TEXT("Copy external    ")+Address(S,true);},[S]{FString A=Address(S,true);if(!A.IsEmpty())FPlatformApplicationMisc::ClipboardCopy(*A);});
            }
        }
        Button([this]{return FString(TEXT("Map binding   ·   "))+MapKey.ToString();},[this]{MapKey=MapKey==EKeys::G?EKeys::Tab:EKeys::G;});
        Button([]{return TEXT("Return to Valemere");},[this]{HidePanel();});
        Button([S]{return S->Hosting?TEXT("End session"):TEXT("Leave session");},[this]{Leave();});
    }
    Line([S]{return S->Status;},12,Gold);
    if(!S->Live)Button([]{return TEXT("Quit to desktop");},[]{FPlatformMisc::RequestExit(false);});
    Panel=SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
       [SNew(SBox).WidthOverride(498)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Gold).Padding(1)
       [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Ink).Padding(22)
       [SNew(SScrollBox)+SScrollBox::Slot()[Stack]]]]];
    View->AddViewportWidgetContent(Panel.ToSharedRef(),50);
}
void APreviewHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* PC=Cast<APreviewPC>(PlayerOwner);
    if(!PC || !Canvas)return;
    float W=Canvas->SizeX,H=Canvas->SizeY;
    if(PC->ShowPanel){DrawRect({.009f,.006f,.013f,.81f},0,0,W,H);return;}
    auto* Me=PC->Mine.Get();
    if(!Me || PC->Fog.Num()!=62500)return;
    using namespace Hall;
    const float Scale=FMath::Clamp(H/900.f,.87f,1.8f);
    auto Say=[&](FString T,float X,float Y,FLinearColor Hue,float Size=1.2f){DrawText(T,Hue,X,Y,GEngine->GetMediumFont(),Scale*Size);};
    const bool Big=PC->Map;
    if(!Big)
    {
        DrawRect(Ink,18,H-97*Scale,400*Scale,85*Scale);
        DrawRect({.58f,.045f,.029f},27,H-91*Scale,Me->HP*3.7f*Scale,9*Scale);
        DrawRect({.065f,.22f,.62f},27,H-77*Scale,Me->MP*3.7f*Scale,9*Scale);
        Say(Me->Recovering?TEXT("Recovering at the settlement"):FString::Printf(TEXT("Life %.0f   Mana %.0f    /    %s"),Me->HP,Me->MP,Me->Blood?TEXT("Hold RMB   Sanguine Drain"):TEXT("RMB   Void Bolt")),28,H-61*Scale,Bone);
        Say(FString(TEXT("LMB   Move     Space   Dodge     "))+PC->MapKey.ToString()+TEXT("   Map     Esc   Session"),28,H-37*Scale,Gold,1);
        int Row=0;
        for(TActorIterator<APreviewHero> It(GetWorld());It;++It)
            Say(FString::Printf(TEXT("%s    %.0f / %.0f"),*It->Nameplate,It->HP,It->MP),22,20+Row++*24*Scale,Bone);
        for(TActorIterator<APreviewFoe> It(GetWorld());It;++It)
        {
            FVector2D P;
            if(It->HP<=0 || !PC->ProjectWorldLocationToScreen(It->GetActorLocation()+FVector(0,0,125),P))continue;
            DrawRect(Ink,P.X-42,P.Y,84,7);
            DrawRect(It->Telling?Gold:FLinearColor(.55f,.06f,.04f),P.X-41,P.Y+1,82*It->HP/155,5);
        }
    }
    else DrawRect({.006f,.006f,.009f,.94f},0,0,W,H);
    float Side=Big?H*.82f:176*Scale;
    float X=Big?(W-Side)/2:W-Side-22,Y=Big?H*.08f:22;
    DrawRect(Gold,X-2,Y-2,Side+4,Side+4);
    DrawRect(Ink,X,Y,Side,Side);
    float Unit=Big?Side*PC->Zoom/250:Side/16;
    FVector At=Me->GetActorLocation();
    auto Grid=[](FVector P){return FVector2D(125+P.Y/400,125-P.X/400);};
    FVector2D Origin=FVector2D(X+Side*.5,Y+Side*.5)-Grid(At)*Unit;
    if(Big)Origin+=PC->Pan;
    for(int J=0;J<250;++J)
    {
        double B=Origin.Y+Unit*J;
        if(B<Y || B+Unit>Y+Side)continue;
        for(int I=0;I<250;++I)
        {
            if(!PC->Fog[J*250+I])continue;
            double A=Origin.X+Unit*I;
            if(A<X || A+Unit>X+Side)continue;
            double North=(124.5-J)*4,East=(I-124.5)*4;
            FLinearColor C=March::Road(North,East)<2.6?Gold:
              fabs(North-March::River(East))<5?FLinearColor(.09f,.22f,.29f):FLinearColor(.13f,.16f,.106f);
            DrawRect(C,A,B,Unit+.25f,Unit+.25f);
        }
    }
    for(TActorIterator<APreviewHero> It(GetWorld());It;++It)
    {
        FVector2D P=Origin+Grid(It->GetActorLocation())*Unit;
        if(P.X<X || P.X>X+Side || P.Y<Y || P.Y>Y+Side)continue;
        DrawRect(*It==Me?Bone:FLinearColor(.06f,.68f,.72f),P.X-4,P.Y-4,8,8);
        FVector D=It->GetActorForwardVector();
        DrawLine(P.X,P.Y,P.X+D.Y*13,P.Y-D.X*13,Bone,2);
        if(Big)Say(It->Nameplate,P.X+6,P.Y+4,Bone);
    }
    if(Big)Say(TEXT("VALEMERE     /     North up     ·     Drag to pan     ·     Wheel to zoom     ·     Home to centre     ·     Esc to close"),X,Y+Side+8,Gold,1);
}
