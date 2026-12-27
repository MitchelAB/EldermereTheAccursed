#pragma once

#include "CoreMinimal.h"

class UNiagaraComponent;
class UNiagaraSystem;
class USceneComponent;
enum class EWarlockStoryMagicSchool : uint8;

namespace WarlockStoryNiagaraFx
{
    // Presentation assets only. These lookups do not grant spells or imply a successful cast.
    UNiagaraSystem* SchoolSystem(UObject& Context, EWarlockStoryMagicSchool School, bool bImpact = false);
    FVector2D SchoolSize(EWarlockStoryMagicSchool School, bool bImpact = false);
    UNiagaraSystem* FlightSystem(UObject& Context, EWarlockStoryMagicSchool School);
    FVector2D FlightSize(EWarlockStoryMagicSchool School);
    UNiagaraSystem* Load(UObject& Context, const TCHAR* Name);
    UNiagaraSystem* LoadSpellImpact(UObject& Context, EWarlockStoryMagicSchool School);

    UNiagaraComponent* Play(UObject& Context, const TCHAR* Name, const FVector& Location,
        const FRotator& Rotation, float Scale, USceneComponent* Follow = nullptr);

    void PlaySpellImpact(UObject& Context, EWarlockStoryMagicSchool School,
        const FVector& Location, const FVector& Direction, float AreaRadius);
}
