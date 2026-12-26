#pragma once

#include "GameFramework/Character.h"
#include "Engine/NetSerialization.h"
#include "WarlockStoryCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UWarlockStoryResourcesComponent;
class UWarlockStorySpellcastingComponent;
struct FInputActionValue;

UCLASS()
class WARLOCKSTORY_API AWarlockStoryCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    explicit AWarlockStoryCharacter(const FObjectInitializer& ObjectInitializer);
    virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
        AController* EventInstigator, AActor* DamageCauser) override;

    UWarlockStoryResourcesComponent* GetResources() const { return Resources; }
    UWarlockStorySpellcastingComponent* GetSpellcasting() const { return Spellcasting; }
    const UCameraComponent* GetFirstPersonCamera() const { return FirstPersonCamera; }
    AActor* FindInteractionTarget() const;

protected:
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual void NotifyControllerChanged() override;

private:
    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void StartSprint();
    void StopSprint();
    void StartCrouch();
    void StopCrouch();
    void Interact();
    void TryInteractOnAuthority(AActor* ExpectedTarget);
    void Dodge();
    void TryDodgeOnAuthority(FVector Direction);
    void OpenSpellLoadout();

    UFUNCTION(Server, Reliable)
    void ServerDodge(FVector_NetQuantizeNormal Direction);

    UFUNCTION(Server, Reliable)
    void ServerInteract(AActor* ExpectedTarget);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resources", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UWarlockStoryResourcesComponent> Resources;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spells", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UWarlockStorySpellcastingComponent> Spellcasting;

    UPROPERTY(EditDefaultsOnly, Category = "Interaction", meta = (ClampMin = "1"))
    float InteractionRange = 250.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UCameraComponent> FirstPersonCamera;

    UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "0"))
    float WalkSpeed = 420.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Movement", meta = (ClampMin = "0"))
    float CrouchSpeed = 210.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Movement|Dodge", meta = (ClampMin = "1", Units = "cm/s"))
    float DodgeSpeed = 1500.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Movement|Dodge", meta = (ClampMin = "0.05", Units = "s"))
    float DodgeDuration = 0.18f;

    UPROPERTY(EditDefaultsOnly, Category = "Movement|Dodge", meta = (ClampMin = "0.05", Units = "s"))
    float DodgeCooldown = 0.85f;

    double NextDodgeTime = 0.0;

    UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "0"))
    float LookSensitivity = 1.0f;

    UPROPERTY()
    TObjectPtr<UInputMappingContext> KeyboardMapping;

    UPROPERTY()
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY()
    TObjectPtr<UInputAction> LookAction;

    UPROPERTY()
    TObjectPtr<UInputAction> SprintAction;

    UPROPERTY()
    TObjectPtr<UInputAction> JumpAction;

    UPROPERTY()
    TObjectPtr<UInputAction> CrouchAction;

    UPROPERTY()
    TObjectPtr<UInputAction> InteractAction;

    UPROPERTY()
    TObjectPtr<UInputAction> DodgeAction;

    UPROPERTY()
    TObjectPtr<UInputAction> CastPrimaryAction;

    UPROPERTY()
    TObjectPtr<UInputAction> CastRightHandAction;

    UPROPERTY()
    TObjectPtr<UInputAction> CastAbilityOneAction;

    UPROPERTY()
    TObjectPtr<UInputAction> CastAbilityTwoAction;

    UPROPERTY()
    TObjectPtr<UInputAction> OpenSpellLoadoutAction;
};
