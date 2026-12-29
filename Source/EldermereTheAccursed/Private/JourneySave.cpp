#include "DemoJourney.h"
#include "BloodFlow.h"
#include "TrialRange.h"
#include "Grounds.h"
#include "JsonObjectConverter.h"
#include "Misc/Base64.h"
#include "Misc/FileHelper.h"
#include "Kismet/GameplayStatics.h"
#include "MoviePlayer.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

namespace JourneyFiles
{
    FString Root(int Slot,bool Manual)
    {
        return FPaths::ProjectSavedDir()/TEXT("EldermereDemo02")/FString::FromInt(Slot)/(Manual?TEXT("Manual"):TEXT("Auto"));
    }
    TArray<FString> Records(int Slot,bool Manual)
    {
        TArray<FString> Result;
        IFileManager::Get().FindFiles(Result,*(Root(Slot,Manual)/TEXT("*.sav")),true,false);
        Result.Sort([](const FString& A,const FString& B){return A>B;});
        return Result;
    }
    bool Valid(const FJourneyRecord& S)
    {
        if(!S.Explored.IsEmpty())
        {
            TArray<uint8> Map;
            if(!FBase64::Decode(S.Explored,Map) || (Map.Num()!=UDemoJourney::MapBytes &&
                !(S.Stage>=EJourney::Surface && Map.Num()==UDemoJourney::WideBytes)))return false;
        }
        if((!S.RobeId.IsEmpty() && (S.RobeId!=TEXT("AccursedMantle01") || S.Stage<EJourney::Victory)) ||
            (S.Robed && S.RobeId.IsEmpty()))return false;
        FGuid Id;
        if(!FGuid::Parse(S.Identity,Id) || !Id.IsValid() || S.Name.IsEmpty() || S.Name.Len()>18 ||
            S.Profession!=TEXT("Farmer") || (!S.IsCrimson() && S.Bond!=TEXT("UnboundVoid")) || S.Difficulty<0 || S.Difficulty>2 ||
            S.Cloth<0 || S.Cloth>2 || S.HP<=0 || S.HP>100 || S.MP<0 || S.MP>100 || S.Position.ContainsNaN() ||
            S.Stage<=EJourney::Create || S.Stage>EJourney::Settlement || S.Stage==EJourney::Ambush ||
            S.Stage==EJourney::Fall || S.Stage==EJourney::Stag)return false;
        const auto& T=S.Road;
        const auto& D=*GetDefault<UDemoJourney>();
        const bool Hub=S.Stage==EJourney::Settlement, Paid=T.Cart==6;
        if(T.Version!=1 || T.Cart<0 || T.Cart>6 || T.Finds<0 || T.Finds>3 || T.Wins<0 || T.Wins>100000 ||
           T.LastSite< -1 || T.LastSite>2 || T.Offered< -1 || T.Offered>2 || T.Serial<0 || T.Serial>1000000 ||
           T.Serial<T.Wins+int(T.Offered>=0) || T.Remaining<0 || !FMath::IsFinite(T.Remaining) ||
           T.Remaining>86400 || (T.Offered>=0 && T.Remaining>0) || T.Ring<0 || T.Ring>3 ||
           (T.Ring!=0)!=Paid || T.Practice<0 || (T.Known.IsEmpty() && T.Practice>0) ||
           (!T.Known.IsEmpty() && (S.XP/100+1<D.NextLevel ||
            (T.Known!=TEXT("SoulStrike") && T.Known!=(S.IsCrimson()?TEXT("BloodLance"):TEXT("VoidPulse"))))))return false;
        for(auto N:{T.HealthBought,T.HealthSold,T.ManaBought,T.ManaSold})if(N<0 || N>100000)return false;
        if(!Hub && (T.Cart || T.Finds || T.Wins || T.Serial || T.Remaining || T.LastSite!=-1 ||
            T.HealthBought || T.ManaBought || T.HealthSold || T.ManaSold || !T.Known.IsEmpty()))return false;
        if(Hub && (T.HealthBought>D.Stock || T.ManaBought>D.Stock || S.Tonics>D.Capacity || S.Phials>D.Capacity))return false;
        const int Bonus=(Paid?D.CartXP:0)+(T.Cart>=5?25:0)+T.Wins*D.HuntXP+((T.Finds&1)?15:0)+((T.Finds&2)?15:0);
        const int Gains=(Paid?D.CartPay:0)+T.Wins*D.HuntPay+(T.Ring==3?10:0)+((T.Finds&1)?5:0)
            +(T.HealthSold+T.ManaSold)*FMath::Max(1,D.Price/2)-(T.HealthBought+T.ManaBought)*D.Price;
        if(S.XP<0 || S.Gold<0 || S.Tonics<0 || S.Phials<0 || S.BoltMastery<0 || S.DrainMastery<0 || (S.IsCrimson()?S.BoltMastery:S.DrainMastery)!=0 || S.SoulMastery<0 ||
            (S.Claimed && S.Stage<EJourney::Victory) || (S.Equipped && !S.Claimed) ||
            S.Taint<0 || S.Taint>100 || (S.Stage<EJourney::Surface && (S.Taint>0 || S.SoulMastery>0)))return false;
        if(!FMath::IsFinite(S.HP) || !FMath::IsFinite(S.MP) || !FMath::IsFinite(S.Taint) ||
            S.Gold!=(S.Cache?6:0)+(S.Claimed?15:0)+Gains || S.Tonics>int(S.Cache)+int(S.Claimed)+T.HealthBought-T.HealthSold ||
            S.Phials>int(S.Vault)+T.ManaBought-T.ManaSold || ((S.Cache || S.Vault) && S.Stage<EJourney::Seal))return false;
        if(S.Stage<EJourney::First)return S.Loadout.IsEmpty() && S.XP==0 && !S.Cache && !S.BoltMastery && !S.DrainMastery;
        if(S.Loadout.Num()!=4 || !S.Loadout.Contains(S.StarterKey()))return false;
        if(S.Stage<EJourney::Surface && S.Loadout[0]!=S.StarterKey())return false;
        TSet<FString> Seen;
        for(const FString& Spell:S.Loadout)
        {
            if(Spell.IsEmpty())continue;
            if(Seen.Contains(Spell) || (Spell!=S.StarterKey() && Spell!=T.Known &&
                !(S.Equipped && S.Stage>=EJourney::Surface && Spell==TEXT("SoulStrike"))))return false;
            Seen.Add(Spell);
        }
        if(S.Stage<EJourney::Seal && S.XP!=0)return false;
        if(S.Stage>=EJourney::Seal && S.Stage<EJourney::Threshold && S.XP!=25)return false;
        if(S.Stage==EJourney::Threshold && S.XP!=85)return false;
        if(S.Stage>=EJourney::Victory && S.XP!=205+Bonus)return false;
        return true;
    }
    // Each generation is immutable. Only a verified sibling file becomes visible on rename.
    enum class ERead {Good,Invalid,Unsupported};
    ERead Read(const FString& Path,FJourneyRecord& Out)
    {
        FString Text,Version,Rest,Checksum,Json;
        if(IFileManager::Get().FileSize(*Path)>1100000 || !FFileHelper::LoadFileToString(Text,*Path)
            || !Text.Split(TEXT("|"),&Version,&Rest))return ERead::Invalid;
        if(Version!=TEXT("ELD1"))return ERead::Unsupported;
        if(!Rest.Split(TEXT("|"),&Checksum,&Json) || Checksum!=FString::Printf(TEXT("%08X"),FCrc::StrCrc32(*Json)))return ERead::Invalid;
        TSharedPtr<FJsonObject> Object;
        if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Object) || !Object.IsValid())return ERead::Invalid;
        if(!Object->HasField(TEXT("road")))
        {
            // ELD1 before v0.3. The original generation stays immutable.
            Object->SetObjectField(TEXT("road"),FJsonObjectConverter::UStructToJsonObject(FCrossingRecord{}));
        }
        // Pre-0.2.3 snapshots omit both wardrobe fields. Preserve the original file.
        // A partially missing pair remains invalid under strict conversion.
        if(!Object->HasField(TEXT("robeId")) && !Object->HasField(TEXT("robed")))
        {
            Object->SetStringField(TEXT("robeId"),TEXT(""));
            Object->SetBoolField(TEXT("robed"),false);
        }
        // Older ELD1 snapshots have no map. All gameplay fields remain strictly required.
        if(!Object->HasField(TEXT("explored")))Object->SetStringField(TEXT("explored"),TEXT(""));
        if(!Object->HasField(TEXT("drainMastery")) && Object->HasField(TEXT("bond")) &&
            Object->GetStringField(TEXT("bond"))==TEXT("UnboundVoid"))Object->SetNumberField(TEXT("drainMastery"),0);
        if(!FJsonObjectConverter::JsonObjectToUStruct(Object.ToSharedRef(),&Out,0,0,true) || !Valid(Out))return ERead::Invalid;
        return ERead::Good;
    }
}
using namespace JourneyFiles;

FString UDemoJourney::DescribeSlot(FString* Bond) const
{
    for(bool Manual:{false,true})
    {
        bool Damaged=false;
        for(const FString& File:Records(Slot,Manual))
        {
            FJourneyRecord S;
            ERead Result=Read(Root(Slot,Manual)/File,S);
            if(Result==ERead::Unsupported)return TEXT("Newer version");
            if(Result==ERead::Invalid){Damaged=true;continue;}
            if(Bond)*Bond=S.Bond;
            return S.Name+(Damaged?TEXT(" (backup)"):Manual?TEXT(" (manual)"):TEXT(""));
        }
        if(Damaged)return TEXT("Damaged record");
    }
    return TEXT("Empty");
}

bool UDemoJourney::Save(EJourney Next,bool Manual)
{
    if(!W->HasAuthority() || Dead || Travelling || (Fighting>=0 && Next==EJourney::Settlement) || (Manual && (StoryLocked() || Combat() || Next!=State.Stage)))return false;
    FJourneyRecord S=State;
    S.Stage=Next;
    if(Survey.Num()==MapBytes || (Next>=EJourney::Surface && Survey.Num()==WideBytes))S.Explored=FBase64::Encode(Survey);
    S.Position=W->GetActorLocation();
    S.HP=C->Life; S.MP=C->Mana; S.Taint=C->Corruption;
    if(Next==EJourney::Arrival && State.Stage==EJourney::Fall){S.HP=FMath::Clamp(FallHP,1.f,99.f);S.MP=100;S.Position=FVector(-6450,-1800,93);}
    if(Next==EJourney::First && !Learned())S.Loadout={S.StarterKey(),TEXT(""),TEXT(""),TEXT("")};
    else if(Learned())
    {
        S.Loadout.Reset();
        for(int Id:C->Slots)S.Loadout.Add(Id==StarterId()?S.StarterKey():Id==Starter::Soul?TEXT("SoulStrike"):Id==NativeSpell()?NativeKey():FString());
    }
    if(Next==EJourney::Surface && !Escaped())S.Position=FVector(3014,736,0);
    if(Next==EJourney::Surface && !Escaped() && State.Equipped && S.Loadout.Num()==4)S.Loadout[1]=TEXT("SoulStrike");
    FString Json;
    const FString Dir=Root(Slot,Manual);
    const FString File=Dir/FString::Printf(TEXT("%019lld.sav"),(long long)FDateTime::UtcNow().GetTicks());
    const FString Temp=File+TEXT(".pending");
    FJourneyRecord Checkpoint;
    if(!Valid(S) || !FJsonObjectConverter::UStructToJsonObjectString(S,Json) ||
       !IFileManager::Get().MakeDirectory(*Dir,true) ||
       !FFileHelper::SaveStringToFile(FString::Printf(TEXT("ELD1|%08X|"),FCrc::StrCrc32(*Json))+Json,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
       Read(Temp,Checkpoint)!=ERead::Good || !IFileManager::Get().Move(*File,*Temp,false))
    {
        LastIssue=TEXT("Write failed");
        FailedSave=true;
        Notify(TEXT("Record not committed. Check storage and reload."));
        UE_LOG(LogTemp,Error,TEXT("JOURNEY save rejected stage %d"),int(Next));
        return false;
    }
    ConfirmObjective(State.Stage,Next);
    State=S;
    ManualCheckpoint=Manual;
    FailedSave=false;ShownSlot=0;
    UE_LOG(LogTemp,Display,TEXT("JOURNEY saved %d %s HP %.0f MP %.0f XP %d"),int(Next),Manual?TEXT("manual"):TEXT("auto"),S.HP,S.MP,S.XP);
    return true;
}

bool UDemoJourney::Load(bool Manual,bool Retry)
{
    if(Travelling || !W->HasAuthority())return false;
    // Retry the chosen timeline even if the other stream reached a later milestone.
    if(Retry)Manual=ManualCheckpoint;
    bool Backup=false;
    for(const FString& File:Records(Slot,Manual))
    {
        FJourneyRecord S;
        const ERead Result=Read(Root(Slot,Manual)/File,S);
        if(Result==ERead::Unsupported){LastIssue=TEXT("Unsupported record");Notify(TEXT("Unsupported version. Record preserved."));return false;}
        if(Result==ERead::Invalid){Backup=true;continue;}
        if(State.Stage!=EJourney::Create && (S.Identity!=State.Identity || S.Bond!=State.Bond))
        {
            LastIssue=TEXT("Character mismatch");
            Notify(TEXT("Different character in this record. Return to character selection."));
            return false;
        }
        ManualCheckpoint=Manual;
        if(Backup)LastIssue=TEXT("Recovered backup");
        FeedbackTime=0;RiseOnArrival=false;
        State=S;
        UE_LOG(LogTemp,Display,TEXT("JOURNEY loaded %d backup %d retry %d"),int(S.Stage),Backup,Retry);
        if(Retry){State.HP=100;State.MP=100;}
        Notify(Backup?TEXT("Damaged record preserved. Loaded earlier checkpoint."):TEXT("Checkpoint restored"));
        Travel();
        return true;
    }
    if(Backup)LastIssue=TEXT("No valid record");
    Notify(Backup?TEXT("No valid record. Damaged files preserved."):TEXT("No record here"));
    return false;
}
void UDemoJourney::Begin()
{
    if(State.Stage!=EJourney::Create || !W->HasAuthority())return;
    if(!Records(Slot,false).IsEmpty() || !Records(Slot,true).IsEmpty()){Notify(TEXT("Occupied. Choose an empty slot or load."));return;}
    State.Name=State.Name.TrimStartAndEnd();
    if(State.Name.IsEmpty()){Notify(TEXT("Type a name first"));return;}
    State.Identity=FGuid::NewGuid().ToString();
    if(Save(EJourney::Dawn))Scene(EJourney::Dawn,21);
}
void UDemoJourney::Travel()
{
    C->Interrupt();
    BloodFlow::Reset(*this);
    StopVoice();
    Travelling=true;
    const bool CryptMap=State.Stage>=EJourney::Arrival && !Escaped();
    // No world references on the loading thread and no minimum wait imposed on travel.
    if(!GIsEditor && FApp::CanEverRender() && IsMoviePlayerEnabled() && GetMoviePlayer())
    {
        FLoadingScreenAttributes Loading;
        Loading.bAutoCompleteWhenLoadingCompletes=true;
        const FString Name=CryptMap?TEXT("Burial crypt"):Escaped()?TEXT("Valemere"):TEXT("Briarhaven");
        Loading.WidgetLoadingScreen=SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(.005f,.008f,.012f))
            .HAlign(HAlign_Center).VAlign(VAlign_Center)
            [
                SNew(STextBlock).Text(FText::FromString(TEXT("E L D E R M E R E\\n\\n")+Name+TEXT("    •    Loading")))
                .Font(FCoreStyle::GetDefaultFontStyle("Regular",21)).Justification(ETextJustify::Center)
                .ColorAndOpacity(FLinearColor(.89f,.67f,.32f))
            ];
        GetMoviePlayer()->SetupLoadingScreen(Loading);
    }
    UGameplayStatics::OpenLevel(W,CryptMap?TEXT("/Game/Crypt02/L_BriarhavenCrypt"):TEXT("/Game/Valemere/L_ValemereStudy"));
}
void UDemoJourney::Menu()
{
    FeedbackTime=0;
    State=FJourneyRecord{};
    HintTime=0;ShownSlot=0;ManualCheckpoint=false;
    Travel();
}

// Negative fixtures are confined to the unique test UserDir.
bool JourneyRecoveryProof(UDemoJourney& Journey)
{
    if(!Journey.IsCheck() || Journey.Slot!=1 || Journey.State.Stage!=EJourney::Threshold)return false;
    auto& Files=IFileManager::Get();
    const FString Dir=JourneyFiles::Root(1,false);
    const FString Other=JourneyFiles::Root(2,false);
    const FString Invalid=Dir/TEXT("0999999999999999999.sav");
    const FString Temp=Dir/TEXT("1000000000000000000.sav.pending");
    const FString Future=Other/TEXT("123.sav");
    if(Files.FileExists(*Future) || Files.FileExists(*Temp) || Files.FileExists(*Invalid))return false;
    if(!Files.MakeDirectory(*Other,true) ||
       !FFileHelper::SaveStringToFile(TEXT("ELD2|reserved"),*Future) ||
       !FFileHelper::SaveStringToFile(TEXT("interrupted"),*Temp) ||
       !FFileHelper::SaveStringToFile(TEXT("bad record"),*Invalid))return false;
    if(!Journey.Crimson())
    {
        // Exercise the old Void schema in this isolated run without touching a player record.
        const FString Old=Other/TEXT("Legacy.fixture");
        FString LegacyText;
        TSharedRef<FJsonObject> Legacy=MakeShared<FJsonObject>();
        if(!FJsonObjectConverter::UStructToJsonObject(FJourneyRecord::StaticStruct(),&Journey.State,Legacy))return false;
        const TSharedRef<TJsonWriter<>> Writer=TJsonWriterFactory<>::Create(&LegacyText);
        Legacy->RemoveField(TEXT("drainMastery"));
        Legacy->RemoveField(TEXT("road"));
        FJourneyRecord Prior;
        if(!FJsonSerializer::Serialize(Legacy,Writer) ||
            !FFileHelper::SaveStringToFile(FString::Printf(TEXT("ELD1|%08X|"),FCrc::StrCrc32(*LegacyText))+LegacyText,*Old) ||
            JourneyFiles::Read(Old,Prior)!=JourneyFiles::ERead::Good || Prior.DrainMastery!=0 ||
            Prior.Identity!=Journey.State.Identity || Prior.Loadout!=Journey.State.Loadout || Prior.IsCrimson())return false;
        UE_LOG(LogTemp,Display,TEXT("JOURNEY prior Void record preserved"));
    }
    Journey.Slot=2;
    bool Rejected=!Journey.Load() && Files.FileExists(*Future);
    Journey.Slot=1;
    auto Illegal=Journey.State;Illegal.Claimed=true;
    if(!Rejected || JourneyFiles::Valid(Illegal) || JourneyFiles::Records(1,false)[0]!=TEXT("0999999999999999999.sav"))return false;
    UE_LOG(LogTemp,Display,TEXT("JOURNEY invalid entitlement and future rejected, pending ignored, corrupt newest retained"));
    return true;
}
