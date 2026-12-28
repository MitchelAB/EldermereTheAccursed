#pragma once
#include "CoreMinimal.h"
class USkeletalMeshComponent;
class USkinnedMeshComponent;
class UMaterialInstanceDynamic;

namespace BurialDress
{
    void Fit(USkeletalMeshComponent* Driver,const TCHAR* Role,UMaterialInstanceDynamic* Dye=nullptr);
    void Transfer(USkinnedMeshComponent* From,USkinnedMeshComponent* To);
}
