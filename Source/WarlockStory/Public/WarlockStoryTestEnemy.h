#pragma once

#include "GameFramework/Character.h"
#include "WarlockStoryTestEnemy.generated.h"

class AWarlockStoryCharacter;
class UStaticMeshComponent;
class UTextRenderComponent;
class UWarlockStoryEnemyDefinition;

UENUM(BlueprintType)
enum class EWarlockStoryTestEnemyState : uint8
{
    Idle,
    Pursuing,
    Attacking,
    Returning,
    Defeated
};

UCLASS()
class WARLOCKSTORY_API AWarlockStoryTestEnemy : public ACharacter
{
    GENERATED_BODY()

public:
    AWarlockStoryTestEnemy();

    UFUNCTION(BlueprintPure, Category = "Enemy")
    float GetHealth() const { return Health; }

    UFUNCTION(BlueprintPure, Category = "Enemy")
    EWarlockStoryTestEnemyState GetState() const { return State; }
    void ApplyRoot(float Seconds);
    void ApplyMagicSuppression(float Seconds);
    void BecomePracticeCaster();
    bool IsRooted() const;
    bool IsMagicSuppressed() const;
    void ConfigureEncounter(UWarlockStoryEnemyDefinition& Encounter);

    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;

protected:
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    AWarlockStoryCharacter* FindTarget() const;
    bool CanSee(const APawn& Candidate) const;
    bool IsLivingTarget(const APawn& Candidate) const;
    void RequestMove(const FVector& Destination, double Now);
    void StopMoving();
    void SetState(EWarlockStoryTestEnemyState NewState);

    UFUNCTION()
    void UpdatePresentation();

    UFUNCTION()
    void ApplyEncounterPresentation();

    UPROPERTY(ReplicatedUsing = UpdatePresentation)
    bool bPracticeCaster = false;

    UPROPERTY(ReplicatedUsing = UpdatePresentation)
    bool bMagicSuppressed = false;

    UPROPERTY(ReplicatedUsing = UpdatePresentation)
    bool bRooted = false;

    UPROPERTY(EditDefaultsOnly, Category = "Enemy")
    TSoftObjectPtr<UWarlockStoryEnemyDefinition> DefinitionAsset;

    UPROPERTY(Transient)
    TObjectPtr<UWarlockStoryEnemyDefinition> Definition;

    UPROPERTY(ReplicatedUsing = ApplyEncounterPresentation)
    TObjectPtr<UWarlockStoryEnemyDefinition> EncounterDefinition;

    UPROPERTY(VisibleAnywhere, Category = "Enemy")
    TObjectPtr<UStaticMeshComponent> Body;

    UPROPERTY(VisibleAnywhere, Category = "Enemy")
    TObjectPtr<UTextRenderComponent> Sign;

    UPROPERTY(ReplicatedUsing = UpdatePresentation)
    float Health = 0.0f;

    UPROPERTY(ReplicatedUsing = UpdatePresentation)
    EWarlockStoryTestEnemyState State = EWarlockStoryTestEnemyState::Idle;

    TWeakObjectPtr<APawn> Target;
    FVector Home = FVector::ZeroVector;
    FVector LastSeenPosition = FVector::ZeroVector;
    FVector PathDestination = FVector::ZeroVector;
    double LastSeenTime = 0.0;
    double NextPathRequest = 0.0;
    double NextSenseTime = 0.0;
    double NextAttackTime = 0.0;
    // Only the isolated Tarn encounter uses a committed swing.
    TWeakObjectPtr<APawn> SwingTarget;
    double ImpactAt = 0.;
    double RecoveryEnds = 0.;
    UPROPERTY(Transient)
    TObjectPtr<class UTarnBeastMotion> BeastMotion;
    double RootEndsAt = 0.0;
    double SuppressionEndsAt = 0.0;
};
