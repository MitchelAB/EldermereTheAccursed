#pragma once

#include "CoreMinimal.h"

struct FVillageRoute;

namespace PassageDressing
{
    // Only for a loaded local campaign in First Passage.
    AActor* Install(UWorld& World,const FVillageRoute& Route);
}
