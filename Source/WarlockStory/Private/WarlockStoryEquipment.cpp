#include "WarlockStoryPlayerState.h"

#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"

const UWarlockStoryConduitDefinition* AWarlockStoryPlayerState::FindConduitDefinition(FName DefinitionId) const
{
    for (const auto& Reference : ConduitDefinitions)
    {
        const auto* Definition = Reference.LoadSynchronous();
        if (Definition && Definition->DefinitionId == DefinitionId)
        {
            return Definition;
        }
    }
    return nullptr;
}

bool AWarlockStoryPlayerState::OwnsConduitDefinition(FName DefinitionId) const
{
    return Conduits.ContainsByPredicate([DefinitionId](const auto& Item)
    {
        return Item.DefinitionId == DefinitionId;
    });
}

FGuid AWarlockStoryPlayerState::AddConduit(FName DefinitionId)
{
    if (!HasAuthority() || !GetActiveEntity() || Conduits.Num() >= ConduitCapacity
        || DefinitionId.IsNone() || !FindConduitDefinition(DefinitionId))
    {
        return FGuid();
    }
    const FGuid InstanceId = FGuid::NewGuid();
    Conduits.Add({InstanceId, DefinitionId});
    ForceNetUpdate();
    return InstanceId;
}

UWarlockStorySpellDefinition* AWarlockStoryPlayerState::GetEquippedConduitSpell() const
{
    const auto* Item = Conduits.FindByPredicate([this](const auto& Entry) { return Entry.InstanceId == EquippedConduitId; });
    const auto* Definition = Item && EquippedConduitId.IsValid() ? FindConduitDefinition(Item->DefinitionId) : nullptr;
    return Definition ? Definition->GrantedSpell.LoadSynchronous() : nullptr;
}

bool AWarlockStoryPlayerState::EquipConduit(FGuid InstanceId)
{
    if (!HasAuthority() || InstanceId == EquippedConduitId)
    {
        return false;
    }

    auto* Character = GetPawn<AWarlockStoryCharacter>();
    auto* Spells = Character ? Character->GetSpellcasting() : nullptr;
    if (!Spells || !Spells->CanReplaceEquipmentSpell())
    {
        return false;
    }

    const FGuid Previous = EquippedConduitId;
    EquippedConduitId = InstanceId;
    auto* Spell = GetEquippedConduitSpell();
    if (InstanceId.IsValid() && (!Spell || !Spell->bEquipmentOnly || !Spell->UltimateId.IsNone() || !CanUseSpell(Spell)))
    {
        EquippedConduitId = Previous;
        return false;
    }

    Spells->SetEquipmentSpell(Spell);
    ForceNetUpdate();
    return true;
}

void AWarlockStoryPlayerState::RestoreCampaignEquipment(const TArray<FWarlockStoryOwnedConduit>& Items, FGuid Equipped)
{
    if (!HasAuthority() || !GetAncientEntity() || !AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
    {
        return;
    }
    Conduits = Items;
    EquippedConduitId = Equipped;
    if (Equipped.IsValid() && !CanUseSpell(GetEquippedConduitSpell()))
    {
        EquippedConduitId.Invalidate();
    }
    ForceNetUpdate();
}
