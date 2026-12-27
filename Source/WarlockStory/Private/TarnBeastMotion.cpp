#include "TarnBeastMotion.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"

UTarnBeastMotion::UTarnBeastMotion()
{
    PrimaryComponentTick.bCanEverTick=true;
}

UTarnBeastMotion* UTarnBeastMotion::Install(ACharacter& Enemy)
{
    const TCHAR* Base=TEXT("/Game/WarlockStory/Dev/Highland/Beast/");
    const TCHAR* Model=Enemy.ActorHasTag(TEXT("TarnScarred")) ? TEXT("SK_TarnScarred.SK_TarnScarred") : TEXT("SK_TarnBeast.SK_TarnBeast");
    USkeletalMesh* Mesh=LoadObject<USkeletalMesh>(nullptr,*(FString(Base)+Model));
    if (!Mesh || !Mesh->GetSkeleton()) return nullptr;
    auto* Motion=NewObject<UTarnBeastMotion>(&Enemy);
    for (const TCHAR* Name : {TEXT("Idle"),TEXT("Run"),TEXT("Attack"),TEXT("Death")})
    {
        const FString Path=FString::Printf(TEXT("%sAN_TarnBeast_%s.AN_TarnBeast_%s"),Base,Name,Name);
        auto* Clip=LoadObject<UAnimSequence>(nullptr,*Path);
        if (!Clip || Clip->GetSkeleton()!=Mesh->GetSkeleton()) return nullptr;
        Motion->Clips.Add(Clip);
    }
    Motion->Rig=Enemy.GetMesh();
    Motion->Rig->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Motion->Rig->SetSkeletalMesh(Mesh);
    Motion->Rig->SetRelativeLocation(FVector(0,0,-Enemy.GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
    Motion->Rig->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    Motion->RegisterComponent();
    Motion->Play(EPose::Idle,true);
    return Motion;
}

void UTarnBeastMotion::Play(EPose Pose,bool Loop)
{
    if (Pose==Current) return;
    Current=Pose;
    Rig->PlayAnimation(Clips[static_cast<int32>(Pose)],Loop);
    Rig->SetPlayRate(1.f);
}

void UTarnBeastMotion::Strike()
{
    Play(EPose::Attack,false);
}

void UTarnBeastMotion::Collapse()
{
    Play(EPose::Death,false);
    SetComponentTickEnabled(false);
}

void UTarnBeastMotion::TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Type,Tick);
    if (Current==EPose::Death) return;
    const float Speed=GetOwner()->GetVelocity().Size2D();
    if (Current==EPose::Attack && Rig->IsPlaying() && (Speed<10.f || Rig->GetPosition()<.82f)) return;
    if (Speed<10.f) Play(EPose::Idle,true);
    else
    {
        Play(EPose::Run,true);
        Rig->SetPlayRate(FMath::Clamp(Speed/265.f,.28f,1.35f));
    }
}
