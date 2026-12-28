#include "WarlockStorySpellcastingComponent.h"
#include "VillageRoute.h"
#include "TarnHands.h"

#include "Camera/CameraComponent.h"
#include "Misc/App.h"
#include "WarlockStorySpellVisual.h"
#include "WarlockStoryNiagaraFx.h"
#include "NiagaraSystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryArcanePhysicsProp.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStorySpellProjectile.h"
#include "WarlockStoryUndeadMinion.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogWarlockStorySpell, Log, All);

namespace
{
    EWarlockStorySpellSlot HandToSlot(EWarlockStorySpellHand Hand)
    {
        switch (Hand)
        {
        case EWarlockStorySpellHand::Left:
            return EWarlockStorySpellSlot::LeftHand;
        case EWarlockStorySpellHand::Right:
            return EWarlockStorySpellSlot::RightHand;
        default:
            return EWarlockStorySpellSlot::Count;
        }
    }
}

UWarlockStorySpellcastingComponent::UWarlockStorySpellcastingComponent()
    : PrimarySpellDefinition(FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/DA_FixtureBolt.DA_FixtureBolt")))
    , RightHandSpellDefinition(FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/DA_FixtureLance.DA_FixtureLance")))
    , AbilityOneDefinition(FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/DA_FixtureSpark.DA_FixtureSpark")))
    , AbilityTwoDefinition(FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/DA_FixturePulse.DA_FixturePulse")))
    , PracticeAbilityTwoDefinition(FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/DA_FixtureGravity.DA_FixtureGravity")))
{
    SetIsReplicatedByDefault(true);
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
    SlotCooldownEndsAt.Init(0.0, static_cast<int32>(EWarlockStorySpellSlot::Count));
    AdditionalSpellDefinitions.Add(TSoftObjectPtr<UWarlockStorySpellDefinition>(
        FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/DA_FixtureBurst.DA_FixtureBurst"))));
}

void UWarlockStorySpellcastingComponent::BeginPlay()
{
    Super::BeginPlay();
    if (AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
    {
        SlotSpells.Init(nullptr, static_cast<int32>(EWarlockStorySpellSlot::Count));
        GrantStagingSpells();
        return;
    }
    TArray<TObjectPtr<UWarlockStorySpellDefinition>> Defaults = {
        PrimarySpellDefinition.LoadSynchronous(),
        RightHandSpellDefinition.LoadSynchronous(),
        AbilityOneDefinition.LoadSynchronous(),
        AbilityTwoDefinition.LoadSynchronous()
    };
    for (UWarlockStorySpellDefinition* Spell : Defaults)
    {
        if (Spell)
        {
            AvailableSpells.AddUnique(Spell);
        }
    }
    for (const TSoftObjectPtr<UWarlockStorySpellDefinition>& Definition : AdditionalSpellDefinitions)
    {
        if (UWarlockStorySpellDefinition* Spell = Definition.LoadSynchronous())
        {
            AvailableSpells.AddUnique(Spell);
        }
    }
    if (AWarlockStoryPlayerController::IsArcanePracticeWorld(this))
    {
        static const TSoftObjectPtr<UWarlockStorySpellDefinition> SummonFixture(
            FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/DA_FixtureNecromancySummon.DA_FixtureNecromancySummon")));
        if (UWarlockStorySpellDefinition* Spell = SummonFixture.LoadSynchronous())
        {
            AvailableSpells.AddUnique(Spell);
        }
        if (UWarlockStorySpellDefinition* PracticeSpell = PracticeAbilityTwoDefinition.LoadSynchronous())
        {
            AvailableSpells.AddUnique(PracticeSpell);
            Defaults[static_cast<int32>(EWarlockStorySpellSlot::AbilityTwo)] = PracticeSpell;
        }
        for (const TCHAR* Name : { TEXT("EventHorizon"), TEXT("Nullification"), TEXT("DevouringVoid"),
            TEXT("ArmyOfTheDamned"), TEXT("DeathsGrasp"), TEXT("WitheredIncarnation"), TEXT("BloodDominion"),
            TEXT("CrimsonLegion"), TEXT("SovereignAscension"), TEXT("VoidProjectile"), TEXT("BloodProjectile"),
            TEXT("BloodSiphon"), TEXT("SoulRend"), TEXT("VoidBolt"), TEXT("BloodLance") })
        {
            const FString Path = FString::Printf(TEXT("/Game/WarlockStory/Dev/Spellbook/DA_%s.DA_%s"), Name, Name);
            if (auto* Spell = TSoftObjectPtr<UWarlockStorySpellDefinition>(FSoftObjectPath(Path)).LoadSynchronous())
            {
                AvailableSpells.AddUnique(Spell);
            }
        }
    }
    for (const UWarlockStorySpellDefinition* Spell : AvailableSpells)
    {
        PreloadSpellPresentation(*Spell);
    }
    if (GetOwner()->HasAuthority())
    {
        SlotSpells = MoveTemp(Defaults);
    }
}

void UWarlockStorySpellcastingComponent::PreloadSpellPresentation(const UWarlockStorySpellDefinition& Spell)
{
    if (!Spell.bPracticeOnly && !Spell.CatalogueId.IsNone() && AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
    {
        for (bool bImpact : {false, true})
        {
            if (auto* Profile = bImpact ? WarlockStoryNiagaraFx::SchoolSystem(*this, Spell.School, true)
                                        : WarlockStoryNiagaraFx::FlightSystem(*this, Spell.School))
            {
                PreloadedImpacts.AddUnique(Profile);
            }
        }
    }
    if (UNiagaraSystem* System = WarlockStoryNiagaraFx::LoadSpellImpact(*this, Spell.EffectSchool))
    {
        PreloadedImpacts.AddUnique(System);
    }
    if (!Spell.ImpactSystem.IsNone())
    {
        if (UNiagaraSystem* System = WarlockStoryNiagaraFx::Load(*this, *Spell.ImpactSystem.ToString()))
        {
            PreloadedImpacts.AddUnique(System);
        }
    }
}

void UWarlockStorySpellcastingComponent::GrantStagingSpells()
{
    if (FVillageRoute::InVillage(GetWorld())) return;
    if (!GetOwner()->HasAuthority() || !AWarlockStoryCampaignGameMode::IsCampaignStaging(this)
        || AvailableSpells.ContainsByPredicate([](const auto& Spell) { return Spell && !Spell->bEquipmentOnly; }))
    {
        return;
    }
    const auto* Character = Cast<AWarlockStoryCharacter>(GetOwner());
    const auto* State = Character ? Character->GetPlayerState<AWarlockStoryPlayerState>() : nullptr;
    const auto* Entity = State ? State->GetAncientEntity() : nullptr;
    if (!Entity)
    {
        return;
    }
    auto& Starter = SlotSpells[static_cast<int32>(EWarlockStorySpellSlot::LeftHand)];
    for (const auto& Reference : Entity->StagingSpells)
    {
        auto* Spell = Reference.LoadSynchronous();
        if (!CanUseSpell(Spell) || AvailableSpells.Contains(Spell))
        {
            continue;
        }
        AvailableSpells.Add(Spell);
        PreloadSpellPresentation(*Spell);
        if (!Starter)
        {
            Starter = Spell;
        }
    }
    GetOwner()->ForceNetUpdate();
}

bool UWarlockStorySpellcastingComponent::CanReplaceEquipmentSpell() const
{
    return !EquipmentSpell || !SlotSpells.Contains(EquipmentSpell)
        || SlotCooldownEndsAt[SlotSpells.IndexOfByKey(EquipmentSpell)] <= GetServerTime();
}

void UWarlockStorySpellcastingComponent::SetEquipmentSpell(UWarlockStorySpellDefinition* Spell)
{
    if (!GetOwner()->HasAuthority() || EquipmentSpell == Spell)
    {
        return;
    }
    // Preserve practice equipment in saves without granting fixture casts in the dungeon.
    if (AWarlockStoryCampaignGameMode::IsCampaignStaging(this) && FVillageRoute::InDungeon(GetWorld()))
    {
        return;
    }
    auto* Previous = EquipmentSpell.Get();
    const int32 PreviousSlot = Previous ? SlotSpells.IndexOfByKey(Previous) : INDEX_NONE;
    if (PreviousSlot != INDEX_NONE)
    {
        if (HeldProp && HeldSlot == static_cast<EWarlockStorySpellSlot>(PreviousSlot))
        {
            ClearPracticeHold(FVector::ZeroVector);
        }
        SlotSpells[PreviousSlot] = nullptr;
        if (AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
        {
            for (UWarlockStorySpellDefinition* Candidate : AvailableSpells)
            {
                if (Candidate && !Candidate->bEquipmentOnly && CanUseSpell(Candidate))
                {
                    SlotSpells[PreviousSlot] = Candidate;
                    break;
                }
            }
        }
    }
    EquipmentSpell = Spell;
    OnRep_EquipmentSpell(Previous);
    GetOwner()->ForceNetUpdate();
}

void UWarlockStorySpellcastingComponent::OnRep_EquipmentSpell(UWarlockStorySpellDefinition* Previous)
{
    if (Previous)
    {
        AvailableSpells.RemoveSingle(Previous);
    }
    if (EquipmentSpell)
    {
        AvailableSpells.AddUnique(EquipmentSpell);
        PreloadSpellPresentation(*EquipmentSpell);
    }
}

void UWarlockStorySpellcastingComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UWarlockStorySpellcastingComponent, SlotSpells, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UWarlockStorySpellcastingComponent, EquipmentSpell, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UWarlockStorySpellcastingComponent, SlotCooldownEndsAt, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UWarlockStorySpellcastingComponent, HeldProp, COND_OwnerOnly);
    DOREPLIFETIME(UWarlockStorySpellcastingComponent, Empowerment);
    DOREPLIFETIME_CONDITION(UWarlockStorySpellcastingComponent, EmpowermentEndsAt, COND_OwnerOnly);
}

double UWarlockStorySpellcastingComponent::GetServerTime() const
{
    const UWorld* World = GetWorld();
    if (const AGameStateBase* State = World->GetGameState())
    {
        return State->GetServerWorldTimeSeconds();
    }
    return World->GetTimeSeconds();
}

float UWarlockStorySpellcastingComponent::GetPrimaryCooldownRemaining() const
{
    return GetHandCooldownRemaining(EWarlockStorySpellHand::Left);
}

void UWarlockStorySpellcastingComponent::CastPrimary()
{
    CastHand(EWarlockStorySpellHand::Left);
}

void UWarlockStorySpellcastingComponent::CastRightHand()
{
    CastHand(EWarlockStorySpellHand::Right);
}

const UWarlockStorySpellDefinition* UWarlockStorySpellcastingComponent::GetHandSpell(EWarlockStorySpellHand Hand) const
{
    return GetSlotSpell(HandToSlot(Hand));
}

float UWarlockStorySpellcastingComponent::GetHandCooldownRemaining(EWarlockStorySpellHand Hand) const
{
    return GetSlotCooldownRemaining(HandToSlot(Hand));
}

void UWarlockStorySpellcastingComponent::CastHand(EWarlockStorySpellHand Hand)
{
    CastSlot(HandToSlot(Hand));
}

const UWarlockStorySpellDefinition* UWarlockStorySpellcastingComponent::GetSlotSpell(EWarlockStorySpellSlot Slot) const
{
    if (Slot != EWarlockStorySpellSlot::LeftHand && AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
    {
        return nullptr;
    }
    const int32 Index = static_cast<int32>(Slot);
    const auto* Spell = SlotSpells.IsValidIndex(Index) ? SlotSpells[Index].Get() : nullptr;
    return CanUseSpell(Spell) ? Spell : nullptr;
}

bool UWarlockStorySpellcastingComponent::CanUseSpell(const UWarlockStorySpellDefinition* Spell) const
{
    const auto* Character = Cast<AWarlockStoryCharacter>(GetOwner());
    const auto* State = Character ? Character->GetPlayerState<AWarlockStoryPlayerState>() : nullptr;
    return State && State->CanUseSpell(Spell);
}

void UWarlockStorySpellcastingComponent::ResetPracticeCooldowns()
{
    if (GetOwner()->HasAuthority() && AWarlockStoryPlayerController::IsArcanePracticeWorld(this))
    {
        for (double& EndTime : SlotCooldownEndsAt)
        {
            EndTime = 0.0;
        }
    }
}

float UWarlockStorySpellcastingComponent::GetSlotCooldownRemaining(EWarlockStorySpellSlot Slot) const
{
    const int32 Index = static_cast<int32>(Slot);
    if (!GetWorld() || !GetSlotSpell(Slot) || !SlotCooldownEndsAt.IsValidIndex(Index))
    {
        return 0.0f;
    }

    return static_cast<float>(FMath::Max(0.0, SlotCooldownEndsAt[Index] - GetServerTime()));
}

void UWarlockStorySpellcastingComponent::CastSlot(EWarlockStorySpellSlot Slot)
{
    const auto* Character = Cast<AWarlockStoryCharacter>(GetOwner());
    if (!Character || !Character->IsLocallyControlled() || !GetSlotSpell(Slot))
    {
        return;
    }

    const FVector Aim = Character->GetViewRotation().Vector();
    if (Character->HasAuthority())
    {
        TryCastOnAuthority(Slot, Aim);
    }
    else
    {
        ServerCastSlot(Slot, Aim);
    }
}

void UWarlockStorySpellcastingComponent::ServerCastSlot_Implementation(
    EWarlockStorySpellSlot Slot, FVector_NetQuantizeNormal Aim)
{
    TryCastOnAuthority(Slot, Aim);
}

void UWarlockStorySpellcastingComponent::RequestEquipSpell(EWarlockStorySpellSlot Slot, int32 SpellIndex)
{
    const auto* Character = Cast<AWarlockStoryCharacter>(GetOwner());
    if (!Character || !Character->IsLocallyControlled() || !AvailableSpells.IsValidIndex(SpellIndex))
    {
        return;
    }

    if (Character->HasAuthority())
    {
        EquipOnAuthority(Slot, AvailableSpells[SpellIndex]);
    }
    else
    {
        ServerEquipSpell(Slot, AvailableSpells[SpellIndex]);
    }
}

void UWarlockStorySpellcastingComponent::ServerEquipSpell_Implementation(EWarlockStorySpellSlot Slot,
    UWarlockStorySpellDefinition* Spell)
{
    EquipOnAuthority(Slot, Spell);
}

void UWarlockStorySpellcastingComponent::EquipOnAuthority(EWarlockStorySpellSlot Slot, UWarlockStorySpellDefinition* DesiredSpell)
{
    const auto* Character = Cast<AWarlockStoryCharacter>(GetOwner());
    const int32 SlotIndex = static_cast<int32>(Slot);
    if (!Character || !Character->HasAuthority() || !Character->IsPlayerControlled()
        || (Slot != EWarlockStorySpellSlot::LeftHand && AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
        || !SlotSpells.IsValidIndex(SlotIndex) || !DesiredSpell || !AvailableSpells.Contains(DesiredSpell))
    {
        return;
    }

    const double Now = GetServerTime();
    const int32 OtherSlot = SlotSpells.IndexOfByKey(DesiredSpell);
    if (!CanUseSpell(DesiredSpell) || (HeldProp && (SlotIndex == static_cast<int32>(HeldSlot) || OtherSlot == static_cast<int32>(HeldSlot)))
        || OtherSlot == SlotIndex || Now < SlotCooldownEndsAt[SlotIndex]
        || (OtherSlot != INDEX_NONE && Now < SlotCooldownEndsAt[OtherSlot]))
    {
        return;
    }

    CancelChargedCast();
    if (OtherSlot != INDEX_NONE)
    {
        SlotSpells.Swap(SlotIndex, OtherSlot);
    }
    else
    {
        SlotSpells[SlotIndex] = DesiredSpell;
    }
}

void UWarlockStorySpellcastingComponent::CancelChargedCast()
{
    if (IsCharging())
    {
        GetWorld()->GetTimerManager().ClearTimer(ChargeTimer);
    }
}

void UWarlockStorySpellcastingComponent::CompleteCharge()
{
    ChargeTimer.Invalidate();
    auto* Character = Cast<AWarlockStoryCharacter>(GetOwner());
    if (Character && Character->GetResources()->GetHealth() > 0.0f && GetPrimarySpell()
        && GetPrimarySpell()->CatalogueId == TEXT("RaiseTheDead"))
    {
        TryCastOnAuthority(EWarlockStorySpellSlot::LeftHand, Character->GetViewRotation().Vector(), true);
    }
}

void UWarlockStorySpellcastingComponent::TryCastOnAuthority(EWarlockStorySpellSlot Slot, FVector Aim, bool bChargeComplete)
{
    if (FVillageRoute::InVillage(GetWorld())) return;
    auto* Character = Cast<AWarlockStoryCharacter>(GetOwner());
    const UWarlockStorySpellDefinition* Spell = GetSlotSpell(Slot);
    const int32 Index = static_cast<int32>(Slot);
    if (!Character || !Character->HasAuthority() || !Character->IsPlayerControlled()
        || !Spell || !SlotCooldownEndsAt.IsValidIndex(Index))
    {
        return;
    }

    double& CooldownEndsAt = SlotCooldownEndsAt[Index];
    const double Now = GetServerTime();
    const bool bArea = Spell->Targeting == EWarlockStorySpellTargeting::ImpactArea;
    const bool bPhysicsPush = Spell->Targeting == EWarlockStorySpellTargeting::PhysicsPush;
    const bool bGrab = Spell->Targeting == EWarlockStorySpellTargeting::PhysicsGrab;
    const bool bSummon = Spell->Targeting == EWarlockStorySpellTargeting::Summon;
    const bool bCasterArea = Spell->Targeting == EWarlockStorySpellTargeting::CasterArea;
    const bool bSelf = Spell->Targeting == EWarlockStorySpellTargeting::Self;
    if (Aim.ContainsNaN() || !Aim.IsNormalized() || (bGrab && (!FMath::IsFinite(Spell->HoldDistance)
        || Spell->HoldDistance < 100.0f || Spell->HoldDistance > 400.0f
        || !FMath::IsFinite(Spell->ThrowSpeed) || Spell->ThrowSpeed <= 0.0f)))
    {
        return;
    }
    if (bGrab && HeldProp && HeldSlot == Slot)
    {
        if (HeldProp->IsHeldBy(*Character))
        {
            CooldownEndsAt = Now + Spell->CooldownSeconds;
        }
        ClearPracticeHold((Aim + FVector::UpVector * 0.12).GetSafeNormal() * Spell->ThrowSpeed);
        return;
    }
    if (bSummon && Spell->CatalogueId == TEXT("RaiseTheDead") && !bChargeComplete)
    {
        ActiveSummons.RemoveAll([](const auto& Summon) { return !Summon.IsValid(); });
        if (!ActiveSummons.IsEmpty())
        {
            for (auto& Servant : ActiveSummons)
            {
                Servant->Destroy();
            }
            ActiveSummons.Reset();
            return;
        }
        const auto* Resources = Character->GetResources();
        if (!IsCharging() && Now >= CooldownEndsAt && Resources->GetHealth() > 0.0f
            && Resources->GetMana() >= Spell->ManaCost && FMath::IsFinite(Spell->ChargeSeconds) && Spell->ChargeSeconds > 0.0f)
        {
            GetWorld()->GetTimerManager().SetTimer(ChargeTimer, this, &ThisClass::CompleteCharge, Spell->ChargeSeconds, false);
            if (FApp::CanEverRender() && AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
            {
                if (auto* Aura = GetWorld()->SpawnActor<AWarlockStorySpellVisual>())
                {
                    Aura->PlayIntro(Spell->School, Character->GetActorLocation(), Character->GetActorLocation(),
                        FLinearColor::White, false, Character);
                }
            }
        }
        return;
    }
    if ((bGrab && HeldProp) || Now < CooldownEndsAt
        || !FMath::IsFinite(Spell->CooldownSeconds) || Spell->CooldownSeconds <= 0.0f
        || !FMath::IsFinite(Spell->Range) || Spell->Range <= 0.0f
        || (!bPhysicsPush && !bGrab && !bSummon && (!FMath::IsFinite(Spell->Damage) || Spell->Damage < 0.0f))
        || (bPhysicsPush && (!FMath::IsFinite(Spell->PushSpeed) || Spell->PushSpeed <= 0.0f))
        || ((bArea || bCasterArea) && (!FMath::IsFinite(Spell->AreaRadius) || Spell->AreaRadius <= 0.0f)))
    {
        return;
    }

    const FVector Start = Character->GetFirstPersonCamera()->GetComponentLocation();
    if (Spell->Targeting == EWarlockStorySpellTargeting::Projectile)
    {
        if (TryLaunchProjectile(*Character, *Spell, Start, Aim))
        {
            CooldownEndsAt = Now + Spell->CooldownSeconds;
        }
        return;
    }
    if (bCasterArea || bSelf)
    {
        if (bSelf && (Spell->Effect != EWarlockStorySpellEffect::Empower
            || !FMath::IsFinite(Spell->EffectDuration) || Spell->EffectDuration <= 0.0f))
        {
            return;
        }
        if (Character->GetResources()->TrySpendMana(Spell->ManaCost))
        {
            CooldownEndsAt = Now + Spell->CooldownSeconds;
            if (bSelf)
            {
                BeginEmpowerment(*Spell);
            }
            else
            {
                ApplyAreaEffect(*Character, *Spell, Character->GetActorLocation());
            }
            const FVector Center = Character->GetActorLocation() - FVector(0, 0, 45);
            MulticastCastEffect(Center + FVector(0, 0, 20), Center, Spell->TracerColor, true,
                bCasterArea ? Spell->AreaRadius : 0.0f, Spell->EffectSchool, bSelf ? NAME_None : Spell->ImpactSystem);
        }
        return;
    }
    if (bSummon)
    {
        FVector Position;
        if (TrySummon(*Character, *Spell, Aim, Position))
        {
            CooldownEndsAt = Now + Spell->CooldownSeconds;
            if (auto* Campaign = Cast<AWarlockStoryCampaignController>(Character->GetController());
                Campaign && Spell->CatalogueId == TEXT("RaiseTheDead"))
            {
                Campaign->RecordTutorialSummon(Position);
            }
            MulticastCastEffect(Start - FVector(0, 0, 22), Position, Spell->TracerColor, true, 0.0f,
                Spell->EffectSchool, Spell->ImpactSystem);
        }
        return;
    }
    // Look input can change without a movement update. The server still owns the origin and hit result.
    const FVector Direction = Aim.GetSafeNormal();
    const FVector End = Start + Direction * Spell->Range;
    FHitResult Hit;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(WarlockStorySpell), false, Character);
    const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Query);
    if (Spell->Targeting == EWarlockStorySpellTargeting::GravitationalPull)
    {
        if (bHit && TryPull(*Character, *Spell, Hit))
        {
            CooldownEndsAt = Now + Spell->CooldownSeconds;
            MulticastCastEffect(Start - FVector(0, 0, 22), Hit.ImpactPoint, Spell->TracerColor, true,
                0.0f, Spell->EffectSchool, Spell->ImpactSystem);
        }
        return;
    }
    auto* Resources = Character->GetResources();
    auto* Grabbed = bGrab ? Cast<AWarlockStoryArcanePhysicsProp>(Hit.GetActor()) : nullptr;
    if (bGrab && (!Grabbed || !FMath::IsFinite(Spell->ManaCost) || Spell->ManaCost < 0.0f
        || Resources->GetMana() < Spell->ManaCost || !Grabbed->BeginPracticeHold(*Character)))
    {
        return;
    }
    if (!Resources->TrySpendMana(Spell->ManaCost))
    {
        if (Grabbed)
        {
            Grabbed->EndPracticeHold(*Character, FVector::ZeroVector);
        }
        return;
    }

    CooldownEndsAt = Now + Spell->CooldownSeconds;
    if (Grabbed)
    {
        HeldProp = Grabbed;
        HeldSlot = Slot;
        HoldAim = Direction;
        Grabbed->ConfirmPracticeHold(*Character);
        SetComponentTickEnabled(true);
        Character->ForceNetUpdate();
    }
    UE_LOG(LogWarlockStorySpell, Verbose, TEXT("%s cast from %s toward %s hit %s at %s"),
        *Spell->GetName(), *Start.ToCompactString(), *Direction.ToCompactString(), *GetNameSafe(Hit.GetActor()),
        *Hit.ImpactPoint.ToCompactString());
    if (bHit && bPhysicsPush)
    {
        if (auto* Prop = Cast<AWarlockStoryArcanePhysicsProp>(Hit.GetActor()))
        {
            const FVector PushDirection = (Direction.GetSafeNormal2D() + FVector::UpVector * 0.5).GetSafeNormal();
            Prop->ApplyPracticePush(PushDirection * Spell->PushSpeed);
        }
    }
    else if (bHit && bArea)
    {
        const FVector Origin = Hit.ImpactPoint + Hit.ImpactNormal * 2.0;
        if (Spell->Effect != EWarlockStorySpellEffect::Damage || Spell->School != EWarlockStoryMagicSchool::Fixture)
        {
            ApplyAreaEffect(*Character, *Spell, Origin);
        }
        else
        {
            TArray<AActor*> ProtectedPlayers;
            for (TActorIterator<AWarlockStoryCharacter> It(GetWorld()); It; ++It)
            {
                ProtectedPlayers.Add(*It);
            }

            // Start just clear of the hit surface so the occlusion traces can leave it.
            UGameplayStatics::ApplyRadialDamage(this, Spell->Damage, Origin, Spell->AreaRadius,
                Spell->DamageType, ProtectedPlayers, Character, Character->GetController(), true, ECC_Visibility);
        }
    }
    else if (AActor* Target = Hit.GetActor(); bHit && !bGrab && IsValid(Target) && !Target->IsA<AWarlockStoryCharacter>())
    {
        ApplySpellEffect(*Character, *Spell, Target, Start, &Hit);
    }

    const double HandOffset = Slot == EWarlockStorySpellSlot::LeftHand ? -22.0
        : Slot == EWarlockStorySpellSlot::RightHand ? 22.0 : 0.0;
    const FVector Side = FRotationMatrix(Direction.Rotation()).GetUnitAxis(EAxis::Y);
    const FVector VisualStart = Start + Side * HandOffset - FVector(0.0, 0.0, 18.0);
    MulticastCastEffect(VisualStart, bHit ? Hit.ImpactPoint : End, Spell->TracerColor, bHit,
        bArea && bHit ? Spell->AreaRadius : 0.0f, Spell->EffectSchool, Spell->ImpactSystem);
}

bool UWarlockStorySpellcastingComponent::TryLaunchProjectile(AWarlockStoryCharacter& Caster,
    const UWarlockStorySpellDefinition& Spell, const FVector& Start, const FVector& Direction)
{
    auto* Resources = Caster.GetResources();
    if (!FMath::IsFinite(Spell.ProjectileSpeed) || Spell.ProjectileSpeed <= 0.0f
        || !FMath::IsFinite(Spell.ProjectileRadius) || Spell.ProjectileRadius <= 0.0f
        || !FMath::IsFinite(Spell.ManaCost) || Spell.ManaCost < 0.0f
        || Resources->GetHealth() <= 0.0f || Resources->GetMana() < Spell.ManaCost)
    {
        return false;
    }

    FActorSpawnParameters Parameters;
    Parameters.Owner = &Caster;
    Parameters.Instigator = &Caster;
    Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Projectile = GetWorld()->SpawnActor<AWarlockStorySpellProjectile>(Start, Direction.Rotation(), Parameters);
    if (!Projectile)
    {
        return false;
    }
    if (!Resources->TrySpendMana(Spell.ManaCost))
    {
        Projectile->Destroy();
        return false;
    }
    Projectile->Launch(Spell);
    return true;
}

void UWarlockStorySpellcastingComponent::MulticastProjectileImpact_Implementation(FVector_NetQuantize Position,
    FVector_NetQuantizeNormal Direction, EWarlockStoryMagicSchool EffectSchool)
{
    if (GetNetMode() != NM_DedicatedServer && FApp::CanEverRender())
    {
        const bool bCampaign = AWarlockStoryCampaignGameMode::IsCampaignStaging(this);
        if (!bCampaign || !WarlockStoryNiagaraFx::SchoolSystem(*this, EffectSchool, true))
        {
            WarlockStoryNiagaraFx::PlaySpellImpact(*this, EffectSchool, Position, Direction, 0.0f);
        }
        if (bCampaign)
        {
            if (auto* Burst = GetWorld()->SpawnActor<AWarlockStorySpellVisual>())
            {
                Burst->PlayIntro(EffectSchool, FVector(Position) - FVector(Direction) * 40.0, Position,
                    FLinearColor::White, false);
            }
        }
    }
}

void UWarlockStorySpellcastingComponent::MulticastCastEffect_Implementation(
    FVector_NetQuantize Start, FVector_NetQuantize End, FColor Color, bool bHit, float AreaRadius,
    EWarlockStoryMagicSchool EffectSchool, FName ImpactSystem)
{
    UWorld* World = GetWorld();
    if (World && World->GetNetMode() != NM_DedicatedServer && FApp::CanEverRender())
    {
        if (FVillageRoute::InDungeon(World) && GetOwner()) TarnHands::CastGesture(*GetOwner());
        if (auto* Effect = World->SpawnActor<AWarlockStorySpellVisual>())
        {
            const auto* Equipped = GetPrimarySpell();
            if (AWarlockStoryCampaignGameMode::IsCampaignStaging(this) && Equipped && !Equipped->CatalogueId.IsNone())
            {
                FLinearColor Accent(Color);
                if (EffectSchool == EWarlockStoryMagicSchool::Soul)
                {
                    const auto* Caster = Cast<AWarlockStoryCharacter>(GetOwner());
                    const auto* State = Caster ? Caster->GetPlayerState<AWarlockStoryPlayerState>() : nullptr;
                    const auto* Entity = State ? State->GetAncientEntity() : nullptr;
                    Accent = Entity && Entity->EntityId == TEXT("UnboundVoid") ? FLinearColor(0.45f, 0.16f, 0.94f)
                        : Entity && Entity->EntityId == TEXT("CrimsonSovereign") ? FLinearColor(0.95f, 0.22f, 0.08f)
                        : FLinearColor(0.65f, 0.05f, 0.09f);
                }
                Effect->PlayIntro(EffectSchool, Start, End, Accent, bHit);
                return;
            }
            Effect->Play(Start, End, Color, bHit, AreaRadius, EffectSchool, ImpactSystem);
        }
    }
}
