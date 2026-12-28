#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arcana.generated.h"

class AWalker;
enum class EAim : uint8 { Direction, Floor, Enemy, Self, Remains, Ally, Stone, Pull, Raise, Vitality };
enum class ERhythm : uint8 { Instant, Charged, Sustained, Ritual };

struct FArt
{
    FString Label;
    EAim Aim;
    ERhythm Rhythm;
    float Cost, Recharge, Range, Duration, Power;
    FLinearColor Hue;
    bool Heavy=false,bSweep=false;
};
struct FMark
{
    FVector Point=FVector::ZeroVector;
    TWeakObjectPtr<AActor> Object;
};

UCLASS()
class UArcana : public UActorComponent
{
    GENERATED_BODY()
public:
    UArcana();
    void PreviewPose(bool Pulse,bool Drinking,FVector To,float Dt);
    virtual void BeginPlay() override;
    virtual void TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Func) override;
    UPROPERTY(EditDefaultsOnly) float MaxLife=100,MaxMana=100,Regen=5,HeavySpeed=.52f;
    float Life=100,Mana=100,Corruption=0;
    FString Profile=TEXT("Unbound Void");
    TArray<FArt> Library;
    TArray<int32> Available,Slots;
    TArray<float> Cool;
    TArray<FKey> Keys;
    FString Hint;
    int32 Active=-1, Releases=0;
    float Clock=0;
    bool Allowed(int32 Id) const;
    bool Equip(int32 Index,int32 Id);
    bool Bind(int32 Index,FKey Key);
    void LoadKeys();
    bool Validate(EAim Mode,float Range,const FMark& Mark) const;
    bool Start(int32 Slot,FMark Mark);
    void Interrupt();
    FKey ChannelKey;
    TFunction<void()> OnInterrupted;
    void Restore();
    FVector Palm() const;
    UPROPERTY(EditDefaultsOnly) float ActionLength=.58f;
    float Facing=0;
    int LastArt=-1;
    AWalker* Hero() const;
    TFunction<void(int32,FMark)> Deliver;
    TFunction<bool(int32,FMark)> Eligible;
    TFunction<bool(int32)> Affinity;
    TFunction<float(int32,FMark)> ManaCost;
    TFunction<float(int32)> LifeCost;
    TFunction<void(int32,FMark,float)> Channel;
private:
    FMark Pending;
    float Gesture=0;
    FVector Focus;
    void Release();
    void Pose();
    UPROPERTY() TObjectPtr<class UPoseableMeshComponent> Body;
};
