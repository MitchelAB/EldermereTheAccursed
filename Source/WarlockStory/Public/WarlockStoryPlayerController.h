#pragma once

#include "GameFramework/PlayerController.h"
#include "WarlockStoryPlayerController.generated.h"

UCLASS()
class WARLOCKSTORY_API AWarlockStoryPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    static bool IsArcanePracticeWorld(const UObject* WorldContext);
    static bool IsGatewayPracticeWorld(const UObject* WorldContext);
    static bool IsCorruptionPracticeWorld(const UObject* WorldContext);
    static const FName GatewayPracticeGate;

    UFUNCTION(Exec)
    void Arcane(FString Action, FString Argument);

    UFUNCTION(Exec)
    void GatewayPractice(FString Action, FString Argument);

    UFUNCTION(Exec)
    void CorruptionPractice(FString Action);

    UFUNCTION(BlueprintCallable, Category = "Equipment")
    void RequestConduitEquip(FGuid InstanceId);

protected:
    virtual void SetupInputComponent() override;

private:
    void OpenPauseMenu();
    void OpenAudioOptions();
    UFUNCTION(Server, Reliable)
    void ServerChoosePracticeEntity(FName EntityId);

    UFUNCTION(Server, Reliable)
    void ServerGatewayPractice(FName Action, FName Argument);

    UFUNCTION(Server, Reliable)
    void ServerPracticeCorruption(bool bResist);

    UFUNCTION(Server, Reliable)
    void ServerEquipConduit(FGuid InstanceId);
};
