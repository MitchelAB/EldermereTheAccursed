#pragma once
#include "CoreMinimal.h"
class USkeletalMeshComponent;
class USkinnedMeshComponent;
class UMaterialInstanceDynamic;
class UDemoJourney;

namespace BurialDress
{
    void Mantle(USkeletalMeshComponent* Driver,bool Crimson,bool Wear);
    void Fit(USkeletalMeshComponent* Driver,const TCHAR* Role,UDemoJourney* Journey,UMaterialInstanceDynamic* Dye=nullptr);
    void Transfer(USkinnedMeshComponent* From,USkinnedMeshComponent* To);
}
