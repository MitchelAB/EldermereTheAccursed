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

UNiagaraSystem* WarlockStoryNiagaraFx::SchoolSystem(UObject& Context, EWarlockStoryMagicSchool School, bool bImpact)
{
    const auto* Enum = StaticEnum<EWarlockStoryMagicSchool>();
    if (School == EWarlockStoryMagicSchool::Fixture || !Enum->IsValidEnumValue(int64(School))
        || (bImpact && School > EWarlockStoryMagicSchool::Blood))
    {
        return nullptr;
    }
    const FString Name = TEXT("NS_Vigil") + Enum->GetNameStringByValue(int64(School))
        + (bImpact ? TEXT("Impact") : TEXT(""));
    return Load(Context, *Name);
}

UNiagaraSystem* WarlockStoryNiagaraFx::FlightSystem(UObject& Context, EWarlockStoryMagicSchool School)
{
    using ESchool=EWarlockStoryMagicSchool;
    if (School==ESchool::Void) return Load(Context,TEXT("NS_VigilVoidFlight"));
    if (School==ESchool::Blood) return Load(Context,TEXT("NS_VigilBloodFlight"));
    if (School==ESchool::Shadow) return Load(Context,TEXT("NS_VigilShadowFlight"));
    if (School==ESchool::Soul) return Load(Context,TEXT("NS_VigilSoulFlight"));
    if (School==ESchool::Necromancy) return SchoolSystem(Context,School,true);
    return SchoolSystem(Context,School);
}

FVector2D WarlockStoryNiagaraFx::FlightSize(EWarlockStoryMagicSchool School)
{
    using ESchool=EWarlockStoryMagicSchool;
    if (School==ESchool::Void) return FVector2D(85,85);
    if (School==ESchool::Blood) return FVector2D(72,72);
    if (School==ESchool::Shadow) return FVector2D(108,108);
    if (School==ESchool::Soul) return FVector2D(94,94);
    return SchoolSize(School,School==ESchool::Necromancy);
}

FVector2D WarlockStoryNiagaraFx::SchoolSize(EWarlockStoryMagicSchool School, bool bImpact)
{
    if (bImpact) return FVector2D(114, 114);
    using ESchool = EWarlockStoryMagicSchool;
    switch (School)
    {
    case ESchool::Void: return FVector2D(135, 66);
    case ESchool::Blood: return FVector2D(155, 85);
    case ESchool::Soul: return FVector2D(140, 95);
    case ESchool::Shadow: return FVector2D(230, 105);
    case ESchool::Necromancy: return FVector2D(155, 195);
    default: return FVector2D(155, 155);
    }
}
