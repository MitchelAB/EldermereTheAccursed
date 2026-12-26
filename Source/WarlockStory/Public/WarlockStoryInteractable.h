#pragma once

#include "UObject/Interface.h"
#include "WarlockStoryInteractable.generated.h"

class APawn;

UINTERFACE(BlueprintType)
class WARLOCKSTORY_API UWarlockStoryInteractable : public UInterface
{
    GENERATED_BODY()
};

class WARLOCKSTORY_API IWarlockStoryInteractable
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
    FText GetInteractionPrompt() const;

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, BlueprintAuthorityOnly, Category = "Interaction")
    void Interact(APawn* InstigatorPawn);
};
