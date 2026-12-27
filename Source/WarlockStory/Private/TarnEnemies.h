#pragma once

#include "CoreMinimal.h"

class AWarlockStoryTestEnemy;
class UWorld;

namespace TarnEnemies
{
    // Non-canon, standalone encounter only. Ground is an approximate point in cm.
    AWarlockStoryTestEnemy* Spawn(UWorld& World,FVector Ground,bool bScarred);
    bool IsPatroller(const AWarlockStoryTestEnemy& Enemy);
}
