#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "WarlockStoryNiagaraAuthoring.generated.h"

class UMaterialInterface;
class UNiagaraEmitter;
class UNiagaraSystem;

UCLASS()
class UWarlockStoryNiagaraAuthoring : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Development|Niagara")
    static bool ConfigureSystem(UNiagaraSystem* System, UNiagaraEmitter* TemplateEmitter,
        UMaterialInterface* SpriteMaterial, bool bFollowAttachment);
};
