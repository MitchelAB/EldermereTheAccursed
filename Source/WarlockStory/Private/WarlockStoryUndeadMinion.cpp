#include "WarlockStoryUndeadMinion.h"
#include "VillageRoute.h"
#include "HighlandServant.h"
#include "Engine/TargetPoint.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStorySpellDefinition.h"
#include "WarlockStoryTestEnemy.h"

AWarlockStoryUndeadMinion::AWarlockStoryUndeadMinion()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.15f;
    AutoPossessAI = EAutoPossessAI::Spawned;
    AIControllerClass = AAIController::StaticClass();
    bUseControllerRotationYaw = false;
    bReplicates = true;
    SetReplicateMovement(true);
    GetCapsuleComponent()->InitCapsuleSize(28.0f, 72.0f);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0, 480.0, 0.0);
    GetCharacterMovement()->MaxWalkSpeed = 465.0f;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    const auto AddBone = [this](const TCHAR* Name, FVector Offset, FVector Scale)
    {
        auto* Bone = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Bone->SetupAttachment(GetRootComponent());
        Bone->SetStaticMesh(Sphere.Object);
        Bone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Bone->SetCanEverAffectNavigation(false);
        Bone->SetRelativeLocation(Offset);
        Bone->SetRelativeScale3D(Scale);
    };
    AddBone(TEXT("Skull"), FVector(0, 0, 52), FVector(0.27, 0.24, 0.30));
    AddBone(TEXT("Ribcage"), FVector(0, 0, 14), FVector(0.19, 0.33, 0.42));
    AddBone(TEXT("Spine"), FVector(-4, 0, -5), FVector(0.11, 0.11, 0.78));
    AddBone(TEXT("ArmLeft"), FVector(1, -23, 5), FVector(0.09, 0.10, 0.45));
    AddBone(TEXT("ArmRight"), FVector(1, 23, 5), FVector(0.09, 0.10, 0.45));
    AddBone(TEXT("LegLeft"), FVector(0, -10, -43), FVector(0.12, 0.11, 0.54));
    AddBone(TEXT("LegRight"), FVector(0, 10, -43), FVector(0.12, 0.11, 0.54));

    AuthoredBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AuthoredBody"));
    AuthoredBody->SetupAttachment(GetRootComponent());
    AuthoredBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    AuthoredBody->SetCanEverAffectNavigation(false);
    AuthoredBody->SetRelativeLocation(FVector(0, 0, -72));

    Sign = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SummonSign"));
    Sign->SetupAttachment(GetRootComponent());
    Sign->SetRelativeLocation(FVector(0, 0, 88));
    Sign->SetHorizontalAlignment(EHTA_Center);
    Sign->SetWorldSize(16.0f);
    Sign->SetTextRenderColor(FColor(147, 222, 178));
    Sign->SetText(NSLOCTEXT("ArcaneSummon", "Minion", "Undead minion"));
}

void AWarlockStoryUndeadMinion::BeginPlay()
{
    Super::BeginPlay();
    SetActorTickEnabled(HasAuthority());
    RefreshAppearance();
}

void AWarlockStoryUndeadMinion::InitializeSummon(AWarlockStoryCharacter& Caster, const UWarlockStorySpellDefinition& Spell)
{
    Summoner = &Caster;
    SummoningSpell = &Spell;
    bBloodAppearance = Spell.bBloodConstruct;
    if (GetWorld()->GetMapName()==TEXT("L_FirstPassage"))
    {
        // Allow the owner and servant to pass in the narrow bridge and gate openings.
        GetCapsuleComponent()->IgnoreActorWhenMoving(&Caster,true);
        Caster.GetCapsuleComponent()->IgnoreActorWhenMoving(this,true);
        SetActorTickInterval(0.f);
    }
    RefreshAppearance();
    MaxHealth = BaseHealth;
    if (const auto* State = Caster.GetPlayerState<AWarlockStoryPlayerState>())
    {
        if (const auto* Entity = State->GetActiveEntity(); !bBloodAppearance && Entity && Entity->PassiveId == TEXT("DeathsServant"))
        {
            MaxHealth *= FMath::Max(1.0f, Entity->UndeadHealthMultiplier);
            AttackDamageMultiplier = FMath::Max(1.0f, Entity->UndeadDamageMultiplier);
        }
    }
    if (Spell.CatalogueId == TEXT("RaiseTheDead"))
    {
        // Only authored remains qualify. Arbitrary dead actors may be quest protected.
        for (const auto* Marker : TActorRange<ATargetPoint>(GetWorld()))
        {
            if (Marker->ActorHasTag(TEXT("CampaignTutorialRemains"))
                && FVector::DistSquared2D(Marker->GetActorLocation(), GetActorLocation()) <= FMath::Square(145.0))
            {
                MaxHealth *= 1.25f;
                AttackDamageMultiplier *= 1.25f;
                break;
            }
        }
    }
    Health = MaxHealth;
    RefreshHealthLabel();
    SetLifeSpan(Spell.SummonLifetime);
}

void AWarlockStoryUndeadMinion::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AWarlockStoryUndeadMinion, Summoner);
    DOREPLIFETIME(AWarlockStoryUndeadMinion, Health);
    DOREPLIFETIME(AWarlockStoryUndeadMinion, MaxHealth);
    DOREPLIFETIME(AWarlockStoryUndeadMinion, bBloodAppearance);
}

void AWarlockStoryUndeadMinion::RefreshAppearance()
{
    const TCHAR* Path = bBloodAppearance
        ? TEXT("/Game/WarlockStory/Dev/ArcaneKit/SM_ArcaneBloodConstruct.SM_ArcaneBloodConstruct")
        : TEXT("/Game/WarlockStory/Dev/ArcaneKit/SM_ArcaneUndeadServant.SM_ArcaneUndeadServant");
    const bool bCrypt = !bBloodAppearance && GetWorld() && FVillageRoute::InDungeon(GetWorld());
    if (bCrypt && Summoner && GetNetMode()==NM_Standalone && FApp::CanEverRender() &&
        HighlandServant::BindDungeonBody(*this))
    {
        AuthoredBody->SetVisibility(false);
        Sign->SetVisibility(false);
        return;
    }
    const TCHAR* GravePath = TEXT("/Game/WarlockStory/Dev/Dungeon/Studies/SM_GraveServant.SM_GraveServant");
    auto* Model = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(bCrypt ? GravePath : Path)).LoadSynchronous();
    if (!Model && bCrypt) Model = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Path)).LoadSynchronous();
    Sign->SetVisibility(!bCrypt);
    if (Model)
    {
        AuthoredBody->SetStaticMesh(Model);
        if (bCrypt && Model->GetBounds().BoxExtent.Z > 0.01)
        {
            const auto Bounds = Model->GetBounds();
            const double Scale = 82.0 / Bounds.BoxExtent.Z;
            AuthoredBody->SetRelativeScale3D(FVector(Scale));
            AuthoredBody->SetRelativeLocation(FVector(0, 0, -72 + Scale * (Bounds.BoxExtent.Z - Bounds.Origin.Z)));
        }
        TInlineComponentArray<UStaticMeshComponent*> Meshes(this);
        for (UStaticMeshComponent* MeshComponent : Meshes)
        {
            MeshComponent->SetVisibility(MeshComponent == AuthoredBody);
        }
    }
    RefreshHealthLabel();
}

void AWarlockStoryUndeadMinion::RefreshHealthLabel()
{
    Sign->SetText(FText::Format(NSLOCTEXT("ArcaneSummon", "MinionHealth", "{0}\n{1}/{2} HP"),
        bBloodAppearance ? NSLOCTEXT("ArcaneSummon", "Construct", "Blood construct")
            : NSLOCTEXT("ArcaneSummon", "Minion", "Undead minion"),
        FMath::RoundToInt(Health), FMath::RoundToInt(MaxHealth)));
}

float AWarlockStoryUndeadMinion::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    if (!HasAuthority() || Health <= 0.0f || !IsValid(DamageCauser) || !DamageCauser->IsA<AWarlockStoryTestEnemy>()
        || !FMath::IsFinite(DamageAmount) || DamageAmount <= 0.0f)
    {
        return 0.0f;
    }
    const float Applied = FMath::Clamp(Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser), 0.0f, Health);
    Health -= Applied;
    RefreshHealthLabel();
    if (Health <= 0.0f)
    {
        Destroy();
    }
    return Applied;
}

AWarlockStoryTestEnemy* AWarlockStoryUndeadMinion::FindEnemy(const FVector& CasterPosition) const
{
    AWarlockStoryTestEnemy* Closest = nullptr;
    double Best = FMath::Square(DetectionRange);
    for (TActorIterator<AWarlockStoryTestEnemy> It(GetWorld()); It; ++It)
    {
        const double Distance = FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation());
        if (It->GetHealth() > 0.0f && Distance < Best
            && FVector::DistSquared2D(CasterPosition, It->GetActorLocation()) < FMath::Square(OwnerLeash))
        {
            if (GetWorld()->GetMapName()==TEXT("L_FirstPassage"))
            {
                FHitResult Block;
                FCollisionQueryParams Sight(SCENE_QUERY_STAT(PassageServantSight),false,this);
                Sight.AddIgnoredActor(Summoner.Get());
                if (GetWorld()->LineTraceSingleByChannel(Block,GetActorLocation(),It->GetActorLocation(),
                    ECC_Visibility,Sight) && Block.GetActor()!=*It) continue;
            }
            Best = Distance;
            Closest = *It;
        }
    }
    return Closest;
}

void AWarlockStoryUndeadMinion::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* Caster = Summoner.Get();
    if (!IsValid(Caster) || !Caster->IsPlayerControlled() || Caster->GetResources()->GetHealth() <= 0.0f
        || !Caster->GetSpellcasting()->CanUseSpell(SummoningSpell))
    {
        Destroy();
        return;
    }

    auto* AI = Cast<AAIController>(GetController());
    if (!AI)
    {
        return;
    }

    const FVector Position = GetActorLocation();
    const FVector CasterPosition = Caster->GetActorLocation();
    const double OwnerDistance = FVector::Dist2D(Position, CasterPosition);
    const bool bPassage=GetWorld()->GetMapName()==TEXT("L_FirstPassage");
    if (bPassage && (Trail.IsEmpty() || FVector::DistSquared2D(Trail.Last(),CasterPosition)>FMath::Square(50.)))
    {
        Trail.Add(CasterPosition);
        if (Trail.Num()>64) Trail.RemoveAt(0);
    }
    auto* Enemy = OwnerDistance < OwnerLeash ? FindEnemy(CasterPosition) : nullptr;
    // Approach across the player's sightline instead of parking in the reticle.
    // Keep the original attack distance and line-of-sight tests.
    FVector Flank=FVector::ZeroVector;
    if (bPassage && Enemy)
    {
        const FVector Target=Enemy->GetActorLocation();
        const FVector Forward=(Target-CasterPosition).GetSafeNormal2D();
        const FVector Side=FVector::CrossProduct(FVector::UpVector,Forward);
        const double ApproachSide=FVector::DotProduct(Position-Target,Side)<0. ? -1. : 1.;
        const FVector Candidate=Target-Forward*44.+Side*(ApproachSide*78.);
        FCollisionQueryParams Clear(SCENE_QUERY_STAT(PassageFlank),false,this);
        Clear.AddIgnoredActor(Caster);
        Clear.AddIgnoredActor(Enemy);
        if (!GetWorld()->SweepTestByChannel(Position,Candidate,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeSphere(29.f),Clear)) Flank=Candidate-Position;
    }
    if (Enemy && FVector::DistSquared(Position, Enemy->GetActorLocation()) <= FMath::Square(AttackRange))
    {
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(UndeadFixtureAttack), false, this);
        if (bPassage) Query.AddIgnoredActor(Caster);
        if (!GetWorld()->LineTraceSingleByChannel(Hit, Position, Enemy->GetActorLocation(), ECC_Visibility, Query)
            || Hit.GetActor() == Enemy)
        {
            if (AI->GetMoveStatus() != EPathFollowingStatus::Idle)
            {
                AI->StopMovement();
            }
            if (Flank.Size2D()>24.) AddMovementInput(Flank.GetSafeNormal2D(),.45f);
            SetActorRotation((Enemy->GetActorLocation() - Position).GetSafeNormal2D().Rotation());
            const double Now = GetWorld()->GetTimeSeconds();
            if (Now >= NextAttack)
            {
                NextAttack = Now + AttackInterval;
                const float Applied=UGameplayStatics::ApplyDamage(Enemy, AttackDamage * AttackDamageMultiplier, Caster->GetController(), this, nullptr);
                if (Applied>0.f && bPassage)
                {
                    if (auto* Rig=FindComponentByClass<UHighlandWalkerBody>())
                    {
                        Rig->StrikePoint=Enemy->GetActorLocation()+FVector(0,0,32);
                        Rig->StrikeAge=0.;
                        Rig->StrikeArm=1-Rig->StrikeArm;
                    }
                }
            }
            return;
        }
    }

    AActor* Goal = Enemy ? static_cast<AActor*>(Enemy) : Caster;
    if (!Enemy && OwnerDistance <= FollowDistance)
    {
        if (AI->GetMoveStatus() != EPathFollowingStatus::Idle)
        {
            AI->StopMovement();
        }
        return;
    }
    if (bPassage)
    {
        // This level has no baked navigation. Skip to the newest reachable point
        // on the player's path, keeping capsule clearance around the gallery turns.
        FVector Destination=Flank.IsNearlyZero() ? Goal->GetActorLocation() : Position+Flank;
        if (!Enemy)
        {
            FCollisionQueryParams Query(SCENE_QUERY_STAT(PassageTrail),false,this);
            Query.AddIgnoredActor(Caster);
            for (int32 I=Trail.Num()-1;I>=0;--I)
            {
                if (!GetWorld()->SweepTestByChannel(Position,Trail[I],FQuat::Identity,ECC_Pawn,
                    FCollisionShape::MakeSphere(30.f),Query))
                {
                    Destination=Trail[I];
                    Trail.RemoveAt(0,I);
                    break;
                }
            }
        }
        AddMovementInput((Destination-Position).GetSafeNormal2D());
        return;
    }
    if (PreviousGoal.Get() != Goal || AI->GetMoveStatus() == EPathFollowingStatus::Idle)
    {
        PreviousGoal = Goal;
        AI->MoveToActor(Goal, Enemy ? 25.0f : FollowDistance - 30.0f, false, true, true, nullptr, false);
    }
}
