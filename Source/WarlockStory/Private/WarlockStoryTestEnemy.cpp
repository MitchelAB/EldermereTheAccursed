#include "WarlockStoryTestEnemy.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryEnemyDefinition.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStoryUndeadMinion.h"

#define LOCTEXT_NAMESPACE "WarlockStoryTestEnemy"

AWarlockStoryTestEnemy::AWarlockStoryTestEnemy()
    : DefinitionAsset(FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/DA_TestEnemy.DA_TestEnemy")))
{
    PrimaryActorTick.bCanEverTick = true;
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    AIControllerClass = AAIController::StaticClass();
    bUseControllerRotationYaw = false;
    GetCapsuleComponent()->InitCapsuleSize(36.0f, 90.0f);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0, 480.0, 0.0);

    auto* Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FixtureBody"));
    Body->SetupAttachment(GetMesh());
    Body->SetRelativeScale3D(FVector(0.64, 0.64, 1.65));
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetGenerateOverlapEvents(false);
    Body->SetCanEverAffectNavigation(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Body->SetStaticMesh(Shape.Object);

    Sign = CreateDefaultSubobject<UTextRenderComponent>(TEXT("FixtureSign"));
    Sign->SetupAttachment(GetMesh());
    Sign->SetRelativeLocation(FVector(0.0, 0.0, 117.0));
    Sign->SetHorizontalAlignment(EHTA_Center);
    Sign->SetWorldSize(24.0f);
    Sign->SetText(LOCTEXT("EditorLabel", "Test enemy"));
}

void AWarlockStoryTestEnemy::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority())
    {
        Definition = DefinitionAsset.LoadSynchronous();
        if (Definition)
        {
            Home = GetActorLocation();
            Health = Definition->Health;
            GetCharacterMovement()->MaxWalkSpeed = Definition->MoveSpeed;
        }
    }
    SetActorTickEnabled(HasAuthority() && Definition != nullptr);
    UpdatePresentation();
}

void AWarlockStoryTestEnemy::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AWarlockStoryTestEnemy, Health);
    DOREPLIFETIME(AWarlockStoryTestEnemy, State);
    DOREPLIFETIME(AWarlockStoryTestEnemy, bPracticeCaster);
    DOREPLIFETIME(AWarlockStoryTestEnemy, bMagicSuppressed);
    DOREPLIFETIME(AWarlockStoryTestEnemy, bRooted);
}

void AWarlockStoryTestEnemy::BecomePracticeCaster()
{
    if (HasAuthority())
    {
        bPracticeCaster = true;
        UpdatePresentation();
        ForceNetUpdate();
    }
}

bool AWarlockStoryTestEnemy::IsRooted() const { return bRooted; }
bool AWarlockStoryTestEnemy::IsMagicSuppressed() const { return bMagicSuppressed; }

void AWarlockStoryTestEnemy::ApplyRoot(float Seconds)
{
    if (HasAuthority() && Health > 0.0f && FMath::IsFinite(Seconds) && Seconds > 0.0f)
    {
        RootEndsAt = FMath::Max(RootEndsAt, GetWorld()->GetTimeSeconds() + Seconds);
        bRooted = true;
        StopMoving();
        UpdatePresentation();
    }
}

void AWarlockStoryTestEnemy::ApplyMagicSuppression(float Seconds)
{
    if (HasAuthority() && bPracticeCaster && Health > 0.0f && FMath::IsFinite(Seconds) && Seconds > 0.0f)
    {
        SuppressionEndsAt = FMath::Max(SuppressionEndsAt, GetWorld()->GetTimeSeconds() + Seconds);
        bMagicSuppressed = true;
        UpdatePresentation();
    }
}

bool AWarlockStoryTestEnemy::CanSee(const APawn& Candidate) const
{
    FHitResult Hit;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(TestEnemySight), false, this);
    return !GetWorld()->LineTraceSingleByChannel(Hit, GetActorLocation(), Candidate.GetActorLocation(), ECC_Visibility, Query)
        || Hit.GetActor() == &Candidate;
}

bool AWarlockStoryTestEnemy::IsLivingTarget(const APawn& Candidate) const
{
    if (const auto* Player = Cast<AWarlockStoryCharacter>(&Candidate))
    {
        return Player->IsPlayerControlled() && Player->GetResources()->GetHealth() > 0.0f;
    }
    const auto* Minion = Cast<AWarlockStoryUndeadMinion>(&Candidate);
    return Minion && Minion->GetHealth() > 0.0f;
}

AWarlockStoryCharacter* AWarlockStoryTestEnemy::FindTarget() const
{
    AWarlockStoryCharacter* Best = nullptr;
    double BestDistanceSquared = FMath::Square(Definition->AggroRange);
    for (TActorIterator<AWarlockStoryCharacter> It(GetWorld()); It; ++It)
    {
        AWarlockStoryCharacter* Player = *It;
        const double DistanceSquared = FVector::DistSquared(Player->GetActorLocation(), GetActorLocation());
        if (DistanceSquared <= BestDistanceSquared && Player->IsPlayerControlled()
            && Player->GetResources()->GetHealth() > 0.0f && CanSee(*Player))
        {
            BestDistanceSquared = DistanceSquared;
            Best = Player;
        }
    }
    return Best;
}

void AWarlockStoryTestEnemy::RequestMove(const FVector& Destination, double Now)
{
    AAIController* AI = Cast<AAIController>(GetController());
    if (bRooted || !AI || Now < NextPathRequest)
    {
        return;
    }

    if (AI->GetMoveStatus() == EPathFollowingStatus::Idle
        || FVector::DistSquared2D(Destination, PathDestination) > FMath::Square(45.0))
    {
        NextPathRequest = Now + 0.25;
        PathDestination = Destination;
        AI->MoveToLocation(Destination, 25.0f, false, true, true, false, nullptr, false);
    }
}

void AWarlockStoryTestEnemy::StopMoving()
{
    if (AAIController* AI = Cast<AAIController>(GetController()))
    {
        AI->StopMovement();
    }
    GetCharacterMovement()->StopMovementImmediately();
    NextPathRequest = 0.0;
}

void AWarlockStoryTestEnemy::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const FVector Position = GetActorLocation();
    const double Now = GetWorld()->GetTimeSeconds();
    const bool bRootExpired = bRooted && Now >= RootEndsAt;
    const bool bSuppressionExpired = bMagicSuppressed && Now >= SuppressionEndsAt;
    if (bRootExpired || bSuppressionExpired)
    {
        bRooted &= !bRootExpired;
        bMagicSuppressed &= !bSuppressionExpired;
        UpdatePresentation();
    }
    bool bVisible = false;
    if (APawn* Opponent = Target.Get())
    {
        bVisible = CanSee(*Opponent);
        if (bVisible)
        {
            LastSeenPosition = Opponent->GetActorLocation();
            LastSeenTime = Now;
        }
        if (!IsLivingTarget(*Opponent)
            || FVector::Dist2D(Home, Position) > Definition->LeashRange
            || FVector::Dist2D(Home, LastSeenPosition) > Definition->LeashRange
            || (!bVisible && (Now - LastSeenTime >= Definition->SightMemorySeconds
                || FVector::DistSquared2D(Position, LastSeenPosition) <= FMath::Square(40.0))))
        {
            Target.Reset();
            StopMoving();
            SetState(EWarlockStoryTestEnemyState::Returning);
        }
    }
    else if (State == EWarlockStoryTestEnemyState::Pursuing || State == EWarlockStoryTestEnemyState::Attacking)
    {
        StopMoving();
        SetState(EWarlockStoryTestEnemyState::Returning);
    }

    if (State == EWarlockStoryTestEnemyState::Returning)
    {
        if (FVector::DistSquared2D(Position, Home) > FMath::Square(40.0))
        {
            RequestMove(Home, Now);
            return;
        }
        StopMoving();
        SetState(EWarlockStoryTestEnemyState::Idle);
    }

    if (!Target.IsValid() && Now >= NextSenseTime)
    {
        NextSenseTime = Now + 0.2;
        Target = FindTarget();
        if (const APawn* Opponent = Target.Get())
        {
            LastSeenPosition = Opponent->GetActorLocation();
            LastSeenTime = Now;
            bVisible = true;
        }
    }

    APawn* Opponent = Target.Get();
    if (!Opponent)
    {
        SetState(EWarlockStoryTestEnemyState::Idle);
        return;
    }

    const FVector ToOpponent = Opponent->GetActorLocation() - Position;
    const float AttackRange = bPracticeCaster ? Definition->AggroRange : Definition->AttackRange;
    if (!bVisible || ToOpponent.SizeSquared() > FMath::Square(AttackRange))
    {
        SetState(EWarlockStoryTestEnemyState::Pursuing);
        RequestMove(LastSeenPosition, Now);
        return;
    }

    if (State != EWarlockStoryTestEnemyState::Attacking)
    {
        StopMoving();
        SetState(EWarlockStoryTestEnemyState::Attacking);
    }
    if (Now >= NextAttackTime && !bMagicSuppressed)
    {
        NextAttackTime = Now + Definition->AttackInterval;
        UGameplayStatics::ApplyDamage(Opponent, Definition->AttackDamage, GetController(), this, nullptr);
    }
}

float AWarlockStoryTestEnemy::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    if (!HasAuthority() || !Definition || Health <= 0.0f || !FMath::IsFinite(DamageAmount) || DamageAmount <= 0.0f)
    {
        return 0.0f;
    }

    const float Resistance = FMath::Clamp(Definition->DamageResistances.FindRef(DamageEvent.DamageTypeClass), 0.0f, 1.0f);
    const float Adjusted = DamageAmount * (1.0f - Resistance);
    const float Applied = FMath::Clamp(Super::TakeDamage(Adjusted, DamageEvent, EventInstigator, DamageCauser), 0.0f, Health);
    Health -= Applied;
    if (auto* Caster = EventInstigator ? Cast<AWarlockStoryCharacter>(EventInstigator->GetPawn()) : nullptr;
        Caster && Applied > 0.0f)
    {
        Caster->GetResources()->NotifyCombatActivity();
    }
    if (Health <= 0.0f)
    {
        SetActorTickEnabled(false);
        StopMoving();
        GetCharacterMovement()->DisableMovement();
        SetState(EWarlockStoryTestEnemyState::Defeated);
    }
    else if (auto* Minion = Cast<AWarlockStoryUndeadMinion>(DamageCauser); Applied > 0.0f && Minion
        && Target.Get() != Minion && IsLivingTarget(*Minion) && CanSee(*Minion)
        && FVector::DistSquared2D(Home, Minion->GetActorLocation()) <= FMath::Square(Definition->LeashRange))
    {
        Target = Minion;
        LastSeenPosition = Minion->GetActorLocation();
        LastSeenTime = GetWorld()->GetTimeSeconds();
        StopMoving();
    }
    UpdatePresentation();
    return Applied;
}

void AWarlockStoryTestEnemy::SetState(EWarlockStoryTestEnemyState NewState)
{
    if (State != NewState)
    {
        State = NewState;
        UpdatePresentation();
    }
}

void AWarlockStoryTestEnemy::UpdatePresentation()
{
    const FText Name = bPracticeCaster ? LOCTEXT("Caster", "Test caster") : LOCTEXT("Enemy", "Test enemy");
    const FText Status = State == EWarlockStoryTestEnemyState::Defeated ? LOCTEXT("Defeated", "Defeated")
        : bMagicSuppressed ? LOCTEXT("Suppressed", "Magic suppressed")
        : bRooted ? LOCTEXT("Rooted", "Rooted")
        : FText::Format(LOCTEXT("Health", "{0} HP"), FMath::RoundToInt(Health));
    Sign->SetText(FText::Format(LOCTEXT("EnemySign", "{0}\n{1}"), Name, Status));
    Sign->SetTextRenderColor(State == EWarlockStoryTestEnemyState::Attacking ? FColor::Orange : FColor::White);
}

#undef LOCTEXT_NAMESPACE
