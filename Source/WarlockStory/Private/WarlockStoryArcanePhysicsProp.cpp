#include "WarlockStoryArcanePhysicsProp.h"
#include "WarlockStoryCampaignSetup.h"

#include "Components/StaticMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "WarlockStoryNiagaraFx.h"
#include "WarlockStoryPlayerController.h"

AWarlockStoryArcanePhysicsProp::AWarlockStoryArcanePhysicsProp()
{
    bReplicates = true;
    SetReplicateMovement(true);
    GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
    GetStaticMeshComponent()->SetCanEverAffectNavigation(false);
    GetStaticMeshComponent()->SetCollisionProfileName(TEXT("PhysicsActor"));
}

void AWarlockStoryArcanePhysicsProp::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AWarlockStoryArcanePhysicsProp, bPracticeHoldVisual);
}

void AWarlockStoryArcanePhysicsProp::ConfirmPracticeHold(const AActor& Caster)
{
    if (HasAuthority() && IsHeldBy(Caster))
    {
        SetPracticeHoldVisual(true);
        MulticastPracticeBurst(false, FVector::UpVector);
    }
}

void AWarlockStoryArcanePhysicsProp::SetPracticeHoldVisual(bool bActive)
{
    if (bPracticeHoldVisual != bActive)
    {
        bPracticeHoldVisual = bActive;
        OnRep_PracticeHoldVisual();
        ForceNetUpdate();
    }
}

void AWarlockStoryArcanePhysicsProp::OnRep_PracticeHoldVisual()
{
    if (bPracticeHoldVisual)
    {
        if (!IsValid(HoldEffect))
        {
            HoldEffect = WarlockStoryNiagaraFx::Play(*this, TEXT("NS_GravityHold"),
                GetActorLocation(), FRotator::ZeroRotator, 1.0f, GetRootComponent());
        }
    }
    else if (IsValid(HoldEffect))
    {
        HoldEffect->DestroyComponent();
        HoldEffect = nullptr;
    }
}

void AWarlockStoryArcanePhysicsProp::MulticastPracticeBurst_Implementation(bool bThrow, FVector_NetQuantizeNormal Direction)
{
    WarlockStoryNiagaraFx::Play(*this, bThrow ? TEXT("NS_GravityThrow") : TEXT("NS_GravityGrab"),
        GetActorLocation(), FRotationMatrix::MakeFromZ(Direction).Rotator(), bThrow ? 1.1f : 0.85f);
}

void AWarlockStoryArcanePhysicsProp::BeginPlay()
{
    Super::BeginPlay();
    StartTransform = GetActorTransform();
    GetStaticMeshComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    for (const TCHAR* Name : { TEXT("NS_GravityGrab"), TEXT("NS_GravityHold"), TEXT("NS_GravityThrow") })
    {
        if (UNiagaraSystem* System = WarlockStoryNiagaraFx::Load(*this, Name))
        {
            PreloadedEffects.Add(System);
        }
    }
}

void AWarlockStoryArcanePhysicsProp::ApplyPracticePush(const FVector& VelocityChange)
{
    UStaticMeshComponent* Mesh = GetStaticMeshComponent();
    if (HasAuthority() && !Holder.IsValid()
        && (AWarlockStoryPlayerController::IsArcanePracticeWorld(this) || AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
        && Mesh->IsSimulatingPhysics())
    {
        Mesh->AddImpulse(VelocityChange, NAME_None, true);
        ForceNetUpdate();
    }
}

bool AWarlockStoryArcanePhysicsProp::BeginPracticeHold(AActor& Caster)
{
    UStaticMeshComponent* Mesh = GetStaticMeshComponent();
    if (!HasAuthority() || Holder.IsValid() || !Mesh->IsSimulatingPhysics()
        || (!AWarlockStoryPlayerController::IsArcanePracticeWorld(this) && !AWarlockStoryCampaignGameMode::IsCampaignStaging(this)))
    {
        return false;
    }
    Holder = &Caster;
    Mesh->SetEnableGravity(false);
    Mesh->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
    return true;
}

bool AWarlockStoryArcanePhysicsProp::IsHeldBy(const AActor& Caster) const
{
    return Holder.Get() == &Caster;
}

void AWarlockStoryArcanePhysicsProp::MovePracticeHold(const AActor& Caster, const FVector& Destination)
{
    if (HasAuthority() && IsHeldBy(Caster))
    {
        const FVector Velocity = ((Destination - GetActorLocation()) * 9.0).GetClampedToMaxSize(650.0);
        GetStaticMeshComponent()->SetPhysicsLinearVelocity(Velocity);
    }
}

void AWarlockStoryArcanePhysicsProp::EndPracticeHold(const AActor& Caster, const FVector& LaunchVelocity)
{
    if (HasAuthority() && IsHeldBy(Caster))
    {
        Holder.Reset();
        SetPracticeHoldVisual(false);
        GetStaticMeshComponent()->SetEnableGravity(true);
        GetStaticMeshComponent()->SetPhysicsLinearVelocity(LaunchVelocity);
        if (!LaunchVelocity.IsNearlyZero())
        {
            MulticastPracticeBurst(true, LaunchVelocity.GetSafeNormal());
        }
        ForceNetUpdate();
    }
}

void AWarlockStoryArcanePhysicsProp::Reset()
{
    if (HasAuthority())
    {
        Holder.Reset();
        SetPracticeHoldVisual(false);
        GetStaticMeshComponent()->SetEnableGravity(true);
        GetStaticMeshComponent()->SetPhysicsLinearVelocity(FVector::ZeroVector);
        GetStaticMeshComponent()->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
        SetActorTransform(StartTransform, false, nullptr, ETeleportType::TeleportPhysics);
    }
}
