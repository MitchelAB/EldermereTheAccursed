#include "WarlockStoryInputBindings.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "UserSettings/EnhancedInputUserSettings.h"

const FName UWarlockStoryInputBindings::InteractMapping(TEXT("Interact"));
const FName UWarlockStoryInputBindings::DodgeMapping(TEXT("Dodge"));
const FName UWarlockStoryInputBindings::CastPrimaryMapping(TEXT("CastPrimary"));
const FName UWarlockStoryInputBindings::CastRightHandMapping(TEXT("CastRightHand"));
const FName UWarlockStoryInputBindings::CastAbilityOneMapping(TEXT("CastAbilityOne"));
const FName UWarlockStoryInputBindings::CastAbilityTwoMapping(TEXT("CastAbilityTwo"));
const FName UWarlockStoryInputBindings::SpellLoadoutMapping(TEXT("SpellLoadout"));

namespace
{
    UEnhancedInputUserSettings* GetSettings(const APlayerController* Player)
    {
        if (!Player)
        {
            return nullptr;
        }

        const auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer());
        return Input ? Input->GetUserSettings() : nullptr;
    }

    const FPlayerKeyMapping* GetPrimaryMapping(const UEnhancedPlayerMappableKeyProfile* Profile, FName MappingName)
    {
        const FKeyMappingRow* Row = Profile ? Profile->GetPlayerMappingRows().Find(MappingName) : nullptr;
        if (Row)
        {
            for (const FPlayerKeyMapping& Mapping : Row->Mappings)
            {
                if (Mapping.GetSlot() == EPlayerMappableKeySlot::First)
                {
                    return &Mapping;
                }
            }
        }
        return nullptr;
    }
}

FKey UWarlockStoryInputBindings::GetBoundKey(const APlayerController* Player, FName MappingName)
{
    const UEnhancedInputUserSettings* Settings = GetSettings(Player);
    const FPlayerKeyMapping* Mapping = GetPrimaryMapping(Settings ? Settings->GetActiveKeyProfile() : nullptr, MappingName);
    return Mapping ? Mapping->GetCurrentKey() : EKeys::Invalid;
}

bool UWarlockStoryInputBindings::RebindKey(const APlayerController* Player, FName MappingName, FKey NewKey)
{
    if (!NewKey.IsValid() || !NewKey.IsDigital() || !NewKey.IsBindableToActions() || NewKey.IsGamepadKey()
        || NewKey.IsTouch() || NewKey.IsGesture() || NewKey.IsVirtual() || NewKey.IsDeprecated() || NewKey == EKeys::AnyKey)
    {
        return false;
    }

    UEnhancedInputUserSettings* Settings = GetSettings(Player);
    const UEnhancedPlayerMappableKeyProfile* Profile = Settings ? Settings->GetActiveKeyProfile() : nullptr;
    const FPlayerKeyMapping* Mapping = GetPrimaryMapping(Profile, MappingName);
    if (!Mapping)
    {
        return false;
    }

    for (const auto& Row : Profile->GetPlayerMappingRows())
    {
        if (Row.Key != MappingName)
        {
            for (const FPlayerKeyMapping& Other : Row.Value.Mappings)
            {
                if (Other.GetCurrentKey().IsSameResolvedKey(NewKey))
                {
                    return false;
                }
            }
        }
    }

    FMapPlayerKeyArgs Args;
    Args.MappingName = MappingName;
    Args.Slot = EPlayerMappableKeySlot::First;
    Args.NewKey = NewKey;
    Args.HardwareDeviceId = Mapping->GetHardwareDeviceId().HardwareDeviceIdentifier;
    Args.bCreateMatchingSlotIfNeeded = false;
    FGameplayTagContainer Failures;
    Settings->MapPlayerKey(Args, Failures);
    return Failures.IsEmpty();
}

bool UWarlockStoryInputBindings::ResetKey(const APlayerController* Player, FName MappingName)
{
    const UEnhancedInputUserSettings* Settings = GetSettings(Player);
    const FPlayerKeyMapping* Mapping = GetPrimaryMapping(Settings ? Settings->GetActiveKeyProfile() : nullptr, MappingName);
    return Mapping && RebindKey(Player, MappingName, Mapping->GetDefaultKey());
}

void UWarlockStoryInputBindings::SaveBindings(const APlayerController* Player)
{
    if (UEnhancedInputUserSettings* Settings = GetSettings(Player))
    {
        Settings->SaveSettings();
    }
}
