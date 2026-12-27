#include "WarlockStorySpellcastingComponent.h"

#include "Components/CapsuleComponent.h"
#include "NavigationSystem.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryUndeadMinion.h"

DEFINE_LOG_CATEGORY_STATIC(LogPracticeSummon, Log, All);

bool UWarlockStorySpellcastingComponent::TrySummon(AWarlockStoryCharacter& Caster,
    const UWarlockStorySpellDefinition& Spell, const FVector& Aim, FVector& SpawnPosition)
{
    auto* Resources = Caster.GetResources();
    ActiveSummons.RemoveAll([](const auto& Summon) { return !Summon.IsValid(); });
    if (!Caster.HasAuthority()
        || (!AWarlockStoryPlayerController::IsArcanePracticeWorld(&Caster) && !AWarlockStoryCampaignGameMode::IsCampaignStaging(&Caster))
        || !ActiveSummons.IsEmpty() || !Spell.SummonClass || !FMath::IsFinite(Spell.SummonLifetime)
        || Spell.SummonLifetime < 0.0f || (Spell.SummonLifetime == 0.0f && Spell.CatalogueId != TEXT("RaiseTheDead"))
        || !FMath::IsFinite(Spell.ManaCost) || Spell.ManaCost < 0.0f
        || Resources->GetHealth() <= 0.0f || Resources->GetMana() < Spell.ManaCost)
    {
        UE_LOG(LogPracticeSummon, Verbose, TEXT("%s rejected summon request: class=%s active=%d."),
            *Spell.GetName(), *GetNameSafe(Spell.SummonClass.Get()), ActiveSummons.Num());
        return false;
    }

    const auto* Navigation = UNavigationSystemV1::GetCurrent(GetWorld());
    if (!Navigation)
    {
        return false;
    }
    const auto* MinionCDO = Spell.SummonClass->GetDefaultObject<AWarlockStoryUndeadMinion>();
    const FVector Facing = Aim.GetSafeNormal2D(SMALL_NUMBER, Caster.GetActorForwardVector());
    const int32 Count = FMath::Clamp(Spell.SummonCount, 1, 5);
    const FVector Origin = Caster.GetActorLocation();
    const float Height = MinionCDO->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.0f;
    FActorSpawnParameters Parameters;
    Parameters.Instigator = &Caster;
    Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(PracticeSummonPlacement), false, &Caster);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const float Angle = Count == 1 ? 0.0f : (Index - (Count - 1) * 0.5f) * 34.0f;
        const FVector Desired = Origin + Facing.RotateAngleAxis(Angle, FVector::UpVector) * FMath::Min(Spell.Range, 195.0f);
        FNavLocation Ground;
        if (!Navigation->ProjectPointToNavigation(Desired, Ground, FVector(90, 90, 180)))
        {
            UE_LOG(LogPracticeSummon, Verbose, TEXT("No navigation at %s."), *Desired.ToCompactString());
            continue;
        }
        const FVector Location = Ground.Location + FVector(0, 0, Height);
        FHitResult Obstruction;
        if (GetWorld()->LineTraceSingleByChannel(Obstruction, Origin, Location, ECC_Visibility, Query))
        {
            UE_LOG(LogPracticeSummon, Verbose, TEXT("Summon placement at %s blocked by %s."),
                *Location.ToCompactString(), *GetNameSafe(Obstruction.GetActor()));
            continue;
        }
        if (auto* Minion = GetWorld()->SpawnActor<AWarlockStoryUndeadMinion>(Spell.SummonClass, Location, Facing.Rotation(), Parameters))
        {
            Minion->InitializeSummon(Caster, Spell);
            if (ActiveSummons.IsEmpty())
            {
                SpawnPosition = Minion->GetActorLocation();
            }
            ActiveSummons.Add(Minion);
        }
    }

    if (ActiveSummons.IsEmpty())
    {
        UE_LOG(LogPracticeSummon, Verbose, TEXT("%s found no clear summon location near %s."),
            *Spell.GetName(), *Origin.ToCompactString());
        return false;
    }
    if (!Resources->TrySpendMana(Spell.ManaCost))
    {
        for (auto& Summon : ActiveSummons)
        {
            if (Summon.IsValid())
            {
                Summon->Destroy();
            }
        }
        ActiveSummons.Reset();
        return false;
    }
    UE_LOG(LogPracticeSummon, Verbose, TEXT("Spawned %d servant(s) for %s at %s."), ActiveSummons.Num(),
        *GetNameSafe(&Caster), *SpawnPosition.ToCompactString());
    return true;
}
