#include "WarlockStoryPlayerState.h"

#include "Net/UnrealNetwork.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStorySpellDefinition.h"

AWarlockStoryPlayerState::AWarlockStoryPlayerState()
{
    EntityDefinitions = {
        TSoftObjectPtr<UWarlockStoryAncientEntity>(FSoftObjectPath(TEXT("/Game/WarlockStory/Entities/DA_UnboundVoid.DA_UnboundVoid"))),
        TSoftObjectPtr<UWarlockStoryAncientEntity>(FSoftObjectPath(TEXT("/Game/WarlockStory/Entities/DA_WitheredKing.DA_WitheredKing"))),
        TSoftObjectPtr<UWarlockStoryAncientEntity>(FSoftObjectPath(TEXT("/Game/WarlockStory/Entities/DA_CrimsonSovereign.DA_CrimsonSovereign")))
    };
}

bool AWarlockStoryPlayerState::BindAncientEntity(FName EntityId)
{
    if (!HasAuthority() || AncientEntity || EntityId.IsNone()
        || AWarlockStoryPlayerController::IsArcanePracticeWorld(this)
        || AWarlockStoryPlayerController::IsGatewayPracticeWorld(this))
    {
        return false;
    }
    AncientEntity = FindEntity(EntityId);
    if (AncientEntity)
    {
        ForceNetUpdate();
    }
    return AncientEntity != nullptr;
}

UWarlockStoryAncientEntity* AWarlockStoryPlayerState::FindEntity(FName EntityId) const
{
    for (const auto& Reference : EntityDefinitions)
    {
        UWarlockStoryAncientEntity* Definition = Reference.LoadSynchronous();
        if (Definition && Definition->EntityId == EntityId)
        {
            return Definition;
        }
    }
    return nullptr;
}

TArray<const UWarlockStoryAncientEntity*> AWarlockStoryPlayerState::GetAvailableEntities() const
{
    TArray<const UWarlockStoryAncientEntity*> Entities;
    for (const auto& Reference : EntityDefinitions)
    {
        if (const auto* Entity = Reference.LoadSynchronous())
        {
            Entities.Add(Entity);
        }
    }
    return Entities;
}

bool AWarlockStoryPlayerState::SetPracticeEntity(FName EntityId)
{
    const bool bGatewayPractice = AWarlockStoryPlayerController::IsGatewayPracticeWorld(this);
    if (!HasAuthority() || (!bGatewayPractice && !AWarlockStoryPlayerController::IsArcanePracticeWorld(this)))
    {
        return false;
    }
    UWarlockStoryAncientEntity* Selected = FindEntity(EntityId);
    if (!Selected && !(bGatewayPractice && EntityId.IsNone()))
    {
        return false;
    }
    PracticeEntity = Selected;
    ForceNetUpdate();
    return true;
}

const UWarlockStoryAncientEntity* AWarlockStoryPlayerState::GetActiveEntity() const
{
    if (AWarlockStoryPlayerController::IsGatewayPracticeWorld(this))
    {
        return PracticeEntity;
    }
    return PracticeEntity && AWarlockStoryPlayerController::IsArcanePracticeWorld(this)
        ? PracticeEntity.Get() : AncientEntity.Get();
}

void AWarlockStoryPlayerState::SetStoryGate(FName Gate, bool bUnlocked)
{
    if (!HasAuthority() || Gate.IsNone())
    {
        return;
    }
    if (bUnlocked)
    {
        StoryGates.AddUnique(Gate);
    }
    else
    {
        StoryGates.RemoveSingleSwap(Gate);
    }
    ForceNetUpdate();
}

bool AWarlockStoryPlayerState::CanUseSpell(const UWarlockStorySpellDefinition* Spell) const
{
    if (!Spell)
    {
        return false;
    }
    const bool bPractice = AWarlockStoryPlayerController::IsArcanePracticeWorld(this);
    const UWarlockStoryAncientEntity* Entity = GetActiveEntity();
    if (AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
    {
        if (!Entity || !Spell->UltimateId.IsNone() || !Entity->StagingSpells.ContainsByPredicate(
            [Spell](const auto& Entry) { return Entry.Get() == Spell; }))
        {
            return false;
        }
    }
    else if (Spell->bPracticeOnly && !bPractice)
    {
        return false;
    }
    if (!Entity || (bPractice && Spell->School == EWarlockStoryMagicSchool::Fixture))
    {
        return Spell->School == EWarlockStoryMagicSchool::Fixture && Spell->RequiredEntityId.IsNone()
            && Spell->UltimateId.IsNone() && !Spell->bRequiresPrimaryAffinity;
    }
    return Entity->AllowsSchool(Spell->School, Spell->bRequiresPrimaryAffinity)
        && (Spell->RequiredEntityId.IsNone() || Spell->RequiredEntityId == Entity->EntityId)
        && (Spell->UltimateId.IsNone() || Entity->UltimateIds.Contains(Spell->UltimateId));
}

void AWarlockStoryPlayerState::CopyProperties(APlayerState* PlayerState)
{
    Super::CopyProperties(PlayerState);
    if (auto* Destination = Cast<AWarlockStoryPlayerState>(PlayerState); HasAuthority() && Destination && !Destination->AncientEntity)
    {
        Destination->AncientEntity = AncientEntity;
    }
}

void AWarlockStoryPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AWarlockStoryPlayerState, AncientEntity);
    DOREPLIFETIME_CONDITION(AWarlockStoryPlayerState, PracticeEntity, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(AWarlockStoryPlayerState, StoryGates, COND_OwnerOnly);
}
