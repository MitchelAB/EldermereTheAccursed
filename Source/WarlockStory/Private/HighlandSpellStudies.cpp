#include "HighlandSpellStudies.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/DamageType.h"
#include "HighlandMagicComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryNiagaraFx.h"
#include "WarlockStoryTargetDummy.h"

namespace HighlandSpellStudies
{
    namespace
    {
        const FName PracticeTag(TEXT("HighlandSpellTarget"));
        const FName WaveTag(TEXT("HighlandSpellWave"));
        // Provisional scale and timing for this study only, in cm and seconds.
        constexpr double PulseRadius = 490.;
        constexpr float PulseDuration = .45f;
        constexpr float PulseDamage = 40.f;
        constexpr double PushRange = 750.;
        constexpr double PushCosine = .73;

        bool Allowed(AActor& Caster)
        {
            const APawn* Player = Cast<APawn>(&Caster);
            return Player && Player->IsLocallyControlled() && Player->IsPlayerControlled()
                && Caster.HasAuthority() && UHighlandMagicComponent::Enabled(Caster.GetWorld());
        }

        bool OwnedTarget(const AActor& Caster, const AActor& Target)
        {
            return Target.GetOwner()==&Caster && Target.ActorHasTag(PracticeTag);
        }

        bool Visible(AActor& Caster, FVector Origin, AActor& Target)
        {
            FHitResult Hit;
            return !Caster.GetWorld()->LineTraceSingleByChannel(Hit, Origin, Target.GetActorLocation(),
                ECC_Visibility, FCollisionQueryParams(NAME_None,false,&Caster)) || Hit.GetActor()==&Target;
        }

        // A single actor owns the looping wave sprites. Its short lifetime bounds all
        // presentation work, including a cast with no targets or an interrupted study.
        void AnimateWave(AActor& Caster, FVector Origin, FVector Forward, bool Pulse, float MaxRadius, float Duration)
        {
            UWorld* World=Caster.GetWorld();
            const auto School=Pulse ? EWarlockStoryMagicSchool::Void : EWarlockStoryMagicSchool::Gravity;
            UNiagaraSystem* Asset=WarlockStoryNiagaraFx::SchoolSystem(Caster,School,true);
            if (!Asset) return;
            FActorSpawnParameters Params;
            Params.Owner=&Caster;
            Params.ObjectFlags|=RF_Transient;
            auto* Effect=World->SpawnActor<AActor>(Origin,FRotator::ZeroRotator,Params);
            if (!Effect) return;
            Effect->Tags.Add(WaveTag);
            constexpr float Step=1.f/30.f;
            Effect->SetLifeSpan(Duration+Step);
            const int32 Count=Pulse ? 12 : 5;
            TArray<TWeakObjectPtr<UNiagaraComponent>> Sprites;
            for (int32 I=0; I<Count; ++I)
            {
                auto* Sprite=NewObject<UNiagaraComponent>(Effect);
                Sprite->SetAutoActivate(false);
                Sprite->SetAsset(Asset);
                Sprite->SetWorldLocation(Origin);
                Sprite->SetVariableVec2(TEXT("User.HoldDiameter"),FVector2D(1.,1.));
                Sprite->RegisterComponent();
                Sprite->Activate(true);
                Sprites.Add(Sprite);
            }
            FTimerHandle Animation;
            World->GetTimerManager().SetTimer(Animation,FTimerDelegate::CreateWeakLambda(Effect,
                [Effect,Origin,Forward,Pulse,Duration,Sprites,MaxRadius]()
                {
                    const double T=FMath::Clamp(double(Effect->GetGameTimeSinceCreation()/Duration),0.,1.);
                    const double Radius=MaxRadius*T;
                    for (int32 I=0; I<Sprites.Num(); ++I)
                    {
                        auto* Sprite=Sprites[I].Get();
                        if (!Sprite) continue;
                        const double Angle=Pulse ? 360.*I/Sprites.Num() : (I-2.)*15.;
                        const FVector Ray=Forward.RotateAngleAxis(Angle,FVector::UpVector);
                        const double Size=(Pulse ? 1. : .72)*FMath::Min(1.,(1.-T)*4.)*Radius;
                        Sprite->SetWorldLocation(Origin+Ray*Radius-FVector(0,0,Pulse ? 50. : 20.));
                        Sprite->SetVariableVec2(TEXT("User.HoldDiameter"),FVector2D(Size*.73,Size*.35));
                    }
                }),Step,true);
        }

        void ClearTargets(AActor& Caster)
        {
            TArray<AActor*> Targets;
            UGameplayStatics::GetAllActorsWithTag(&Caster,PracticeTag,Targets);
            for (AActor* Target : Targets)
                if (IsValid(Target) && OwnedTarget(Caster,*Target)) Target->Destroy();
        }
    }

    void SpawnTargets(AActor& Caster)
    {
        if (!Allowed(Caster)) return;
        UWorld* World=Caster.GetWorld();
        const FVector Origin=Caster.GetActorLocation();
        const FRotator Facing(0.,CastChecked<APawn>(&Caster)->GetControlRotation().Yaw,0.);
        const FVector Forward=Facing.Vector();
        const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
        auto* Straw=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/WarlockStory/Dev/ArcaneKit/SM_ArcaneStrawTarget.SM_ArcaneStrawTarget"));
        auto* Stone=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/WarlockStory/Dev/ArcaneKit/SM_ArcaneDebris.SM_ArcaneDebris"));
        if (!Straw || !Stone) return;
        ClearTargets(Caster);
        FActorSpawnParameters Params;
        Params.Owner=&Caster;
        Params.ObjectFlags|=RF_Transient;
        const FCollisionQueryParams Query(NAME_None,false,&Caster);
        for (int32 Side : {0,-1,1})
        {
            const FVector Point=Origin+Forward*(Side ? 225. : 335.)+Right*(Side*105.);
            FHitResult Ground;
            if (!World->LineTraceSingleByChannel(Ground,Point+FVector(0,0,70),Point-FVector(0,0,280),
                    ECC_Visibility,Query) || Ground.ImpactNormal.Z<.74 ||
                World->LineTraceTestByChannel(Origin,Ground.ImpactPoint+FVector(0,0,80),ECC_Visibility,Query)) continue;
            if (!Side)
            {
                auto* Dummy=World->SpawnActor<AWarlockStoryTargetDummy>(Ground.ImpactPoint+FVector(0,0,85),
                    (-Forward).Rotation(),Params);
                if (!Dummy) continue;
                Dummy->Tags.Add(PracticeTag);
                // Retain the existing reliable hit box and visible fixture health.
                Dummy->FindComponentByClass<UStaticMeshComponent>()->SetVisibility(false);
                auto* Figure=NewObject<UStaticMeshComponent>(Dummy);
                Figure->SetupAttachment(Dummy->GetRootComponent());
                Figure->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Figure->SetStaticMesh(Straw);
                const auto Bounds=Straw->GetBounds();
                const double Scale=85./FMath::Max(1.,double(Bounds.BoxExtent.Z));
                Figure->SetRelativeScale3D(FVector(Scale));
                Figure->SetRelativeLocation(FVector(0,0,-Bounds.Origin.Z*Scale));
                Figure->RegisterComponent();
            }
            else
            {
                auto* Prop=World->SpawnActor<AStaticMeshActor>(Ground.ImpactPoint+FVector(0,0,60),Facing,Params);
                if (!Prop) continue;
                Prop->Tags.Add(PracticeTag);
                auto* Body=Prop->GetStaticMeshComponent();
                Body->SetMobility(EComponentMobility::Movable);
                Body->SetStaticMesh(Stone);
                Body->SetCollisionProfileName(TEXT("PhysicsActor"));
                Body->SetSimulatePhysics(true);
                Body->SetMassOverrideInKg(NAME_None, Side<0 ? 16.f : 36.f);
            }
        }
    }

    void Wave(AActor& Caster, FVector Origin, FVector Forward, bool Pulse, float Radius, float Duration)
    {
        if (Allowed(Caster) && Radius>0.f && Duration>0.f)
            AnimateWave(Caster,Origin,Forward,Pulse,Radius,Duration);
    }

    void CastPulse(AActor& Caster)
    {
        if (!Allowed(Caster)) return;
        UWorld* World=Caster.GetWorld();
        const FVector Origin=Caster.GetActorLocation();
        Wave(Caster,Origin,FVector::ForwardVector,true,PulseRadius,PulseDuration);
        // Each dummy receives at most one hit per wave. A replacement dummy created
        // during propagation cannot inherit the previous fixture's pending damage.
        for (auto* Dummy : TActorRange<AWarlockStoryTargetDummy>(World))
        {
            if (!OwnedTarget(Caster,*Dummy)) continue;
            const double Range=FVector::Distance(Origin,Dummy->GetActorLocation());
            if (Range>PulseRadius) continue;
            FTimerHandle Hit;
            World->GetTimerManager().SetTimer(Hit,FTimerDelegate::CreateWeakLambda(Dummy,
                [Origin,Dummy,Source=TWeakObjectPtr<AActor>(&Caster)]()
                {
                    AActor* Owner=Source.Get();
                    if (!Owner || !Allowed(*Owner) || !OwnedTarget(*Owner,*Dummy) ||
                        FVector::Distance(Origin,Dummy->GetActorLocation())>PulseRadius ||
                        !Visible(*Owner,Origin,*Dummy)) return;
                    UGameplayStatics::ApplyDamage(Dummy,PulseDamage,CastChecked<APawn>(Owner)->GetController(),
                        Owner,UDamageType::StaticClass());
                }),FMath::Max(.01f,float(PulseDuration*Range/PulseRadius)),false);
        }
    }

    void CastRepulsion(AActor& Caster)
    {
        if (!Allowed(Caster)) return;
        const FVector Origin=Caster.GetActorLocation();
        const FVector Forward=CastChecked<APawn>(&Caster)->GetControlRotation().Vector();
        Wave(Caster,Origin,Forward,false,PushRange,.30f);
        TArray<AActor*> Targets;
        UGameplayStatics::GetAllActorsWithTag(&Caster,PracticeTag,Targets);
        for (AActor* Actor : Targets)
        {
            auto* Prop=Cast<AStaticMeshActor>(Actor);
            if (!Prop || !OwnedTarget(Caster,*Prop)) continue;
            const FVector Delta=Prop->GetActorLocation()-Origin;
            if (Delta.Size()>PushRange || FVector::DotProduct(Forward,Delta.GetSafeNormal())<PushCosine ||
                !Visible(Caster,Origin,*Prop)) continue;
            auto* Body=Prop->GetStaticMeshComponent();
            if (!Body->IsSimulatingPhysics() || Body->GetMass()>80.f) continue;
            const FVector Direction=(Delta.GetSafeNormal2D()+FVector::UpVector*.32).GetSafeNormal();
            const double Speed=FMath::Clamp(16000./FMath::Max(1.f,Body->GetMass()),220.,900.);
            Body->AddImpulse(Direction*Speed,NAME_None,true);
            WarlockStoryNiagaraFx::Play(Caster,TEXT("NS_GravityThrow"),Prop->GetActorLocation(),
                FRotationMatrix::MakeFromZ(Direction).Rotator(),.75f);
        }
    }
}
