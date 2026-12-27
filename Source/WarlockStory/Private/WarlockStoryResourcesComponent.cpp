#include "WarlockStoryResourcesComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace
{
    constexpr float CombatManaUpdateInterval = 0.25f;
}

UWarlockStoryResourcesComponent::UWarlockStoryResourcesComponent()
{
    SetIsReplicatedByDefault(true);
}

void UWarlockStoryResourcesComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME_CONDITION(UWarlockStoryResourcesComponent, Health, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UWarlockStoryResourcesComponent, Mana, COND_OwnerOnly);
}

void UWarlockStoryResourcesComponent::BeginPlay()
{
    Super::BeginPlay();

    if (GetOwner()->HasAuthority())
    {
        Health = MaxHealth;
        Mana = MaxMana;
    }
}

void UWarlockStoryResourcesComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    ResetCombatManaRecovery();
    Super::EndPlay(EndPlayReason);
}

float UWarlockStoryResourcesComponent::RemoveHealth(float Amount)
{
    if (GetOwner()->HasAuthority() && FMath::IsFinite(Amount) && Amount > 0.0f)
    {
        const float Applied = FMath::Min(Health, Amount);
        Health -= Applied;
        if (Health <= 0.0f)
        {
            ResetCombatManaRecovery();
            if (Applied > 0.0f)
            {
                OnHealthDepleted.Broadcast();
            }
        }
        return Applied;
    }

    return 0.0f;
}

void UWarlockStoryResourcesComponent::RestoreHealth(float Amount)
{
    if (GetOwner()->HasAuthority() && FMath::IsFinite(Amount) && Amount > 0.0f)
    {
        Health = FMath::Min(Health + Amount, MaxHealth);
    }
}

bool UWarlockStoryResourcesComponent::TrySpendMana(float Amount)
{
    if (GetOwner()->HasAuthority() && FMath::IsFinite(Amount) && Amount >= 0.0f && Amount <= Mana)
    {
        Mana -= Amount;
        if (Amount > 0.0f)
        {
            ManaStartsAt = GetWorld()->GetTimeSeconds() + ManaRecoveryDelay;
        }
        return true;
    }

    return false;
}

void UWarlockStoryResourcesComponent::RestoreMana(float Amount)
{
    if (GetOwner()->HasAuthority() && FMath::IsFinite(Amount) && Amount > 0.0f)
    {
        Mana = FMath::Min(Mana + Amount, MaxMana);
    }
}

void UWarlockStoryResourcesComponent::NotifyCombatActivity()
{
    if (!GetOwner()->HasAuthority() || Health <= 0.0f || CombatManaPerSecond <= 0.0f)
    {
        return;
    }

    const double Now = GetWorld()->GetTimeSeconds();
    auto& Timers = GetWorld()->GetTimerManager();
    if (Now >= CombatEndsAt)
    {
        LastManaUpdate = Now;
    }
    if (!Timers.IsTimerActive(CombatManaTimer))
    {
        Timers.SetTimer(CombatManaTimer, this, &UWarlockStoryResourcesComponent::RegenerateCombatMana,
            CombatManaUpdateInterval, true);
    }
    CombatEndsAt = Now + CombatSecondsAfterHit;
}

void UWarlockStoryResourcesComponent::ResetCombatManaRecovery()
{
    if (GetOwner()->HasAuthority())
    {
        GetWorld()->GetTimerManager().ClearTimer(CombatManaTimer);
        ManaStartsAt = 0.0;
        CombatEndsAt = 0.0;
        LastManaUpdate = 0.0;
    }
}

void UWarlockStoryResourcesComponent::RegenerateCombatMana()
{
    const double Now = GetWorld()->GetTimeSeconds();
    const double RecoverySeconds = FMath::Min(Now, CombatEndsAt) - FMath::Max(LastManaUpdate, ManaStartsAt);
    LastManaUpdate = Now;
    if (Health > 0.0f && RecoverySeconds > 0.0)
    {
        RestoreMana(CombatManaPerSecond * RecoverySeconds);
    }
    if (Health <= 0.0f || Now >= CombatEndsAt)
    {
        GetWorld()->GetTimerManager().ClearTimer(CombatManaTimer);
    }
}
