#pragma once

#include "InputCoreTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "WarlockStoryInputBindings.generated.h"

class APlayerController;

UCLASS()
class WARLOCKSTORY_API UWarlockStoryInputBindings : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintPure, Category = "Input|Bindings")
    static FKey GetBoundKey(const APlayerController* Player, FName MappingName);

    UFUNCTION(BlueprintCallable, Category = "Input|Bindings")
    static bool RebindKey(const APlayerController* Player, FName MappingName, FKey NewKey);

    UFUNCTION(BlueprintCallable, Category = "Input|Bindings")
    static bool ResetKey(const APlayerController* Player, FName MappingName);

    UFUNCTION(BlueprintCallable, Category = "Input|Bindings")
    static void SaveBindings(const APlayerController* Player);

    static const FName InteractMapping;
    static const FName DodgeMapping;
    static const FName CastPrimaryMapping;
    static const FName CastRightHandMapping;
    static const FName CastAbilityOneMapping;
    static const FName CastAbilityTwoMapping;
    static const FName SpellLoadoutMapping;
};
