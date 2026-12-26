#pragma once

#include "CoreMinimal.h"

class UNiagaraComponent;
class UNiagaraSystem;
class USceneComponent;
enum class EWarlockStoryMagicSchool : uint8;

namespace WarlockStoryNiagaraFx
{
    UNiagaraSystem* Load(UObject& Context, const TCHAR* Name);
    UNiagaraSystem* LoadSpellImpact(UObject& Context, EWarlockStoryMagicSchool School);

    UNiagaraComponent* Play(UObject& Context, const TCHAR* Name, const FVector& Location,
        const FRotator& Rotation, float Scale, USceneComponent* Follow = nullptr);

    void PlaySpellImpact(UObject& Context, EWarlockStoryMagicSchool School,
        const FVector& Location, const FVector& Direction, float AreaRadius);
}
