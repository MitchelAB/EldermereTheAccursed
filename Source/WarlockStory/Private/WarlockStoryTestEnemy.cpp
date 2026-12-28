#include "WarlockStoryTestEnemy.h"
#include "HighlandServant.h"
#include "VillageRoute.h"
#include "TarnEnemies.h"
#include "ChapterCreatureMotion.h"
#include "PassageStrike.h"
#include "TarnBeastMotion.h"
#include "HighlandMagicComponent.h"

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

    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FixtureBody"));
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
        Definition = EncounterDefinition ? EncounterDefinition.Get() : DefinitionAsset.LoadSynchronous();
        if (Definition)
        {
            Home = GetActorLocation();
            Health = Definition->Health;
            GetCharacterMovement()->MaxWalkSpeed = Definition->MoveSpeed;
        }
    }
    SetActorTickEnabled(HasAuthority() && Definition != nullptr);
    ApplyEncounterPresentation();
}

void AWarlockStoryTestEnemy::ConfigureEncounter(UWarlockStoryEnemyDefinition& Encounter)
{
    if (HasAuthority() && !HasActorBegunPlay())
    {
        EncounterDefinition = &Encounter;
    }
}

void AWarlockStoryTestEnemy::ApplyEncounterPresentation()
{
    if (EncounterDefinition && EncounterDefinition->BodyMesh)
    {
        Body->SetStaticMesh(EncounterDefinition->BodyMesh);
        Body->SetRelativeScale3D(FVector::OneVector);
        Body->SetRelativeLocation(FVector(0, 0, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
        Sign->SetRelativeLocation(FVector(0, 0, 125));
        if ((ActorHasTag(TEXT("PassageGuard")) && GetNetMode()!=NM_DedicatedServer
            && HighlandServant::BindDungeonBody(*this,true)) || UChapterCreatureMotion::Install(*this,*Body))
        {
            Body->SetVisibility(false);
            Sign->SetVisibility(false);
        }
        if (TarnEnemies::IsPatroller(*this))
        {
            Sign->SetVisibility(false);
            BeastMotion=UTarnBeastMotion::Install(*this);
            if (BeastMotion) Body->SetVisibility(false);
            PathDestination=Home+FVector(0,135,0);
        }
    }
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
    DOREPLIFETIME_CONDITION(AWarlockStoryTestEnemy, EncounterDefinition, COND_InitialOnly);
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
    // Both rehearsal spaces are authored without baked navigation. Use character
    // movement in the open boss chamber, retaining collision, roots and leash.
    const bool bChamber = EncounterDefinition && FVillageRoute::InDungeon(GetWorld());
    if (bChamber || TarnEnemies::IsPatroller(*this))
    {
        if (!bRooted && GetCharacterMovement()->IsMovingOnGround())
        {
            const FVector Direction=(Destination-GetActorLocation()).GetSafeNormal2D();
            AddMovementInput(Direction,State==EWarlockStoryTestEnemyState::Idle ? .4f : 1.f);
        }
        return;
    }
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
    if (ImpactAt>0. && Now>=ImpactAt)
    {
        // Commit to the original direction and victim. No damage on a dodge or blocked swing.
        APawn* Victim=SwingTarget.Get();
        SwingTarget.Reset();
        ImpactAt=0.;
        if (Victim && IsLivingTarget(*Victim) && !bMagicSuppressed && CanSee(*Victim))
        {
            const FVector Delta=Victim->GetActorLocation()-Position;
            if (Delta.SizeSquared()<=FMath::Square(Definition->AttackRange)
                && FVector::DotProduct(GetActorForwardVector(),Delta.GetSafeNormal2D())>=.55)
            {
                const float Damage=UGameplayStatics::ApplyDamage(Victim,Definition->AttackDamage,GetController(),this,nullptr);
                if (Damage>0.f)
                    if (auto* View=Victim->FindComponentByClass<UHighlandMagicComponent>()) View->TookHit(Position);
            }
        }
    }
    if (Now<RecoveryEnds) return;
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
        if (TarnEnemies::IsPatroller(*this))
        {
            if (FVector::DistSquared2D(Position,PathDestination)<FMath::Square(18.))
            {
                PathDestination=Home+FVector(0,PathDestination.Y>Home.Y ? -135. : 135.,0);
            }
            RequestMove(PathDestination,Now);
        }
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
        if (TarnEnemies::IsPatroller(*this) || (EncounterDefinition && !bPracticeCaster && !ToOpponent.IsNearlyZero()))
        {
            SetActorRotation(ToOpponent.GetSafeNormal2D().Rotation());
        }
        NextAttackTime = Now + Definition->AttackInterval;
        // The map/encounter owns melee timing even when a visual rig is unavailable.
        const bool bChapterMelee=EncounterDefinition && !bPracticeCaster
            && GetWorld()->GetMapName()==TEXT("L_FirstPassage");
        if (auto* Creature=FindComponentByClass<UChapterCreatureMotion>()) Creature->Strike(bChapterMelee);
        if (BeastMotion || bChapterMelee || ActorHasTag(TEXT("PassageGuard")))
        {
            SwingTarget=Opponent;
            ImpactAt=Now+PassageStrike::Contact;
            RecoveryEnds=Now+PassageStrike::Recovery;
            if (BeastMotion) BeastMotion->Strike();
            else if (auto* Guard=FindComponentByClass<UHighlandWalkerBody>())
            {
                Guard->StrikeArm=1-Guard->StrikeArm;
                Guard->StrikePoint=Opponent->GetActorLocation()+FVector(0,0,36);
                Guard->StrikeAge=0.;
            }
        }
        else UGameplayStatics::ApplyDamage(Opponent, Definition->AttackDamage, GetController(), this, nullptr);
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
    if (Applied>0.f && Health>0.f)
    {
        const AActor* Source=EventInstigator && EventInstigator->GetPawn() ? EventInstigator->GetPawn() : DamageCauser;
        const double Side=Source ? FVector::DotProduct(GetActorRightVector(),
            (GetActorLocation()-Source->GetActorLocation()).GetSafeNormal2D()) : 0.;
        if (auto* Creature=FindComponentByClass<UChapterCreatureMotion>()) Creature->Recoil(Side);
        if (auto* Guard=FindComponentByClass<UHighlandWalkerBody>())
        {
            Guard->HitAge=0.;
            Guard->HitSide=Side;
        }
    }
    if (auto* Caster = EventInstigator ? Cast<AWarlockStoryCharacter>(EventInstigator->GetPawn()) : nullptr;
        Caster && Applied > 0.0f)
    {
        Caster->GetResources()->NotifyCombatActivity();
        if (TarnEnemies::IsPatroller(*this))
            if (auto* View=Caster->FindComponentByClass<UHighlandMagicComponent>()) View->LandedHit(Health<=0.f);
    }
    if (Health <= 0.0f)
    {
        SwingTarget.Reset();
        ImpactAt=0.;
        SetActorTickEnabled(false);
        StopMoving();
        GetCharacterMovement()->DisableMovement();
        SetState(EWarlockStoryTestEnemyState::Defeated);
        if (ActorHasTag(TEXT("PassageGuard")))
        {
            SetActorEnableCollision(false);
            Body->SetVisibility(false);
        }
        if (TarnEnemies::IsPatroller(*this))
        {
            // Keep the actor alive for encounter completion, but clear the road
            // and prevent its capsule from intercepting subsequent spell traces.
            SetActorEnableCollision(false);
            if (BeastMotion)
            {
                BeastMotion->Collapse();
            }
            else
            {
                Body->SetRelativeRotation(FRotator(0,0,90));
                const auto Bounds=Body->GetStaticMesh()->GetBounds();
                Body->SetRelativeLocation(FVector(0,-Bounds.Origin.Z,
                    Bounds.BoxExtent.Y+Bounds.Origin.Y-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
            }
        }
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
    const FText Name = EncounterDefinition && !EncounterDefinition->DisplayName.IsEmpty() ? EncounterDefinition->DisplayName
        : bPracticeCaster ? LOCTEXT("Caster", "Test caster") : LOCTEXT("Enemy", "Test enemy");
    const FText Status = State == EWarlockStoryTestEnemyState::Defeated ? LOCTEXT("Defeated", "Defeated")
        : bMagicSuppressed ? LOCTEXT("Suppressed", "Magic suppressed")
        : bRooted ? LOCTEXT("Rooted", "Rooted")
        : FText::Format(LOCTEXT("Health", "{0} HP"), FMath::RoundToInt(Health));
    Sign->SetText(FText::Format(LOCTEXT("EnemySign", "{0}\n{1}"), Name, Status));
    Sign->SetTextRenderColor(State == EWarlockStoryTestEnemyState::Attacking ? FColor::Orange : FColor::White);
}

#undef LOCTEXT_NAMESPACE
