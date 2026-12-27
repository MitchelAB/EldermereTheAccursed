#pragma once
#include "Components/ActorComponent.h"
#include "TarnBeastMotion.generated.h"

class UAnimSequence;
class ACharacter;

// Local presentation only. The enemy remains responsible for impact and target validity.
UCLASS(Transient)
class UTarnBeastMotion final : public UActorComponent
{
    GENERATED_BODY()
public:
    UTarnBeastMotion();
    static UTarnBeastMotion* Install(ACharacter& Enemy);
    void Strike();
    void Collapse();
    virtual void TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Tick) override;
private:
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> Clips;
    UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> Rig;
    enum class EPose : uint8 { Idle, Run, Attack, Death, None };
    EPose Current=EPose::None;
    void Play(EPose Pose,bool Loop);
};
