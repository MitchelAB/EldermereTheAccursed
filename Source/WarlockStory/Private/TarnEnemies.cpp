#include "TarnEnemies.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HighlandMagicComponent.h"
#include "WarlockStoryEnemyDefinition.h"
#include "WarlockStoryTestEnemy.h"

namespace TarnEnemies
{
    static bool Enabled(UWorld& World)
    {
        return UHighlandMagicComponent::Enabled(&World) && World.GetMapName()==TEXT("L_TarnTrail_WP")
            && FParse::Param(FCommandLine::Get(),TEXT("TarnAdventure"));
    }

    bool IsPatroller(const AWarlockStoryTestEnemy& Enemy)
    {
        return Enemy.ActorHasTag(TEXT("TarnHostile")) && Enabled(*Enemy.GetWorld());
    }

    AWarlockStoryTestEnemy* Spawn(UWorld& World,FVector Ground,bool bScarred)
    {
        if (!Enabled(World) || Ground.ContainsNaN()) return nullptr;
        FHitResult Floor;
        const FVector Sweep(0,0,700);
        if (!World.LineTraceSingleByChannel(Floor,Ground+Sweep,Ground-Sweep,ECC_Visibility)
            || Floor.bStartPenetrating || Floor.ImpactNormal.Z<.72 || !Floor.GetActor() || Floor.GetActor()->IsA<APawn>())
            return nullptr;

        auto* Template=LoadObject<UWarlockStoryEnemyDefinition>(nullptr,
            TEXT("/Game/WarlockStory/Dev/DA_PracticeCorruptedBeast.DA_PracticeCorruptedBeast"));
        if (!Template || !Template->BodyMesh) return nullptr;
        const FTransform Transform(FRotator(0,90,0),Floor.ImpactPoint+FVector(0,0,98));
        auto* Enemy=World.SpawnActorDeferred<AWarlockStoryTestEnemy>(AWarlockStoryTestEnemy::StaticClass(),
            Transform,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
        if (!Enemy) return nullptr;
        // A private copy protects the boss and every other encounter using the shared asset.
        auto* Study=DuplicateObject<UWarlockStoryEnemyDefinition>(Template,Enemy);
        Study->SetFlags(RF_Transient);
        Study->Health=60.f;
        Study->MoveSpeed=265.f;
        Study->AggroRange=1050.f;
        Study->LeashRange=1550.f;
        Study->AttackRange=144.f;
        Study->AttackDamage=8.f;
        Study->AttackInterval=1.18f;
        Study->DamageResistances.Reset();
        Enemy->ConfigureEncounter(*Study);
        Enemy->Tags.AddUnique(TEXT("TarnHostile"));
        if (bScarred) Enemy->Tags.AddUnique(TEXT("TarnScarred"));
        Enemy->GetCharacterMovement()->bRunPhysicsWithNoController=true;
        Enemy->FinishSpawning(Transform);
        return IsValid(Enemy) ? Enemy : nullptr;
    }
}
