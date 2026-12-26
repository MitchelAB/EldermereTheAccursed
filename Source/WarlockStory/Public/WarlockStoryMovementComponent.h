#pragma once

#include "GameFramework/CharacterMovementComponent.h"
#include "WarlockStoryMovementComponent.generated.h"

UCLASS()
class WARLOCKSTORY_API UWarlockStoryMovementComponent : public UCharacterMovementComponent
{
    GENERATED_BODY()

public:
    void SetSprintRequested(bool bRequested) { bSprintRequested = bRequested; }
    bool IsSprintRequested() const { return bSprintRequested; }

    virtual float GetMaxSpeed() const override;
    virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
    virtual void UpdateFromCompressedFlags(uint8 Flags) override;
    virtual bool ClientUpdatePositionAfterServerUpdate() override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character Movement: Walking", meta = (ClampMin = "0", Units = "cm/s"))
    float SprintSpeed = 650.0f;

private:
    bool bSprintRequested = false;
};
