#include "HighlandServant.h"
#include "Components/CapsuleComponent.h"
#include "WarlockStoryTestEnemy.h"

#include "CollisionShape.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HighlandMagicComponent.h"
#include "WarlockStoryNiagaraFx.h"

UHighlandWalkerBody::UHighlandWalkerBody()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=false;
    PrimaryComponentTick.TickGroup=TG_PostPhysics;
}

void UHighlandWalkerBody::OnComponentDestroyed(bool bDestroyingHierarchy)
{
    for (auto& Part : Parts)
    {
        if (IsValid(Part.Get())) Part->DestroyComponent();
    }
    Parts.Reset();
    Super::OnComponentDestroyed(bDestroyingHierarchy);
}

namespace HighlandServant
{
    namespace
    {
        constexpr double RiseSeconds = .65;
        constexpr double Height = 175.;

        double Rise(double Age)
        {
            return FMath::SmoothStep(0., RiseSeconds, Age);
        }

        // Follow the terrain on short steps. Refuse ledges, steep faces and blocked paths.
        bool PlaceStep(AActor& Owner, FVector& Feet, FVector Step)
        {
            UWorld* World = Owner.GetWorld();
            const FCollisionQueryParams Query(SCENE_QUERY_STAT(HighlandServantGround), false, &Owner);
            const FVector Next = Feet + Step;
            FHitResult Hit;
            if (!World->LineTraceSingleByChannel(Hit, Next + FVector(0, 0, 38), Next - FVector(0, 0, 48),
                    ECC_Visibility, Query) || Hit.bStartPenetrating || Hit.ImpactNormal.Z < .68)
            {
                return false;
            }
            const FVector Waist(0, 0, 84);
            if (World->SweepTestByChannel(Feet + Waist, Hit.ImpactPoint + Waist, FQuat::Identity,
                    ECC_Visibility, FCollisionShape::MakeCapsule(19.f, 58.f), Query))
            {
                return false;
            }
            Feet = Hit.ImpactPoint;
            return true;
        }

        FVector FloorPoint(AActor& Owner, FVector At)
        {
            FHitResult Hit;
            if (Owner.GetWorld()->LineTraceSingleByChannel(Hit, At + FVector(0,0,48), At - FVector(0,0,65),
                ECC_Visibility, FCollisionQueryParams(NAME_None, false, &Owner)) && Hit.ImpactNormal.Z > .68)
            {
                return Hit.ImpactPoint;
            }
            return At;
        }

        void SetPart(UStaticMeshComponent& Part, UStaticMesh* Mesh)
        {
            Part.SetMobility(EComponentMobility::Movable);
            Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part.SetGenerateOverlapEvents(false);
            Part.SetCanEverAffectNavigation(false);
            Part.SetStaticMesh(Mesh);
            Part.RegisterComponent();
        }

        void Pose(UHighlandWalkerBody& Body, AActor& Owner, double Age, double Dt, FVector Travel)
        {
            // Brief shoulder draw, crossing rake and slower recovery.
            // Hold the draw before the fast crossing stroke. Contact at 0.40 seconds.
            const double Time = Body.bGuard ? (Body.StrikeAge < .29 ? Body.StrikeAge * (.07/.29) : Body.StrikeAge-.22) : Body.StrikeAge;
            const double Flinch = FMath::SmoothStep(0.,.055,Body.HitAge)*(1.-FMath::SmoothStep(.055,.34,Body.HitAge));
            const double Kneel = FMath::SmoothStep(0.,.41,Body.FallAge);
            const double Fold = FMath::SmoothStep(.19,.71,Body.FallAge);
            const double Draw = FMath::SmoothStep(0., .07, Time) * (1. - FMath::SmoothStep(.07, .18, Time));
            const double Rake = FMath::SmoothStep(.055, .18, Time) * (1. - FMath::SmoothStep(.22, .61, Time));
            const double Follow = FMath::SmoothStep(.16, .32, Time) * (1. - FMath::SmoothStep(.32, .71, Time));
            const double Hand = Body.StrikeArm ? -Body.SideA : Body.SideA;
            const double Progress = Rise(Age);
            const FRotator Facing(0., Body.Facing, 0.);
            const FVector Forward = Facing.Vector();
            const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);
            const double Speed = Travel.Size2D() / FMath::Max(.001, Dt);
            const double Pace = FMath::Clamp(Speed / 270., 0., 1.);
            const auto Stance = [&](int32 I)
            {
                return Body.Ground + Right * (I ? -Body.SideA : Body.SideA) * 12.;
            };
            // Only one boot swings. The opposite sole stays at its previous world-space contact.
            if (Progress >= 1. && Body.Swing <= 0.)
            {
                if (Speed < 2. && FVector::Dist2D(Body.Soles[Body.Leg], Stance(Body.Leg)) < 7.)
                    Body.Leg = 1 - Body.Leg;
                if (Speed >= 2. || FVector::Dist2D(Body.Soles[Body.Leg], Stance(Body.Leg)) > 7.)
                {
                    Body.LiftOff = Body.Soles[Body.Leg];
                    Body.Period = .32 - .138 * Pace;
                    Body.Landing = FloorPoint(Owner, Stance(Body.Leg) + Travel.GetSafeNormal2D() * Speed * Body.Period * 1.4);
                    Body.Swing = .0001;
                }
            }
            double Lift = 0.;
            if (Body.Swing > 0.)
            {
                Body.Swing = FMath::Min(1., Body.Swing + Dt / Body.Period);
                Lift = FMath::Sin(Body.Swing * UE_DOUBLE_PI);
                Body.Soles[Body.Leg] = FMath::Lerp(Body.LiftOff, Body.Landing, FMath::SmoothStep(0.,1.,Body.Swing))
                    + FVector::UpVector * Lift * (7. + 6. * Pace);
            }
            const double Below = (Progress - 1.) * 185.;
            const double Unfold = FMath::SmoothStep(.19,.88,Age);
            // Blend out the forward lean on impact so a hit during the rake still reads.
            // The hand continues through its arc and the attack clock is unchanged.
            const double Lean = (Body.bGuard ? -7.*(1.-Flinch)*(1.-Kneel) : 0.) + 12.*Flinch - 68.*Fold - 23.*(1.-Unfold) - 3.*Pace
                + (4.*Draw - 12.*Rake)*(1.-Flinch);
            const double Bob = -46.*Kneel - 3.*Flinch - 3. - 4. * Pace + 2.6 * Lift - 7. * (1.-Unfold) - 4. * Rake;
            const double Shift = (Body.Leg ? Body.SideA : -Body.SideA) * Lift * 2.4;
            const FVector Base = Body.Ground + FVector::UpVector * (Below + Bob)
                + Forward * (12. * Rake - 3. * Draw) + Right * Shift;
            const FVector Pelvis = Base + FVector::UpVector * 92.;
            const FRotator Torso(Lean, Body.Facing + 14.*Body.HitSide*Flinch + Hand * (14. * Draw - 26. * Rake - 8. * Follow),
                (Body.Leg ? -1. : 1.) * Lift * 1.55 + Hand * (6. * Follow - 4. * Draw));
            Body.SetWorldLocationAndRotation(Pelvis - Torso.RotateVector(FVector(0,0,92)), Torso);
            for (int32 I = 0; I < 2; ++I)
            {
                const double Side = I ? -Body.SideA : Body.SideA;
                const FVector Foot = Body.Soles[I] + FVector::UpVector * (Below + 10.55);
                const FVector Hip = Pelvis + Right * Side * 11.;
                const FVector Axis = (Foot - Hip).GetSafeNormal();
                const FVector Bend = FVector::VectorPlaneProject(Forward, Axis).GetSafeNormal();
                // Cosine rule for the 44.8 cm thigh and 37.4 cm lower leg.
                const double Reach = FMath::Clamp((Foot-Hip).Size(), 10., 82.15);
                const double Along = (44.8*44.8 - 37.4*37.4 + Reach*Reach)/(2.*Reach);
                const FVector Knee = Hip + Axis * Along + Bend * FMath::Sqrt(FMath::Max(0.,44.8*44.8-Along*Along));
                const auto Bone = [&](int32 Slot, FVector A, FVector B, double Length)
                {
                    auto& Part = *Body.Parts[I*4 + Slot];
                    const FQuat Rotation = FRotationMatrix::MakeFromZY(A-B, Right).ToQuat();
                    Part.SetWorldTransform(FTransform(Rotation, A, FVector(1.,1.,(B-A).Size()/Length)));
                };
                Bone(1, Hip, Knee, 44.8);
                Bone(2, Knee, Foot, 37.4);
                // Toe-off then heel lead. The stance foot remains level and planted.
                const double Toe = Body.Leg == I ? -13. * Lift * FMath::Cos(Body.Swing * UE_DOUBLE_PI) : 0.;
                Body.Parts[I*4+3]->SetWorldLocationAndRotation(Foot, FRotator(Toe, Body.Facing, 0.));
                const double Swing = FMath::Clamp(FVector::DotProduct(Body.Soles[1-I]-Body.Soles[I], Forward)*.36,-24.,24.);
                const FVector Shoulder = Body.GetComponentTransform().TransformPosition(FVector(3.,21.1*Side,141.5));
                FRotator Arm(15.*Flinch - 32.*Fold + Swing - 11. + (1.-Unfold)*42., Body.Facing, -Side * 2.);
                if (Body.bGuard)
                {
                    // Both ossuary arms have the same straight rest pose. Raise
                    // the striking hand wide, then sweep across at chest height.
                    Arm.Pitch += (I ? 29. : 21.)*(1.-Fold);
                    if (I == Body.StrikeArm && Time < .71)
                    {
                        const double Aim=FMath::Clamp((Body.StrikePoint-Shoulder).Rotation().Pitch,-20.,15.);
                        Arm.Pitch += 83.*Draw + (75.+Aim)*Rake - 11.*Follow;
                        Arm.Yaw += Side*(12.*Draw - 19.*Rake - 29.*Follow);
                        Arm.Roll -= Side*9.*Draw;
                    }
                    else Arm.Pitch += 19.*Draw - 15.*Rake;
                }
                else if (Time < .71 && I == Body.StrikeArm)
                {
                    const double Aim = FMath::Clamp((Body.StrikePoint - Shoulder).Rotation().Pitch, -24., 18.);
                    // The two original arm meshes have different resting elbow angles.
                    Arm.Pitch += -12. * Draw + ((I ? 53. : 73.) + Aim) * Rake - 18. * Follow;
                    Arm.Yaw += Side * (22. * Draw - 21. * Rake - 19. * Follow);
                    Arm.Roll -= Side * (20. * Draw + 9. * Rake);
                }
                else
                {
                    Arm.Pitch += 19. * Draw - 17. * Rake + 12. * Follow;
                    Arm.Yaw += Side * 12. * Rake;
                }
                Body.Parts[I*4]->SetWorldLocationAndRotation(Shoulder, Arm);
            }
            if (Body.Swing >= 1.)
            {
                Body.Swing = 0.;
                Body.Leg = 1 - Body.Leg;
            }
        }

        UHighlandWalkerBody* Walker(AActor& Owner, FVector Ground, bool bExposedBones=false)
        {
            const TCHAR* Names[] = { TEXT("Torso"), TEXT("ArmA"), TEXT("ThighA"), TEXT("ShinA"), TEXT("FootA"),
                TEXT("ArmB"), TEXT("ThighB"), TEXT("ShinB"), TEXT("FootB") };
            TArray<UStaticMesh*> Models;
            for (const TCHAR* Name : Names)
            {
                const FString Path = FString::Printf(TEXT("/Game/WarlockStory/Dev/Highland/%s/SM_Walker%s.SM_Walker%s"),
                    bExposedBones ? TEXT("Ossuary") : TEXT("Servant"), Name, Name);
                auto* Model = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Path)).LoadSynchronous();
                if (!Model) return nullptr;
                Models.Add(Model);
            }
            auto* Body = NewObject<UHighlandWalkerBody>(&Owner, NAME_None, RF_Transient);
            SetPart(*Body, Models[0]);
            Body->Ground = Ground;
            Body->Facing = (Owner.GetActorLocation()-Ground).Rotation().Yaw;
            Body->SideA = Models[1]->GetBounds().Origin.Y < 0. ? -1. : 1.;
            for (int32 I = 1; I < Models.Num(); ++I)
            {
                auto* Part = NewObject<UStaticMeshComponent>(&Owner, NAME_None, RF_Transient);
                SetPart(*Part, Models[I]);
                Body->Parts.Add(Part);
            }
            const FVector Offset = FRotator(0., Body->Facing, 0.).RotateVector(FVector(0.,12.*Body->SideA,0.));
            Body->Soles[0] = FloorPoint(Owner, Ground + Offset);
            Body->Soles[1] = FloorPoint(Owner, Ground - Offset);
            Pose(*Body, Owner, 0., 0., FVector::ZeroVector);
            return Body;
        }
    }

    bool BindDungeonBody(AActor& Owner, bool bGuard)
    {
        if (Owner.FindComponentByClass<UHighlandWalkerBody>()) return true;
        const auto* Capsule=Owner.FindComponentByClass<UCapsuleComponent>();
        const double Depth=bGuard && Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 72.;
        auto* Rig=Walker(Owner,Owner.GetActorLocation()-FVector(0,0,Depth),bGuard);
        if (!Rig) return false;
        Rig->Facing=Owner.GetActorRotation().Yaw;
        Rig->GroundDepth=Depth;
        Rig->bGuard=bGuard;
        if (bGuard)
        {
            if (auto* Bone=LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/WarlockStory/Dev/Highland/Servant/M_WornGraveBone.M_WornGraveBone")))
            {
                const auto AgeBone=[Bone](UStaticMeshComponent* Part)
                {
                    const int32 Slot=Part->GetMaterialIndex(TEXT("GraveBone"));
                    if (Slot!=INDEX_NONE) Part->SetMaterial(Slot,Bone);
                };
                AgeBone(Rig);
                for (auto& Part:Rig->Parts) AgeBone(Part);
            }
            const FVector Offset=Owner.GetActorRightVector()*12.*Rig->SideA;
            Rig->Soles[0]=FloorPoint(Owner,Rig->Ground+Offset);
            Rig->Soles[1]=FloorPoint(Owner,Rig->Ground-Offset);
            Pose(*Rig,Owner,2.,0.,FVector::ZeroVector);
        }
        Rig->SetComponentTickEnabled(true);
        return true;
    }

    UStaticMeshComponent* Raise(AActor& Owner, FVector Ground)
    {
        if (!UHighlandMagicComponent::Enabled(Owner.GetWorld()) || Ground.ContainsNaN()) return nullptr;
        // Keep dungeon and other review maps on their existing presentation.
        if (Owner.GetWorld()->GetMapName()==TEXT("L_TarnTrail_WP"))
            if (auto* Skeleton = Walker(Owner, Ground, true)) return Skeleton;
        if (auto* Articulated = Walker(Owner, Ground)) return Articulated;
        static const TSoftObjectPtr<UStaticMesh> Asset(FSoftObjectPath(
            TEXT("/Game/WarlockStory/Dev/Dungeon/Studies/SM_GraveServant.SM_GraveServant")));
        UStaticMesh* Mesh = Asset.LoadSynchronous();
        if (!Mesh || Mesh->GetBounds().BoxExtent.Z <= .01) return nullptr;

        // The authored foot pivot is at zero and the skull faces local +X.
        auto* Body = NewObject<UStaticMeshComponent>(&Owner, NAME_None, RF_Transient);
        Body->SetMobility(EComponentMobility::Movable);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetGenerateOverlapEvents(false);
        Body->SetCanEverAffectNavigation(false);
        Body->SetStaticMesh(Mesh);
        Body->SetWorldScale3D(FVector(Height / (2. * Mesh->GetBounds().BoxExtent.Z)));
        const double Yaw = (Owner.GetActorLocation() - Ground).Rotation().Yaw;
        Body->SetWorldLocationAndRotation(Ground - FVector(0, 0, Height), FRotator(-13., Yaw, 0.));
        Body->RegisterComponent();
        return Body;
    }

    void Strike(UStaticMeshComponent& Body, FVector Target)
    {
        if (!Body.IsRegistered() || Target.ContainsNaN() || !UHighlandMagicComponent::Enabled(Body.GetWorld())) return;
        if (auto* Rig = Cast<UHighlandWalkerBody>(&Body))
        {
            Rig->StrikeArm = 1 - Rig->StrikeArm;
            Rig->StrikePoint = Target;
            Rig->StrikeAge = 0.;
        }
        // One-shot particles at the supplied contact, also available with the static fallback.
        const FVector TowardHand = (Body.GetComponentLocation() + FVector(0, 0, 126) - Target).GetSafeNormal();
        WarlockStoryNiagaraFx::Play(Body, TEXT("NS_ShadowSmoke"), Target + TowardHand * 9.,
            FRotator::ZeroRotator, .34f);
    }

    void Animate(UStaticMeshComponent& Body, AActor& Owner, float Age, float Dt, AActor* Enemy)
    {
        if (Dt <= 0.f || !Body.IsRegistered() || Body.GetOwner() != &Owner) return;
        auto* Rig = Cast<UHighlandWalkerBody>(&Body);
        FVector Feet = Rig ? Rig->Ground : Body.GetComponentLocation();
        const double Progress = Rise(Age);
        const double Previous = Rise(Age - Dt);
        if (!Rig) Feet.Z += Height * (Progress - Previous);
        if (Rig) Rig->StrikeAge = FMath::Min(2., Rig->StrikeAge + Dt);
        const FVector Home = Owner.GetActorLocation();
        bool bPursue = IsValid(Enemy) && Enemy != &Owner && !Enemy->IsHidden()
            && Enemy->GetWorld() == Owner.GetWorld() && Progress >= 1.
            && FVector::DistSquared2D(Home, Feet) <= FMath::Square(1100.)
            && FVector::DistSquared2D(Home, Enemy->GetActorLocation()) <= FMath::Square(1100.);
        if (bPursue)
        {
            FHitResult Hit;
            bPursue = !Owner.GetWorld()->LineTraceSingleByChannel(Hit, Feet + FVector(0,0,140),
                Enemy->GetActorLocation(), ECC_Visibility, FCollisionQueryParams(NAME_None, false, &Owner))
                || Hit.GetActor() == Enemy;
        }
        const bool bAttacking = bPursue && Rig && Rig->StrikeAge < .36;
        const FVector Toward = (bPursue ? Enemy->GetActorLocation() : Home) - Feet;
        const double Distance = Toward.Size2D();
        const FVector Heading = Toward.GetSafeNormal2D();
        const float Delta = FMath::Min(Dt, .075f);
        const double Speed = bPursue
            ? FMath::Clamp((Distance - 130.) / Delta, 0., 312.)
            : FMath::Clamp((Distance - 230.) * 2.1, 0., 570.) - FMath::Clamp((125. - Distance) * 2., 0., 150.);
        double Stride = 0.;
        if (!bAttacking && Progress >= 1. && FMath::Abs(Speed) > (bPursue ? 0. : 2.))
        {
            const FVector Step = Heading * (FMath::Min(Speed, Rig ? 312. : 570.) * Delta);
            if (PlaceStep(Owner, Feet, Step) || PlaceStep(Owner, Feet, Step.RotateAngleAxis(57., FVector::UpVector))
                || PlaceStep(Owner, Feet, Step.RotateAngleAxis(-57., FVector::UpVector)))
            {
                Stride = FMath::Min(1., FMath::Abs(Speed) / 260.);
            }
        }
        // Static study mesh. Keep the foot pivot grounded and confine motion to a small weight shift.
        // The torso twists independently of the facing used to steer the feet.
        const double Yaw = Rig ? Rig->Facing : Body.GetComponentRotation().Yaw;
        const double Turn = FMath::FindDeltaAngleDegrees(Yaw, Heading.Rotation().Yaw);
        const double MaxTurn = (bAttacking ? 990. : 205.) * Delta;
        const double Facing = Heading.IsNearlyZero() ? Yaw : Yaw + FMath::Clamp(Turn, -MaxTurn, MaxTurn);
        if (Rig)
        {
            const FVector Travel = Feet - Rig->Ground;
            Rig->Ground = Feet;
            Rig->Facing = Facing;
            Pose(*Rig, Owner, Age, Delta, Travel);
            return;
        }
        const double Pitch = -13. * (1. - Progress) - 2.1 * Stride;
        const double Roll = Stride * 1.05 * FMath::Sin(11. * Age);
        Body.SetWorldLocationAndRotation(Feet, FRotator(Pitch, Facing, Roll));
    }
}

// The dungeon pawn owns navigation. Only update the visual pose from its capsule.
void UHighlandWalkerBody::TickComponent(float Dt,ELevelTick TickType,FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt,TickType,Fn);
    AActor* Pawn=GetOwner();
    if (!Pawn || Parts.Num()!=8 || Dt<=0.f) return;
    StrikeAge=FMath::Min(2.,StrikeAge+Dt);
    if (bGuard)
    {
        HitAge+=Dt;
        if (CastChecked<AWarlockStoryTestEnemy>(Pawn)->GetState()==EWarlockStoryTestEnemyState::Defeated)
        {
            FallAge+=Dt;
            StrikeAge=2.;
        }
    }
    const FVector Next=Pawn->GetActorLocation()-FVector(0,0,GroundDepth);
    const FVector Travel=Next-Ground;
    Ground=Next;
    Facing=Pawn->GetActorRotation().Yaw;
    HighlandServant::Pose(*this,*Pawn,bGuard ? 2. : Pawn->GetGameTimeSinceCreation(),Dt,Travel);
    if (FallAge>=.75) SetComponentTickEnabled(false);
}
