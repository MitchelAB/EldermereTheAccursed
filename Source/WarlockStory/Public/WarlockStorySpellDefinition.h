#pragma once

#include "Engine/DataAsset.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStorySpellDefinition.generated.h"

class UDamageType;
class UStaticMesh;
class AWarlockStoryUndeadMinion;

UENUM(BlueprintType)
enum class EWarlockStorySpellTargeting : uint8
{
    SingleHit,
    ImpactArea,
    PhysicsPush,
    PhysicsGrab,
    Summon,
    CasterArea,
    Self,
    Projectile,
    GravitationalPull
};

UENUM(BlueprintType)
enum class EWarlockStorySpellEffect : uint8
{
    Damage,
    RiftPull,
    Nullify,
    Root,
    Empower
};
UCLASS(BlueprintType)
class WARLOCKSTORY_API UWarlockStorySpellDefinition : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell")
    FText Description;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Access")
    FName CatalogueId;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Access")
    EWarlockStoryMagicSchool School = EWarlockStoryMagicSchool::Fixture;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Access")
    bool bRequiresPrimaryAffinity = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Access")
    FName RequiredEntityId;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Access")
    FName UltimateId;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Access")
    bool bPracticeOnly = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Access")
    bool bEquipmentOnly = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell", meta = (ClampMin = "0"))
    float ManaCost = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell", meta = (ClampMin = "0.05", Units = "s"))
    float CooldownSeconds = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell", meta = (ClampMin = "0", Units = "s"))
    float ChargeSeconds = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Hit", meta = (ClampMin = "1", Units = "cm"))
    float Range = 1200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Hit")
    EWarlockStorySpellTargeting Targeting = EWarlockStorySpellTargeting::SingleHit;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Hit",
        meta = (ClampMin = "1", Units = "cm/s", EditCondition = "Targeting == EWarlockStorySpellTargeting::Projectile", EditConditionHides))
    float ProjectileSpeed = 1200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Hit",
        meta = (ClampMin = "1", Units = "cm", EditCondition = "Targeting == EWarlockStorySpellTargeting::Projectile", EditConditionHides))
    float ProjectileRadius = 5.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Hit",
        meta = (ClampMin = "1", Units = "cm"))
    float AreaRadius = 325.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Hit",
        meta = (ClampMin = "1", Units = "cm/s", EditCondition = "Targeting == EWarlockStorySpellTargeting::PhysicsPush", EditConditionHides))
    float PushSpeed = 420.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Hit",
        meta = (ClampMin = "100", ClampMax = "400", Units = "cm", EditCondition = "Targeting == EWarlockStorySpellTargeting::PhysicsGrab", EditConditionHides))
    float HoldDistance = 185.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Hit",
        meta = (ClampMin = "1", Units = "cm/s", EditCondition = "Targeting == EWarlockStorySpellTargeting::PhysicsGrab", EditConditionHides))
    float ThrowSpeed = 850.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Summon",
        meta = (EditCondition = "Targeting == EWarlockStorySpellTargeting::Summon", EditConditionHides))
    TSubclassOf<AWarlockStoryUndeadMinion> SummonClass;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Summon",
        meta = (ClampMin = "0", Units = "s", EditCondition = "Targeting == EWarlockStorySpellTargeting::Summon", EditConditionHides))
    float SummonLifetime = 35.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Summon", meta = (ClampMin = "1", ClampMax = "5"))
    int32 SummonCount = 1;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Summon")
    bool bBloodConstruct = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Hit", meta = (ClampMin = "0"))
    float Damage = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Hit")
    TSubclassOf<UDamageType> DamageType;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Effect")
    EWarlockStorySpellEffect Effect = EWarlockStorySpellEffect::Damage;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Effect", meta = (ClampMin = "0", Units = "s"))
    float EffectDuration = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Effect", meta = (ClampMin = "0"))
    float EffectStrength = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Effect", meta = (ClampMin = "0", ClampMax = "1"))
    float HealthFromDamage = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Effect", meta = (ClampMin = "0", ClampMax = "1"))
    float ManaFromDamage = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Presentation")
    FColor TracerColor = FColor::Cyan;

    // Presentation only. This does not change the spell's gameplay school.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Presentation")
    EWarlockStoryMagicSchool EffectSchool = EWarlockStoryMagicSchool::Fixture;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Presentation")
    FName ImpactSystem;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spell|Presentation",
        meta = (EditCondition = "Targeting == EWarlockStorySpellTargeting::Projectile", EditConditionHides))
    TSoftObjectPtr<UStaticMesh> ProjectileMesh;
};
