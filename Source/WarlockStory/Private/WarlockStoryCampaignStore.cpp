#include "WarlockStoryCampaignStore.h"

#include "Dom/JsonObject.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "WarlockStoryCampaignSave.h"
#include "WarlockStoryPlayerState.h"

namespace
{
    constexpr int64 MaxRecordBytes = 256 * 1024;

    FString SlotPath(int32 Slot)
    {
        FString Directory = FPaths::ProjectSavedDir() / TEXT("Campaigns");
        FGuid RunId;
        if (WarlockStoryCampaignStore::TryGetIsolatedProfile(RunId))
        {
            Directory = FPaths::ProjectSavedDir() / TEXT("Automation/CampaignProfiles") / RunId.ToString();
        }
        else if (WarlockStoryCampaignStore::IsLocalChapterProfile())
        {
            Directory = FPaths::ProjectSavedDir() / TEXT("ChapterRehearsal");
        }
        return Directory / FString::Printf(TEXT("Campaign%d.sav"), Slot + 1);
    }

    bool ReadEquipment(const FJsonObject& Fields, UWarlockStoryCampaignSave& Record)
    {
        const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
        FString Equipped;
        if (!Fields.TryGetArrayField(TEXT("conduits"), Items)
            || Items->Num() > AWarlockStoryPlayerState::ConduitCapacity
            || !Fields.TryGetStringField(TEXT("equippedConduit"), Equipped)
            || (!Equipped.IsEmpty() && !FGuid::Parse(Equipped, Record.EquippedConduitId)))
        {
            return false;
        }
        for (const auto& Value : *Items)
        {
            const TSharedPtr<FJsonObject>* Entry = nullptr;
            FString Id;
            FString Definition;
            FGuid Guid;
            if (!Value || !Value->TryGetObject(Entry) || !Entry || !Entry->IsValid()
                || !(*Entry)->TryGetStringField(TEXT("id"), Id) || !FGuid::Parse(Id, Guid) || !Guid.IsValid()
                || !(*Entry)->TryGetStringField(TEXT("definition"), Definition) || Definition.IsEmpty() || Definition.Len() > 128)
            {
                return false;
            }
            Record.Conduits.Add({Guid, FName(*Definition)});
        }
        return true;
    }

    EWarlockStoryCampaignSlot ReadFile(const FString& Path, UWarlockStoryCampaignSave*& Record)
    {
        const int64 Size = FPlatformFileManager::Get().GetPlatformFile().FileSize(*Path);
        if (Size < 0)
        {
            return EWarlockStoryCampaignSlot::Empty;
        }
        FString Data;
        TSharedPtr<FJsonObject> Fields;
        double Version = 0.0;
        if (Size == 0 || Size > MaxRecordBytes || !FFileHelper::LoadFileToString(Data, *Path)
            || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Data), Fields) || !Fields.IsValid()
            || !Fields->TryGetNumberField(TEXT("version"), Version))
        {
            return EWarlockStoryCampaignSlot::Unreadable;
        }
        if (Version != 1.0 && Version != 2.0 && Version != UWarlockStoryCampaignSave::CurrentVersion)
        {
            return EWarlockStoryCampaignSlot::Unsupported;
        }

        FString CampaignId;
        FString Name;
        FString EntityId;
        const TArray<TSharedPtr<FJsonValue>>* Gates = nullptr;
        FGuid Guid;
        double Corruption = 0.0;
        if (!Fields->TryGetStringField(TEXT("campaignId"), CampaignId) || !FGuid::Parse(CampaignId, Guid)
            || !Fields->TryGetStringField(TEXT("characterName"), Name) || !UWarlockStoryCampaignSave::IsValidName(Name)
            || !Fields->TryGetStringField(TEXT("entityId"), EntityId) || EntityId.IsEmpty() || EntityId.Len() > 128
            || !Fields->TryGetArrayField(TEXT("storyGates"), Gates))
        {
            return EWarlockStoryCampaignSlot::Unreadable;
        }
        if (Version >= 2.0 && (!Fields->TryGetNumberField(TEXT("corruption"), Corruption)
            || !FMath::IsFinite(Corruption) || Corruption < 0.0 || Corruption > AWarlockStoryPlayerState::MaxCorruption
            || Corruption != FMath::FloorToDouble(Corruption)))
        {
            return EWarlockStoryCampaignSlot::Unreadable;
        }

        auto* Candidate = NewObject<UWarlockStoryCampaignSave>();
        Candidate->Version = UWarlockStoryCampaignSave::CurrentVersion;
        Candidate->CampaignId = Guid;
        Candidate->CharacterName = MoveTemp(Name);
        Candidate->EntityId = FName(*EntityId);
        FString SelectedSpell;
        if (Fields->TryGetStringField(TEXT("selectedSpell"), SelectedSpell) && SelectedSpell.Len() <= 128)
        {
            Candidate->SelectedSpellId = FName(*SelectedSpell);
        }
        Candidate->Corruption = static_cast<int32>(Corruption);
        if (Version >= 3.0 && !ReadEquipment(*Fields, *Candidate))
        {
            return EWarlockStoryCampaignSlot::Unreadable;
        }
        for (const auto& Gate : *Gates)
        {
            FString NameValue;
            if (!Gate || !Gate->TryGetString(NameValue) || NameValue.IsEmpty() || NameValue.Len() > 128)
            {
                return EWarlockStoryCampaignSlot::Unreadable;
            }
            Candidate->StoryGates.AddUnique(FName(*NameValue));
        }
        if (!Candidate->IsValidRecord())
        {
            return EWarlockStoryCampaignSlot::Unreadable;
        }
        Record = Candidate;
        return EWarlockStoryCampaignSlot::Ready;
    }
}

bool UWarlockStoryCampaignSave::IsValidName(const FString& Name)
{
    if (Name.IsEmpty() || Name.Len() > 32 || Name != Name.TrimStartAndEnd())
    {
        return false;
    }
    for (const TCHAR Character : Name)
    {
        if (FChar::IsControl(Character))
        {
            return false;
        }
    }
    return true;
}

bool UWarlockStoryCampaignSave::IsValidRecord() const
{
    if (Version != CurrentVersion || !CampaignId.IsValid() || EntityId.IsNone() || !IsValidName(CharacterName)
        || Corruption < 0 || Corruption > AWarlockStoryPlayerState::MaxCorruption
        || Conduits.Num() > AWarlockStoryPlayerState::ConduitCapacity)
    {
        return false;
    }
    TSet<FGuid> Owned;
    for (const auto& Item : Conduits)
    {
        if (!Item.InstanceId.IsValid() || Item.DefinitionId.IsNone() || Owned.Contains(Item.InstanceId))
        {
            return false;
        }
        Owned.Add(Item.InstanceId);
    }
    return !EquippedConduitId.IsValid() || Owned.Contains(EquippedConduitId);
}

// A manual chapter launch has persistent slots separate from both
// normal campaigns and the disposable GUIDs used by automation.
bool WarlockStoryCampaignStore::IsLocalChapterProfile()
{
#if WITH_DEV_AUTOMATION_TESTS
    return FParse::Param(FCommandLine::Get(),TEXT("WarlockChapterRehearsal"))
        && !FCString::Stristr(FCommandLine::Get(),TEXT("WarlockCampaignTestRun="));
#else
    return false;
#endif
}

bool WarlockStoryCampaignStore::TryGetIsolatedProfile(FGuid& RunId)
{
#if WITH_DEV_AUTOMATION_TESTS
    FString TestRun;
    return FParse::Value(FCommandLine::Get(), TEXT("WarlockCampaignTestRun="), TestRun) && FGuid::Parse(TestRun, RunId);
#else
    return false;
#endif
}

EWarlockStoryCampaignSlot WarlockStoryCampaignStore::Read(int32 Slot, UWarlockStoryCampaignSave*& Record)
{
    Record = nullptr;
    if (Slot < 0 || Slot >= UWarlockStoryCampaignSave::SlotCount)
    {
        return EWarlockStoryCampaignSlot::Unreadable;
    }
    const FString Path = SlotPath(Slot);
    const auto Result = ReadFile(Path, Record);
    if (Result == EWarlockStoryCampaignSlot::Ready || Result == EWarlockStoryCampaignSlot::Unsupported)
    {
        return Result;
    }
    const auto Backup = ReadFile(Path + TEXT(".bak"), Record);
    return Backup == EWarlockStoryCampaignSlot::Empty ? Result : Backup;
}

bool WarlockStoryCampaignStore::Write(int32 Slot, UWarlockStoryCampaignSave& Record, bool bNewCampaign)
{
    if (Slot < 0 || Slot >= UWarlockStoryCampaignSave::SlotCount || !Record.IsValidRecord())
    {
        return false;
    }
    auto& Files = FPlatformFileManager::Get().GetPlatformFile();
    const FString Path = SlotPath(Slot);
    if (!Files.CreateDirectoryTree(*FPaths::GetPath(Path)))
    {
        return false;
    }
    // An exclusive handle coordinates separate local game processes. The file may outlive the handle.
    const TUniquePtr<IFileHandle> Lock(Files.OpenWrite(*(Path + TEXT(".lock")), true, false));
    if (!Lock)
    {
        return false;
    }

    UWarlockStoryCampaignSave* Previous = nullptr;
    const auto Result = Read(Slot, Previous);
    if (bNewCampaign ? Result != EWarlockStoryCampaignSlot::Empty
        : (!Previous || Previous->CampaignId != Record.CampaignId || Previous->EntityId != Record.EntityId
            || Previous->CharacterName != Record.CharacterName))
    {
        return false;
    }

    const FString Temp = Path + TEXT(".tmp");
    const FString Backup = Path + TEXT(".bak");
    auto Fields = MakeShared<FJsonObject>();
    Fields->SetNumberField(TEXT("version"), Record.Version);
    Fields->SetStringField(TEXT("campaignId"), Record.CampaignId.ToString());
    Fields->SetStringField(TEXT("characterName"), Record.CharacterName);
    Fields->SetStringField(TEXT("entityId"), Record.EntityId.ToString());
    if (!Record.SelectedSpellId.IsNone())
    {
        Fields->SetStringField(TEXT("selectedSpell"), Record.SelectedSpellId.ToString());
    }
    Fields->SetNumberField(TEXT("corruption"), Record.Corruption);
    Fields->SetStringField(TEXT("equippedConduit"), Record.EquippedConduitId.IsValid()
        ? Record.EquippedConduitId.ToString() : FString());
    TArray<TSharedPtr<FJsonValue>> Items;
    for (const auto& Item : Record.Conduits)
    {
        auto Entry = MakeShared<FJsonObject>();
        Entry->SetStringField(TEXT("id"), Item.InstanceId.ToString());
        Entry->SetStringField(TEXT("definition"), Item.DefinitionId.ToString());
        Items.Add(MakeShared<FJsonValueObject>(Entry));
    }
    Fields->SetArrayField(TEXT("conduits"), MoveTemp(Items));
    TArray<TSharedPtr<FJsonValue>> Gates;
    for (const FName Gate : Record.StoryGates)
    {
        Gates.Add(MakeShared<FJsonValueString>(Gate.ToString()));
    }
    Fields->SetArrayField(TEXT("storyGates"), MoveTemp(Gates));

    FString Data;
    if (!FJsonSerializer::Serialize(Fields, TJsonWriterFactory<>::Create(&Data))
        || FTCHARToUTF8(*Data).Length() > MaxRecordBytes
        || !FFileHelper::SaveStringToFile(Data, *Temp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
    {
        return false;
    }

    // Keep a readable record across an interrupted replacement. A damaged primary cannot replace its backup.
    UWarlockStoryCampaignSave* Primary = nullptr;
    const auto PrimaryResult = ReadFile(Path, Primary);
    if (PrimaryResult == EWarlockStoryCampaignSlot::Ready)
    {
        if ((Files.FileExists(*Backup) && !Files.DeleteFile(*Backup)) || !Files.MoveFile(*Backup, *Path))
        {
            return false;
        }
    }
    else if (Files.FileExists(*Path) && (bNewCampaign || !Files.DeleteFile(*Path)))
    {
        return false;
    }
    return Files.MoveFile(*Path, *Temp);
}
