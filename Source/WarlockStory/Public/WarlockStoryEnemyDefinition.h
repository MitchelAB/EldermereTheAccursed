#pragma once

#include "Engine/DataAsset.h"
#include "GameFramework/DamageType.h"
#include "WarlockStoryEnemyDefinition.generated.h"

class UStaticMesh;

UCLASS(BlueprintType)
class WARLOCKSTORY_API UWarlockStoryEnemyDefinition : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "1"))
    float Health = 120.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "1"))
    float MoveSpeed = 240.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "1"))
    float AggroRange = 480.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "1"))
    float LeashRange = 680.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "1"))
    float AttackRange = 135.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0"))
    float AttackDamage = 12.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0.1"))
    float AttackInterval = 0.85f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0", Units = "s"))
    float SightMemorySeconds = 2.5f;

    // Fractions keyed by the incoming Unreal damage type. Missing types use full damage.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy", meta = (ClampMin = "0", ClampMax = "1"))
    TMap<TSubclassOf<UDamageType>, float> DamageResistances;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
    FText DisplayName;

    // Optional floor-pivoted fixture mesh. The capsule still owns gameplay collision.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation")
    TObjectPtr<UStaticMesh> BodyMesh;
};

UCLASS()
class WARLOCKSTORY_API UWarlockStoryFixturePulseDamageType : public UDamageType
{
    GENERATED_BODY()
};
