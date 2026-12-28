#include "RouterLease.h"
#include "Async/Async.h"
#include "SocketSubsystem.h"
#include "IPAddress.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#include <upnp.h>
#include <wrl/client.h>
THIRD_PARTY_INCLUDES_END
#include "Windows/HideWindowsPlatformTypes.h"

namespace Gateway
{
using Microsoft::WRL::ComPtr;
using Service=ComPtr<IUPnPService>;

// Windows' IGD control point marshals the SOAP arguments as VARIANT arrays.
static HRESULT Call(IUPnPService* WAN,const TCHAR* Action,TArray<FString> Args,TArray<FString>& Out)
{
    VARIANT In,Result,Value;
    VariantInit(&In);VariantInit(&Result);VariantInit(&Value);
    In.vt=VT_ARRAY|VT_VARIANT;
    In.parray=SafeArrayCreateVector(VT_VARIANT,0,Args.Num());
    if(!In.parray)return E_OUTOFMEMORY;
    for(long I=0;I<Args.Num();++I)
    {
        VARIANT A;VariantInit(&A);A.vt=VT_BSTR;A.bstrVal=SysAllocString(*Args[I]);
        SafeArrayPutElement(In.parray,&I,&A);
        VariantClear(&A);
    }
    BSTR Verb=SysAllocString(Action);
    HRESULT Status=WAN->InvokeAction(Verb,In,&Result,&Value);
    SysFreeString(Verb);
    if(SUCCEEDED(Status) && Result.vt==(VT_ARRAY|VT_VARIANT) && Result.parray)
    {
        long L=0,H=-1;
        SafeArrayGetLBound(Result.parray,1,&L);SafeArrayGetUBound(Result.parray,1,&H);
        for(long I=L;I<=H && Out.Num()<16;++I)
        {
            VARIANT V;VariantInit(&V);
            SafeArrayGetElement(Result.parray,&I,&V);
            if(SUCCEEDED(VariantChangeType(&V,&V,0,VT_BSTR)) && V.bstrVal)Out.Emplace(V.bstrVal);
            else Out.AddDefaulted();
            VariantClear(&V);
        }
    }
    VariantClear(&In);VariantClear(&Result);VariantClear(&Value);
    return Status;
}
template<class Item,class Group,class Visit> bool Each(Group* Collection,Visit Fn)
{
    ComPtr<IUnknown> Unknown;ComPtr<IEnumVARIANT> Items;
    if(!Collection || FAILED(Collection->get__NewEnum(&Unknown)) || !Unknown || FAILED(Unknown.As(&Items)))return false;
    for(int I=0;I<64;++I)
    {
        VARIANT V;VariantInit(&V);
        if(Items->Next(1,&V,nullptr)!=S_OK)break;
        ComPtr<Item> Object;
        if(V.vt==VT_DISPATCH && V.pdispVal)V.pdispVal->QueryInterface(IID_PPV_ARGS(&Object));
        if(V.vt==VT_UNKNOWN && V.punkVal)V.punkVal->QueryInterface(IID_PPV_ARGS(&Object));
        VariantClear(&V);
        if(Object && Fn(Object.Get()))return true;
    }
    return false;
}
static Service Locate(IUPnPDevices* Group,int Depth=0)
{
    Service Found;
    if(Depth>=5)return Found;
    Each<IUPnPDevice>(Group,[&](IUPnPDevice* Device){
        ComPtr<IUPnPServices> Services;
        Device->get_Services(&Services);
        if(Each<IUPnPService>(Services.Get(),[&](IUPnPService* WAN){
            BSTR Id=nullptr;WAN->get_ServiceTypeIdentifier(&Id);
            FString Kind(Id?Id:L"");SysFreeString(Id);
            if(!Kind.StartsWith(TEXT("urn:schemas-upnp-org:service:WANIPConnection:")) && !Kind.StartsWith(TEXT("urn:schemas-upnp-org:service:WANPPPConnection:")))return false;
            Found=WAN;return true;
        }))return true;
        ComPtr<IUPnPDevices> Children;
        if(SUCCEEDED(Device->get_Children(&Children)) && Children)Found=Locate(Children.Get(),Depth+1);
        return Found.Get()!=nullptr;
    });
    return Found;
}
static void Run(FRouterLease& Job,const FString& LAN,const FString& Port)
{
    ComPtr<IUPnPDeviceFinder> Finder;
    ComPtr<IUPnPDevices> Devices;
    if(FAILED(CoCreateInstance(__uuidof(UPnPDeviceFinder),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&Finder))))
    {Job.Update(TEXT("Windows UPnP unavailable. Use LAN or VPN."));return;}
    BSTR Kind=SysAllocString(L"urn:schemas-upnp-org:device:InternetGatewayDevice:1");
    Finder->FindByType(Kind,0,&Devices);SysFreeString(Kind);
    auto WAN=Locate(Devices.Get());
    if(Job.Stop)return;
    if(!WAN){Job.Update(TEXT("No IGD found. Check UPnP or use manual forwarding, LAN or VPN."));return;}
    TArray<FString> Address;
    Call(WAN.Get(),TEXT("GetExternalIPAddress"),{},Address);
    FIPv4Address IP,Local;
    if(!FIPv4Address::Parse(LAN,Local) || Local.A==127 || Local.A==0 || Address.Num()!=1 || !FIPv4Address::Parse(Address[0],IP) || IP.A==0)
    {Job.Update(TEXT("Router or LAN address unavailable. Use a private VPN."));return;}
    if(IP.A==10 || IP.A==127 || (IP.A==192 && IP.B==168) || (IP.A==172 && IP.B>=16 && IP.B<=31) ||
        (IP.A==100 && IP.B>=64 && IP.B<=127) || (IP.A==169 && IP.B==254) || IP.A>=224)
    {Job.Update(TEXT("Possible double NAT or carrier NAT. Try a private VPN."));return;}
    const FString Tag=TEXT("ETA-")+FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(18);
    TArray<FString> Key{TEXT(""),Port,TEXT("UDP")};
    auto Inspect=[&](int& Seconds)
    {
        TArray<FString> Result;
        HRESULT H=Call(WAN.Get(),TEXT("GetSpecificPortMappingEntry"),Key,Result);
        if(H==UPNP_E_ACTION_SPECIFIC_BASE+(714-FAULT_ACTION_SPECIFIC_BASE))return 0;
        if(FAILED(H) || Result.Num()<5)return -1;
        if(Result[0]!=Port || Result[1]!=LAN || Result[3]!=Tag)return -2;
        Seconds=FCString::Atoi(*Result[4]);
        return FCString::Atoi(*Result[2])!=0 || Result[2].Equals(TEXT("True"),ESearchCase::IgnoreCase)?1:2;
    };
    int Seconds=0;
    bool Owned=false;
    while(!Job.Stop)
    {
        int State=Inspect(Seconds);
        if(State!=(Owned?1:0))
        {
            Job.Update(State==-2?TEXT("UDP port in use. Choose another."):TEXT("Cannot verify router entry. Use manual forwarding or VPN."));break;
        }
        TArray<FString> Add=Key,Output;
        Add.Append(TArray<FString>{Port,LAN,TEXT("1"),Tag,TEXT("600")});
        if(Job.Stop)break;
        HRESULT H=Call(WAN.Get(),TEXT("AddPortMapping"),Add,Output);
        int After=Inspect(Seconds);
        Owned=After>0;
        if(FAILED(H) || After!=1 || Seconds<=0 || Seconds>600)
        {Job.Update(TEXT("Temporary mapping not verified. Inspect the router. Use LAN or VPN."));break;}
        Job.Update(TEXT("UDP mapping verified. Internet reachability still untested."),IP.ToString());
        for(int I=0;I<Seconds*5 && !Job.Stop;++I)FPlatformProcess::Sleep(.1f);
    }
    if(Owned && Inspect(Seconds)>0)
    {
        TArray<FString> Output;
        const bool OK=SUCCEEDED(Call(WAN.Get(),TEXT("DeletePortMapping"),Key,Output)) && Inspect(Seconds)==0;
        UE_LOG(LogTemp,Display,TEXT("MP owned lease cleanup confirmed %d"),int(OK));
    }
}
}
FString FRouterLease::LocalIP()
{
    bool Any=false;
    auto IP=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->GetLocalHostAddr(*GLog,Any);
    return IP->ToString(false);
}
TSharedPtr<FRouterLease,ESPMode::ThreadSafe> FRouterLease::Start(int Port)
{
    auto Job=MakeShared<FRouterLease,ESPMode::ThreadSafe>();
    Job->Update(TEXT("Looking for a gateway…"));
    Async(EAsyncExecution::Thread,[Job,LAN=LocalIP(),Port]{
        if(SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))
        {
            Gateway::Run(*Job,LAN,FString::FromInt(Port));CoUninitialize();
        }
        else Job->Update(TEXT("Windows UPnP initialization failed."));
        Job->Done=true;
    });
    return Job;
}
