#include "WarlockStorySpellcastingComponent.h"

#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "TimerManager.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryNiagaraFx.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryTargetDummy.h"
#include "WarlockStoryTestEnemy.h"

void UWarlockStorySpellcastingComponent::ApplySpellEffect(AWarlockStoryCharacter& Caster,
    const UWarlockStorySpellDefinition& Spell, AActor* Target, const FVector& Origin, const FHitResult* PointHit)
{
    auto* Enemy = Cast<AWarlockStoryTestEnemy>(Target);
    const bool bEnemyAlive = Enemy && Enemy->GetHealth() > 0.0f;
    if (bEnemyAlive)
    {
        switch (Spell.Effect)
        {
        case EWarlockStorySpellEffect::RiftPull:
        {
            const FVector Pull = (Origin - Enemy->GetActorLocation()).GetSafeNormal2D();
            Enemy->LaunchCharacter(Pull * Spell.EffectStrength, true, false);
            break;
        }
        case EWarlockStorySpellEffect::Nullify:
            Enemy->ApplyMagicSuppression(Spell.EffectDuration);
            break;
        case EWarlockStorySpellEffect::Root:
            Enemy->ApplyRoot(Spell.EffectDuration);
            break;
        default:
            break;
        }
    }
    if (!Target || Spell.Damage <= 0.0f)
    {
        return;
    }
    const auto* State = Caster.GetPlayerState<AWarlockStoryPlayerState>();
    float BaseDamage = Spell.Damage;
    if (State && Spell.School != EWarlockStoryMagicSchool::Fixture)
    {
        BaseDamage *= State->GetCorruptionSpellDamageMultiplier();
    }
    if (Empowerment && GetEmpowermentRemaining() > 0.0f && CanUseSpell(Empowerment)
        && Empowerment->School == Spell.School)
    {
        BaseDamage *= FMath::Max(1.0f, Empowerment->EffectStrength);
    }
    const float Applied = PointHit
        ? UGameplayStatics::ApplyPointDamage(Target, BaseDamage,
            (PointHit->ImpactPoint - Origin).GetSafeNormal(), *PointHit, Caster.GetController(), &Caster, Spell.DamageType)
        : UGameplayStatics::ApplyDamage(Target, BaseDamage, Caster.GetController(), &Caster, Spell.DamageType);
    const auto* Entity = State ? State->GetActiveEntity() : nullptr;
    float HealthFraction = Spell.HealthFromDamage;
    if (Entity && Entity->PassiveId == TEXT("ForbiddenVitality") && Spell.School == EWarlockStoryMagicSchool::Blood)
    {
        HealthFraction += Entity->BloodHealthFromDamage;
    }
    if (Applied > 0.0f)
    {
        Caster.GetResources()->RestoreHealth(Applied * HealthFraction);
        Caster.GetResources()->RestoreMana(Applied * Spell.ManaFromDamage);
        if (bEnemyAlive && IsValid(Enemy) && Enemy->GetHealth() <= 0.0f && Entity && Entity->PassiveId == TEXT("VoidHunger"))
        {
            Caster.GetResources()->RestoreMana(Entity->ManaOnEnemyDefeat);
        }
    }
}

void UWarlockStorySpellcastingComponent::ApplyAreaEffect(AWarlockStoryCharacter& Caster,
    const UWarlockStorySpellDefinition& Spell, const FVector& Origin)
{
    TArray<FOverlapResult> Hits;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ArcanePracticeArea), false, &Caster);
    GetWorld()->OverlapMultiByObjectType(Hits, Origin, FQuat::Identity,
        FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllDynamicObjects),
        FCollisionShape::MakeSphere(Spell.AreaRadius), Query);
    TSet<AActor*> Processed;
    for (const FOverlapResult& Overlap : Hits)
    {
        AActor* Target = Overlap.GetActor();
        if (!IsValid(Target) || Processed.Contains(Target)
            || (!Target->IsA<AWarlockStoryTestEnemy>() && !Target->IsA<AWarlockStoryTargetDummy>()))
        {
            continue;
        }
        Processed.Add(Target);
        FHitResult Block;
        if (!GetWorld()->LineTraceSingleByChannel(Block, Origin, Target->GetActorLocation(), ECC_Visibility, Query)
            || Block.GetActor() == Target)
        {
            ApplySpellEffect(Caster, Spell, Target, Origin);
        }
    }
}

void UWarlockStorySpellcastingComponent::BeginEmpowerment(const UWarlockStorySpellDefinition& Spell)
{
    Empowerment = &Spell;
    EmpowermentEndsAt = GetServerTime() + Spell.EffectDuration;
    GetWorld()->GetTimerManager().SetTimer(EmpowermentTimer, this, &UWarlockStorySpellcastingComponent::ClearEmpowerment,
        Spell.EffectDuration, false);
    OnRep_Empowerment();
    GetOwner()->ForceNetUpdate();
}

void UWarlockStorySpellcastingComponent::ClearEmpowerment()
{
    Empowerment = nullptr;
    EmpowermentEndsAt = 0.0;
    OnRep_Empowerment();
}

void UWarlockStorySpellcastingComponent::OnRep_Empowerment()
{
    if (IsValid(EmpowermentEffect))
    {
        EmpowermentEffect->DestroyComponent();
        EmpowermentEffect = nullptr;
    }
    if (Empowerment && !Empowerment->ImpactSystem.IsNone())
    {
        EmpowermentEffect = WarlockStoryNiagaraFx::Play(*this, *Empowerment->ImpactSystem.ToString(),
            FVector::ZeroVector, FRotator::ZeroRotator, 1.25f, GetOwner()->GetRootComponent());
    }
}

float UWarlockStorySpellcastingComponent::GetEmpowermentRemaining() const
{
    return Empowerment && CanUseSpell(Empowerment) ? FMath::Max(0.0, EmpowermentEndsAt - GetServerTime()) : 0.0f;
}
