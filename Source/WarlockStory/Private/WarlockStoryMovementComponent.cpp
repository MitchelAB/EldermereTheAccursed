#include "WarlockStoryMovementComponent.h"

#include "GameFramework/Character.h"

namespace
{
    class FWarlockStorySavedMove final : public FSavedMove_Character
    {
        using Super = FSavedMove_Character;

    public:
        virtual void Clear() override
        {
            Super::Clear();
            bSavedSprintRequest = false;
        }

        virtual uint8 GetCompressedFlags() const override
        {
            uint8 Flags = Super::GetCompressedFlags();
            if (bSavedSprintRequest)
            {
                Flags |= FLAG_Custom_0;
            }
            return Flags;
        }

        virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const override
        {
            const auto& NextMove = static_cast<const FWarlockStorySavedMove&>(*NewMove);
            return bSavedSprintRequest == NextMove.bSavedSprintRequest
                && Super::CanCombineWith(NewMove, Character, MaxDelta);
        }

        virtual void SetMoveFor(ACharacter* Character, float InDeltaTime, const FVector& Accel,
            FNetworkPredictionData_Client_Character& ClientData) override
        {
            Super::SetMoveFor(Character, InDeltaTime, Accel, ClientData);
            bSavedSprintRequest = CastChecked<UWarlockStoryMovementComponent>(
                Character->GetCharacterMovement())->IsSprintRequested();
        }

        virtual void PrepMoveFor(ACharacter* Character) override
        {
            Super::PrepMoveFor(Character);
            CastChecked<UWarlockStoryMovementComponent>(
                Character->GetCharacterMovement())->SetSprintRequested(bSavedSprintRequest);
        }

    private:
        bool bSavedSprintRequest = false;
    };

    class FWarlockStoryClientPrediction final : public FNetworkPredictionData_Client_Character
    {
    public:
        explicit FWarlockStoryClientPrediction(const UCharacterMovementComponent& Movement)
            : FNetworkPredictionData_Client_Character(Movement)
        {
        }

        virtual FSavedMovePtr AllocateNewMove() override
        {
            return MakeShared<FWarlockStorySavedMove>();
        }
    };
}

float UWarlockStoryMovementComponent::GetMaxSpeed() const
{
    if (bSprintRequested && !IsCrouching() && (IsMovingOnGround() || IsFalling()))
    {
        return SprintSpeed;
    }
    return Super::GetMaxSpeed();
}

FNetworkPredictionData_Client* UWarlockStoryMovementComponent::GetPredictionData_Client() const
{
    if (!ClientPredictionData)
    {
        auto* Movement = const_cast<UWarlockStoryMovementComponent*>(this);
        Movement->ClientPredictionData = new FWarlockStoryClientPrediction(*this);
    }
    return ClientPredictionData;
}

void UWarlockStoryMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
    Super::UpdateFromCompressedFlags(Flags);
    bSprintRequested = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
}

bool UWarlockStoryMovementComponent::ClientUpdatePositionAfterServerUpdate()
{
    // Replayed moves each restore their saved request. Keep the live input for the next new move.
    const bool bLiveRequest = bSprintRequested;
    const bool bUpdated = Super::ClientUpdatePositionAfterServerUpdate();
    bSprintRequested = bLiveRequest;
    return bUpdated;
}
