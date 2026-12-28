#include "Preview.h"
#include "Net/UnrealNetwork.h"
#include "RouterLease.h"
#include "ValeMarch.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/NetDriver.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "IPAddress.h"
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <bcrypt.h>
#include "Windows/HideWindowsPlatformTypes.h"

namespace Meeting
{
constexpr int Version=1001;
bool Label(const FString& S)
{
    if(S.IsEmpty() || S.Len()>20 || S.TrimStartAndEnd().IsEmpty())return false;
    for(auto C:S)if(!FChar::IsAlnum(C) && C!=' ' && C!='-')return false;
    return true;
}
FString Random()
{
    uint8 Rand[16];
    if(BCryptGenRandom(nullptr,Rand,sizeof(Rand),BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0)return {};
    return BytesToHex(Rand,sizeof(Rand));
}
// A high-entropy invite never appears in UE travel URLs, login options or diagnostics.
FString Answer(const FString& Secret,const FString& Challenge,const FString& Name,bool Red)
{
    if(Secret.Len()!=32 || Challenge.Len()!=32 || !Label(Name))return {};
    FTCHARToUTF8 Key(*Secret);
    const FString Statement=FString::Printf(TEXT("Eldermere-%d-%s-%d-%s"),Version,*Challenge,int(Red),*Name);
    FTCHARToUTF8 Message(*Statement);
    BCRYPT_ALG_HANDLE Provider=nullptr;
    if(BCryptOpenAlgorithmProvider(&Provider,BCRYPT_SHA256_ALGORITHM,nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG))return {};
    unsigned char Digest[32];
    const auto Status=BCryptHash(Provider,(PUCHAR)Key.Get(),Key.Length(),(PUCHAR)Message.Get(),Message.Length(),Digest,sizeof(Digest));
    BCryptCloseAlgorithmProvider(Provider,0);
    return Status?FString():BytesToHex(Digest,sizeof(Digest));
}
bool Match(const FString& A,const FString& B)
{
    if(A.Len()!=64 || B.Len()!=64)return false;
    uint32 Difference=0;
    for(int i=0;i<64;i++)Difference|=uint32(A[i]^B[i]);
    return !Difference;
}
bool Probe()
{
#if UE_BUILD_SHIPPING
    return false;
#else
    FString Host;
    return FParse::Param(FCommandLine::Get(),TEXT("MPProbe")) &&
        FParse::Value(FCommandLine::Get(),TEXT("MULTIHOME="),Host) && Host==TEXT("127.0.0.1");
#endif
}
}

void UPreviewSession::Init()
{
    Super::Init();
    GEngine->OnNetworkFailure().AddUObject(this,&UPreviewSession::NetworkLost);
}
AGameModeBase* UPreviewSession::CreateGameModeForURL(FURL URL,UWorld* World)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("PrivatePreview")))
    {
        URL.RemoveOption(TEXT("game="));
        URL.AddOption(TEXT("game=/Script/EldermereTheAccursed.PreviewMode"));
    }
    return Super::CreateGameModeForURL(URL,World);
}
void UPreviewSession::Close()
{
    if(Lease)Lease->Stop=true;
    Lease.Reset();Region.Reset();
    Hosting=Connecting=Live=Consent=false;
    Secret.Reset();
}
void UPreviewSession::Shutdown()
{
    if(GEngine)GEngine->OnNetworkFailure().RemoveAll(this);
    auto ActiveLease=Lease;
    Close();
    if(ActiveLease)for(int I=0;I<40 && !ActiveLease->Done;++I)FPlatformProcess::Sleep(.05f);
    Super::Shutdown();
}
void UPreviewSession::NetworkLost(UWorld* World,UNetDriver* Driver,ENetworkFailure::Type Failure,const FString& Reason)
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("PrivatePreview")) || Hosting || Leaving)return;
    if(!Connecting && !Live)return;
    Status=Reason.Contains(TEXT("Full"))?TEXT("Session full. One guest is already here."):
        Reason.Contains(TEXT("Version")) || Failure==ENetworkFailure::OutdatedClient || Failure==ENetworkFailure::OutdatedServer?
        TEXT("Different build. Both players need preview 0.0.1."):
        Reason.Contains(TEXT("Busy"))?TEXT("Another guest is joining. Retry shortly."):
        Connecting?TEXT("Could not join. Check the host address, port and firewall."):TEXT("Lost the host. Rejoin with a valid invite.");
    Close();
    UE_LOG(LogTemp,Display,TEXT("MP network return %s"),*Status);
}
APreviewMode::APreviewMode()
{
    PlayerControllerClass=APreviewPC::StaticClass();
    HUDClass=APreviewHUD::StaticClass();
    DefaultPawnClass=nullptr;
    SpectatorClass=nullptr;
    bStartPlayersAsSpectators=true;
    bPauseable=false;
}
bool APreviewMode::Full() const
{
    auto* S=GetGameInstance<UPreviewSession>();
    int N=0;
    for(TActorIterator<APreviewPC> It(GetWorld());It;++It)if(It->Authed)++N;
    return N>=FMath::Clamp(S->Limit,1,2);
}
void APreviewMode::PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& Id,FString& Error)
{
    Super::PreLogin(Options,Address,Id,Error);
    auto* S=GetGameInstance<UPreviewSession>();
    if(!Error.IsEmpty())return;
    if(!S->Hosting || !S->Live || Full()){Error=TEXT("Full");return;}
    if(UGameplayStatics::ParseOption(Options,TEXT("Protocol"))!=FString::FromInt(Meeting::Version))
    {Error=TEXT("Version");return;}
    for(TActorIterator<APreviewPC> It(GetWorld());It;++It)if(!It->IsLocalController()){Error=TEXT("Busy");return;}
    if(GetWorld()->GetTimeSeconds()-LastAttempt<1){Error=TEXT("Busy");return;}
    LastAttempt=GetWorld()->GetTimeSeconds();
}
void APreviewMode::PostLogin(APlayerController* NewPC)
{
    Super::PostLogin(NewPC);
    auto* PC=CastChecked<APreviewPC>(NewPC);
    if(PC->IsLocalController())return;
    if(Full() || !GetGameInstance<UPreviewSession>()->Hosting){PC->Deadline=.01;return;}
    PC->Nonce=Meeting::Random();
    PC->Deadline=GetWorld()->GetTimeSeconds()+10;
    PC->Challenge(PC->Nonce);
}
void APreviewMode::Logout(AController* Exiting)
{
    if(auto* PC=Cast<APreviewPC>(Exiting);PC && PC->Mine)
    {
        PC->Mine->Cancel();PC->Mine->Destroy();PC->Mine=nullptr;
        UE_LOG(LogTemp,Display,TEXT("MP peer removed"));
    }
    Super::Logout(Exiting);
}
void APreviewMode::Admit(APreviewPC& PC,const FString& Name,bool Blood)
{
    if(PC.Authed || Full() || !Meeting::Label(Name))return;
    auto* S=GetGameInstance<UPreviewSession>();
    FActorSpawnParameters P;
    P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector At=PC.IsLocalController()?FVector(800,416,330):FVector(1080,300,375);
    auto* Hero=GetWorld()->SpawnActor<APreviewHero>(At,FRotator::ZeroRotator,P);
    if(!Hero)return;
    Hero->Nameplate=Name;Hero->Blood=Blood;
    PC.Deadline=0;PC.Authed=true;PC.Mine=Hero;
    PC.SetViewTarget(Hero);
    PC.Accepted(Hero,S->Room);
    UE_LOG(LogTemp,Display,TEXT("MP admitted %s bond %d"),PC.IsLocalController()?TEXT("host"):TEXT("guest"),int(Blood));
}
void APreviewPC::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(APreviewPC,Mine,COND_OwnerOnly);
}
APreviewPC::APreviewPC()
{
    bAutoManageActiveCameraTarget=false;
    bShowMouseCursor=true;
}
void APreviewPC::BeginPlay()
{
    Super::BeginPlay();
    if(!IsLocalController())return;
    auto* S=GetGameInstance<UPreviewSession>();
    S->Leaving=false;
    SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    if(GetNetMode()==NM_Client || S->Live)return;
    if(S->Connecting){S->Close();S->Status=TEXT("Could not reach host. Check address and UDP port.");}
    S->Local=FRouterLease::LocalIP();
    UE_LOG(LogTemp,Display,TEXT("MP menu ready"));
    if(Meeting::Probe())
    {
        if(!S->Status.IsEmpty()){UE_LOG(LogTemp,Display,TEXT("MP probe exit %s"),*S->Status);FPlatformMisc::RequestExit(false);return;}
        S->Secret=FPlatformMisc::GetEnvironmentVariable(TEXT("ELDERMERE_TEST_INVITE"));
        FParse::Value(FCommandLine::Get(),TEXT("ProbePort="),S->Port);
        S->Blood=FParse::Param(FCommandLine::Get(),TEXT("MPBlood"));
        S->Adventurer=FParse::Param(FCommandLine::Get(),TEXT("MPHost"))?TEXT("Ash"):TEXT("Elm");
        if(FParse::Param(FCommandLine::Get(),TEXT("MPHost")))Host();
        else {S->Address=TEXT("127.0.0.1");Join();}
        return;
    }
    BuildPanel();
}
void APreviewPC::Host()
{
    auto* S=GetGameInstance<UPreviewSession>();
    if(!HasAuthority() || S->Live || S->Connecting)return;
    if(!Meeting::Label(S->Adventurer) || !Meeting::Label(S->Room) || S->Port<1024 || S->Port>65535)
    {S->Status=TEXT("Use names of 1–20 letters or numbers and a port from 1024 to 65535.");return;}
    if(!Meeting::Probe())S->Secret=Meeting::Random();
    if(S->Secret.Len()!=32){S->Status=TEXT("Could not create an invite.");return;}
    FURL URL=GetWorld()->URL;
    URL.Port=S->Port;URL.AddOption(TEXT("listen"));
    if(!GetWorld()->Listen(URL)){S->Status=TEXT("Could not bind UDP. Choose another port.");return;}
    auto LocalAddr=GetWorld()->GetNetDriver()->GetLocalAddr();
    if(LocalAddr && LocalAddr->GetPort()!=S->Port)
    {S->Status=TEXT("Port busy. Choose another port.");Leave();return;}
    S->Hosting=true;
    GetWorld()->GetAuthGameMode<APreviewMode>()->Admit(*this,S->Adventurer,S->Blood);
    if(S->Consent && !Meeting::Probe())S->Lease=FRouterLease::Start(S->Port);
    UE_LOG(LogTemp,Display,TEXT("MP listen ready"));
}
void APreviewPC::Join()
{
    auto* S=GetGameInstance<UPreviewSession>();
    if(S->Live || S->Connecting)return;
    FString IP,PortText;
    if(S->Address.Split(TEXT(":"),&IP,&PortText))
    {
        if(!PortText.IsNumeric()){S->Status=TEXT("Invalid port.");return;}
        S->Port=FCString::Atoi(*PortText);S->Address=IP;
    }
    FIPv4Address Parsed;
    if(S->Port<1024 || S->Port>65535 || !FIPv4Address::Parse(S->Address,Parsed) || Parsed.ToString()!=S->Address ||
       Parsed.A==0 || Parsed.A>=224 || !Meeting::Label(S->Adventurer) || S->Secret.Len()!=32)
    {S->Status=TEXT("Check the IPv4 address, port, name and 32-character invite.");return;}
    S->Connecting=true;S->Status=TEXT("Connecting to host…");
    const int Protocol=Meeting::Probe() && FParse::Param(FCommandLine::Get(),TEXT("MPWrongBuild"))?1:Meeting::Version;
    ClientTravel(FString::Printf(TEXT("%s:%d?Protocol=%d"),*S->Address,S->Port,Protocol),TRAVEL_Absolute);
}
void APreviewPC::Challenge_Implementation(const FString& Salt)
{
    auto* S=GetGameInstance<UPreviewSession>();
    if(!S->Connecting)return;
    Authenticate(Meeting::Answer(S->Secret,Salt,S->Adventurer,S->Blood),S->Adventurer,S->Blood);
    S->Secret.Reset();
}
void APreviewPC::Authenticate_Implementation(const FString& Proof,const FString& Name,bool Blood)
{
    auto* S=GetGameInstance<UPreviewSession>();
    auto* Mode=GetWorld()->GetAuthGameMode<APreviewMode>();
    if(!Mode || Authed || Nonce.IsEmpty() || IsLocalController())return;
    const FString Expected=Meeting::Answer(S->Secret,Nonce,Name,Blood);
    Nonce.Reset();
    if(!S->Hosting || Mode->Full() || GetWorld()->GetTimeSeconds()>=Deadline || !Meeting::Match(Proof,Expected))
    {
        UE_LOG(LogTemp,Display,TEXT("MP invite rejected"));
        Refuse(TEXT("Incorrect or expired invite."));
        Deadline=GetWorld()->GetTimeSeconds()+.75;
        return;
    }
    Mode->Admit(*this,Name,Blood);
}
void APreviewPC::TickActor(float Dt,ELevelTick Type,FActorTickFunction& Function)
{
    Super::TickActor(Dt,Type,Function);
    if(HasAuthority() && !IsLocalController() && !Authed && Deadline>0 && GetWorld()->GetTimeSeconds()>Deadline)
    {
        Deadline=0;
        if(auto* Mode=GetWorld()->GetAuthGameMode();Mode && Mode->GameSession)
            Mode->GameSession->KickPlayer(this,FText::FromString(TEXT("Private session admission failed")));
    }
}
void APreviewPC::Accepted_Implementation(APreviewHero* Who,const FString& RoomName)
{
    auto* S=GetGameInstance<UPreviewSession>();
    if(Who)Mine=Who;
    Authed=true;
    S->Connecting=false;S->Live=true;S->Room=RoomName;
    S->Status=S->Hosting?TEXT("Listening. Internet reachability unverified."):TEXT("Joined a private game.");
    if(Mine)SetViewTarget(Mine);
    HidePanel();
    UE_LOG(LogTemp,Display,TEXT("MP ready %s"),Mine?TEXT("character"):TEXT("pending"));
}
void APreviewPC::Refuse_Implementation(const FString& Reason)
{
    GetGameInstance<UPreviewSession>()->Status=Reason;
    UE_LOG(LogTemp,Display,TEXT("MP refused %s"),*Reason);
    Leave();
}
void APreviewPC::Leave()
{
    auto* S=GetGameInstance<UPreviewSession>();
    if(S->Leaving)return;
    S->Leaving=true;
    if(S->Hosting)
    {
        for(TActorIterator<APreviewPC> It(GetWorld());It;++It)if(*It!=this)It->Refuse(TEXT("The host ended the session."));
        S->Status=TEXT("Session closed. Previous invites are invalid.");
    }
    else if(S->Live)S->Status=TEXT("Left the session.");
    S->Close();
    UGameplayStatics::OpenLevel(this,TEXT("/Game/Valemere/L_ValemereStudy"),true);
}
void APreviewPC::EndPlay(const EEndPlayReason::Type Reason)
{
    if(IsLocalController()){Record();HidePanel();}
    Super::EndPlay(Reason);
}
