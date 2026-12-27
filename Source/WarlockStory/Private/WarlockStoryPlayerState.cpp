#include "WarlockStoryPlayerState.h"

#include "Net/UnrealNetwork.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStorySpellcastingComponent.h"

const FName AWarlockStoryPlayerState::PracticeExposureEvent(TEXT("PracticeExposure"));
const FName AWarlockStoryPlayerState::PracticeResistanceEvent(TEXT("PracticeResistance"));

AWarlockStoryPlayerState::AWarlockStoryPlayerState()
{
    EntityDefinitions = {
        TSoftObjectPtr<UWarlockStoryAncientEntity>(FSoftObjectPath(TEXT("/Game/WarlockStory/Entities/DA_UnboundVoid.DA_UnboundVoid"))),
        TSoftObjectPtr<UWarlockStoryAncientEntity>(FSoftObjectPath(TEXT("/Game/WarlockStory/Entities/DA_WitheredKing.DA_WitheredKing"))),
        TSoftObjectPtr<UWarlockStoryAncientEntity>(FSoftObjectPath(TEXT("/Game/WarlockStory/Entities/DA_CrimsonSovereign.DA_CrimsonSovereign")))
    };
    ConduitDefinitions = {
        TSoftObjectPtr<UWarlockStoryConduitDefinition>(FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/Conduits/DA_PracticeVoidConduit.DA_PracticeVoidConduit"))),
        TSoftObjectPtr<UWarlockStoryConduitDefinition>(FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/Conduits/DA_PracticeBloodConduit.DA_PracticeBloodConduit")))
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
    if (PracticeEntity != Selected)
    {
        Corruption = 0;
        EquippedConduitId.Invalidate();
        if (auto* Character = GetPawn<AWarlockStoryCharacter>())
        {
            Character->GetSpellcasting()->SetEquipmentSpell(nullptr);
        }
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

bool AWarlockStoryPlayerState::ApplyCorruptionEvent(FName EventId)
{
    const auto* Entity = GetActiveEntity();
    if (!HasAuthority() || !Entity || EventId.IsNone())
    {
        return false;
    }

    if ((EventId == PracticeExposureEvent || EventId == PracticeResistanceEvent)
        && !AWarlockStoryPlayerController::IsCorruptionPracticeWorld(this))
    {
        return false;
    }

    const int32* Delta = Entity->CorruptionEventDeltas.Find(EventId);
    if (!Delta)
    {
        return false;
    }
    const int32 NewValue = static_cast<int32>(FMath::Clamp<int64>(
        static_cast<int64>(Corruption) + *Delta, 0, MaxCorruption));
    if (NewValue == Corruption)
    {
        return false;
    }
    Corruption = NewValue;
    ForceNetUpdate();
    return true;
}

void AWarlockStoryPlayerState::RestoreCampaignCorruption(int32 SavedCorruption)
{
    if (HasAuthority() && AncientEntity && AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
    {
        Corruption = FMath::Clamp(SavedCorruption, 0, MaxCorruption);
        ForceNetUpdate();
    }
}

float AWarlockStoryPlayerState::GetCorruptionSpellDamageMultiplier() const
{
    const auto* Entity = GetActiveEntity();
    if (!Entity || !FMath::IsFinite(Entity->FullCorruptionSpellDamageMultiplier))
    {
        return 1.0f;
    }
    return FMath::Lerp(1.0f, FMath::Clamp(Entity->FullCorruptionSpellDamageMultiplier, 1.0f, 2.0f),
        static_cast<float>(Corruption) / MaxCorruption);
}

bool AWarlockStoryPlayerState::CanUseSpell(const UWarlockStorySpellDefinition* Spell) const
{
    if (!Spell)
    {
        return false;
    }
    const bool bPractice = AWarlockStoryPlayerController::IsArcanePracticeWorld(this);
    const UWarlockStoryAncientEntity* Entity = GetActiveEntity();
    if (Spell->bEquipmentOnly && GetEquippedConduitSpell() != Spell)
    {
        return false;
    }
    if (AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
    {
        const bool bStarter = !Spell->bPracticeOnly && !Spell->CatalogueId.IsNone()
            && Entity && Entity->StagingSpells.ContainsByPredicate([Spell](const auto& Entry) { return Entry.Get() == Spell; });
        if (!Entity || !Spell->UltimateId.IsNone() || (!Spell->bEquipmentOnly && !bStarter))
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
        if (AncientEntity)
        {
            Destination->Corruption = Corruption;
            Destination->Conduits = Conduits;
            Destination->EquippedConduitId = EquippedConduitId;
        }
    }
}

void AWarlockStoryPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AWarlockStoryPlayerState, AncientEntity);
    DOREPLIFETIME_CONDITION(AWarlockStoryPlayerState, PracticeEntity, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(AWarlockStoryPlayerState, StoryGates, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(AWarlockStoryPlayerState, Corruption, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(AWarlockStoryPlayerState, Conduits, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(AWarlockStoryPlayerState, EquippedConduitId, COND_OwnerOnly);
}
