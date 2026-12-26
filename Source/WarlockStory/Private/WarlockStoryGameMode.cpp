#include "WarlockStoryGameMode.h"

#include "WarlockStoryCharacter.h"
#include "WarlockStoryHUD.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryPlayerController.h"

AWarlockStoryGameMode::AWarlockStoryGameMode()
{
    DefaultPawnClass = AWarlockStoryCharacter::StaticClass();
    HUDClass = AWarlockStoryHUD::StaticClass();
    PlayerStateClass = AWarlockStoryPlayerState::StaticClass();
    PlayerControllerClass = AWarlockStoryPlayerController::StaticClass();
}

void AWarlockStoryGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);
    if (AWarlockStoryPlayerController::IsArcanePracticeWorld(this))
    {
        if (auto* State = NewPlayer->GetPlayerState<AWarlockStoryPlayerState>())
        {
            State->SetPracticeEntity(TEXT("UnboundVoid"));
        }
    }
}
