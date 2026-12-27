#pragma once

#include "CoreMinimal.h"

class AActor;

// Base spell studies for the standalone outdoor viewer only. Training values are
// provisional. No campaign grants, mastery, corruption, entity variants or saves.
namespace HighlandSpellStudies
{
    // Presentation only. The caller owns access, cost and hit resolution.
    void Wave(AActor& Caster, FVector Origin, FVector Forward, bool Pulse, float Radius, float Duration);
    void CastPulse(AActor& Caster);
    void CastRepulsion(AActor& Caster);
    void SpawnTargets(AActor& Caster);
}
