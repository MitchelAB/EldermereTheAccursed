#include "WarlockStorySpellcastingComponent.h"

#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "WarlockStoryArcanePhysicsProp.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellDefinition.h"

void UWarlockStorySpellcastingComponent::OnRep_HeldProp()
{
    NextHoldAimUpdate = 0.0;
    SetComponentTickEnabled(IsValid(HeldProp));
}

void UWarlockStorySpellcastingComponent::ServerUpdateHoldAim_Implementation(FVector_NetQuantizeNormal Aim)
{
    if (IsValid(HeldProp) && !Aim.ContainsNaN() && Aim.IsNormalized())
    {
        HoldAim = Aim;
    }
}

void UWarlockStorySpellcastingComponent::TickComponent(
    float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    auto* Character = Cast<AWarlockStoryCharacter>(GetOwner());
    if (!Character)
    {
        return;
    }
    if (!Character->HasAuthority())
    {
        const double Now = GetWorld()->GetTimeSeconds();
        if (Character->IsLocallyControlled() && IsValid(HeldProp) && Now >= NextHoldAimUpdate)
        {
            NextHoldAimUpdate = Now + 0.05;
            ServerUpdateHoldAim(Character->GetViewRotation().Vector());
        }
        return;
    }

    const auto* Spell = GetSlotSpell(HeldSlot);
    if (!IsValid(HeldProp) || !HeldProp->IsHeldBy(*Character) || !Spell || !Character->IsPlayerControlled()
        || Character->GetResources()->GetHealth() <= 0.0f)
    {
        ClearPracticeHold(FVector::ZeroVector);
        return;
    }

    const FVector Start = Character->GetFirstPersonCamera()->GetComponentLocation();
    if (FVector::DistSquared(Start, HeldProp->GetActorLocation()) > FMath::Square(Spell->Range + 200.0f))
    {
        ClearPracticeHold(FVector::ZeroVector);
        return;
    }
    const FVector Aim = Character->IsLocallyControlled() ? Character->GetViewRotation().Vector() : HoldAim;
    const FVector Goal = Start + Aim * Spell->HoldDistance + FVector(0.0, 0.0, -28.0);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(GravityHoldClearance), false, Character);
    Query.AddIgnoredActor(HeldProp);
    FHitResult Hit;
    const bool bBlocked = GetWorld()->SweepSingleByChannel(Hit, Start, Goal, FQuat::Identity,
        ECC_Visibility, FCollisionShape::MakeSphere(34.0f), Query);
    if (bBlocked && FVector::DistSquared(Start, Hit.Location) < FMath::Square(75.0))
    {
        ClearPracticeHold(FVector::ZeroVector);
        return;
    }
    HeldProp->MovePracticeHold(*Character, bBlocked ? Hit.Location : Goal);
}

void UWarlockStorySpellcastingComponent::ClearPracticeHold(const FVector& LaunchVelocity)
{
    if (AActor* Owner = GetOwner(); Owner && Owner->HasAuthority())
    {
        if (IsValid(HeldProp))
        {
            HeldProp->EndPracticeHold(*Owner, LaunchVelocity);
        }
        HeldProp = nullptr;
        HeldSlot = EWarlockStorySpellSlot::Count;
        SetComponentTickEnabled(false);
        Owner->ForceNetUpdate();
    }
}

void UWarlockStorySpellcastingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    CancelChargedCast();
    ClearEmpowerment();
    if (HeldProp)
    {
        ClearPracticeHold(FVector::ZeroVector);
    }
    Super::EndPlay(EndPlayReason);
}
