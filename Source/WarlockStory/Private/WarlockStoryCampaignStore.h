#pragma once

#include "CoreMinimal.h"

class UWarlockStoryCampaignSave;

enum class EWarlockStoryCampaignSlot : uint8
{
    Empty,
    Ready,
    Unsupported,
    Unreadable
};

namespace WarlockStoryCampaignStore
{
    bool IsLocalChapterProfile();
    bool TryGetIsolatedProfile(FGuid& RunId);
    EWarlockStoryCampaignSlot Read(int32 Slot, UWarlockStoryCampaignSave*& Record);
    bool Write(int32 Slot, UWarlockStoryCampaignSave& Record, bool bNewCampaign);
}
