#include "WarlockStoryNiagaraFx.h"

#include "Engine/World.h"
#include "Misc/App.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "WarlockStoryAncientEntity.h"

UNiagaraSystem* WarlockStoryNiagaraFx::Load(UObject& Context, const TCHAR* Name)
{
    UWorld* World = Context.GetWorld();
    if (!Name || !World || World->GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender())
    {
        return nullptr;
    }
    const FString Path = FString::Printf(TEXT("/Game/WarlockStory/Dev/Effects/Niagara/%s.%s"), Name, Name);
    return TSoftObjectPtr<UNiagaraSystem>(FSoftObjectPath(Path)).LoadSynchronous();
}

namespace
{
    const TCHAR* FindImpactName(EWarlockStoryMagicSchool School)
    {
        switch (School)
        {
        case EWarlockStoryMagicSchool::Void: return TEXT("NS_VoidRift");
        case EWarlockStoryMagicSchool::Necromancy: return TEXT("NS_NecromancyMist");
        case EWarlockStoryMagicSchool::Blood: return TEXT("NS_BloodTendrils");
        case EWarlockStoryMagicSchool::Gravity: return TEXT("NS_GravityGrab");
        case EWarlockStoryMagicSchool::Shadow: return TEXT("NS_ShadowSmoke");
        case EWarlockStoryMagicSchool::Soul: return TEXT("NS_SoulWisps");
        default: return nullptr;
        }
    }
}

UNiagaraSystem* WarlockStoryNiagaraFx::LoadSpellImpact(UObject& Context, EWarlockStoryMagicSchool School)
{
    return Load(Context, FindImpactName(School));
}

UNiagaraComponent* WarlockStoryNiagaraFx::Play(UObject& Context, const TCHAR* Name, const FVector& Location,
    const FRotator& Rotation, float Scale, USceneComponent* Follow)
{
    UNiagaraSystem* System = Load(Context, Name);
    if (!System)
    {
        return nullptr;
    }
    if (Follow)
    {
        return UNiagaraFunctionLibrary::SpawnSystemAttached(System, Follow, NAME_None, FVector::ZeroVector,
            FRotator::ZeroRotator, FVector(Scale), EAttachLocation::KeepRelativeOffset, true,
            ENCPoolMethod::None, true, false);
    }
    return UNiagaraFunctionLibrary::SpawnSystemAtLocation(&Context, System, Location, Rotation,
        FVector(Scale), true, true);
}

void WarlockStoryNiagaraFx::PlaySpellImpact(UObject& Context, EWarlockStoryMagicSchool School,
    const FVector& Location, const FVector& Direction, float AreaRadius)
{
    const float Scale = AreaRadius > 0.0f ? FMath::Clamp(AreaRadius / 170.0f, 1.0f, 2.2f) : 0.85f;
    Play(Context, FindImpactName(School), Location - Direction * 6.0,
        FRotationMatrix::MakeFromZ(-Direction).Rotator(), Scale);
}
