#pragma once

#include "GameFramework/GameModeBase.h"
#include "WarlockStoryGameMode.generated.h"

UCLASS()
class WARLOCKSTORY_API AWarlockStoryGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AWarlockStoryGameMode();
    virtual void PostLogin(APlayerController* NewPlayer) override;
};
