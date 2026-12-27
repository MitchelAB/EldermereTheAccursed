#include "WarlockStorySpellProjectile.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStorySpellVisual.h"
#include "WarlockStoryTargetDummy.h"
#include "WarlockStoryTestEnemy.h"

AWarlockStorySpellProjectile::AWarlockStorySpellProjectile()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    bReplicates = true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(30.0f);

    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("ProjectileRoot")));
    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileBody"));
    Body->SetupAttachment(GetRootComponent());
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetGenerateOverlapEvents(false);
    Body->SetCanEverAffectNavigation(false);
    Body->SetCastShadow(false);
    Body->SetVisibility(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Body->SetStaticMesh(Mesh.Object);
}

void AWarlockStorySpellProjectile::Launch(const UWarlockStorySpellDefinition& Definition)
{
    check(HasAuthority());
    Spell = &Definition;
    RangeRemaining = Spell->Range;
    RefreshAppearance();
    if (!Definition.bPracticeOnly && GetNetMode() == NM_Standalone && FApp::CanEverRender())
    {
        if (auto* Wake = GetWorld()->SpawnActor<AWarlockStorySpellVisual>())
        {
            Wake->PlayIntro(Definition.School, GetActorLocation(), GetActorLocation() + GetActorForwardVector(),
                FLinearColor(Definition.TracerColor), false, this);
            if (Wake->HasFlightLayer()) Body->SetVisibility(false);
        }
    }
    SetActorTickEnabled(true);
}

void AWarlockStorySpellProjectile::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* Caster = GetInstigator<AWarlockStoryCharacter>();
    auto* Casting = Caster ? Caster->GetSpellcasting() : nullptr;
    if (!HasAuthority() || !Casting || !Caster->GetController() || !Spell || !Casting->CanUseSpell(Spell.Get()))
    {
        Destroy();
        return;
    }

    const FVector Start = GetActorLocation();
    const FVector Direction = GetActorForwardVector();
    const double Travel = FMath::Min(Spell->ProjectileSpeed * static_cast<double>(DeltaSeconds), RangeRemaining);
    const FVector End = Start + Direction * Travel;
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(WarlockStoryProjectile), false, this);
    Query.AddIgnoredActor(Caster);
    if (GetWorld()->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Visibility,
        FCollisionShape::MakeSphere(Spell->ProjectileRadius), Query))
    {
        SetActorTickEnabled(false);
        SetActorLocation(Hit.Location);
        if (AActor* Target = Hit.GetActor(); IsValid(Target)
            && (Target->IsA<AWarlockStoryTargetDummy>() || Target->IsA<AWarlockStoryTestEnemy>()))
        {
            Casting->ApplySpellEffect(*Caster, *Spell, Target, Start, &Hit);
        }
        Casting->MulticastProjectileImpact(Hit.ImpactPoint, Direction, Spell->EffectSchool);
        Destroy();
        return;
    }

    SetActorLocation(End);
    RangeRemaining -= Travel;
    if (RangeRemaining <= 0.0)
    {
        Destroy();
    }
}

void AWarlockStorySpellProjectile::RefreshAppearance()
{
    if (!Spell || GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender())
    {
        return;
    }
    if (UStaticMesh* Model = Spell->ProjectileMesh.LoadSynchronous())
    {
        Body->SetStaticMesh(Model);
        Body->SetVisibility(true);
        return;
    }
    static const TSoftObjectPtr<UMaterialInterface> MaterialAsset(
        FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/Effects/M_FixtureSpellEffect.M_FixtureSpellEffect")));
    if (auto* Material = MaterialAsset.LoadSynchronous())
    {
        auto* Instance = Body->CreateDynamicMaterialInstance(0, Material);
        Instance->SetVectorParameterValue(TEXT("EffectColor"), FLinearColor(Spell->TracerColor) * 1.6f);
        Instance->SetScalarParameterValue(TEXT("Opacity"), 0.9f);
        Body->SetRelativeScale3D(FVector(0.34, 0.11, 0.11));
        Body->SetVisibility(true);
    }
}

void AWarlockStorySpellProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AWarlockStorySpellProjectile, Spell);
}
