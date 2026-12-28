#include "WarlockStoryCampaignSetup.h"
#include "VillageRoute.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TarnHands.h"
#include "WarlockStoryInputBindings.h"
#include "WarlockStoryAudioOptions.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryNiagaraFx.h"
#include "WarlockStoryPlayerState.h"

bool AWarlockStoryCampaignController::IsAwakening() const
{
    return FVillageRoute::InVillage(GetWorld()) || (GetWorld() && GetWorld()->GetMapName() == TEXT("L_Awakening"));
}

FString AWarlockStoryCampaignController::AwakeningPrompt() const
{
    if (FVillageRoute::InVillage(GetWorld())) return VillagePrompt();
    if (!GetPawn() || !Hearth.IsValid()) return {};
    switch (Watch)
    {
    case EWatch::Waiting:
    {
        const double Distance = FVector::Dist2D(GetPawn()->GetActorLocation(), Hearth->GetActorLocation());
        const FKey Key = UWarlockStoryInputBindings::GetBoundKey(this, UWarlockStoryInputBindings::InteractMapping);
        return Distance <= 200 ? FString::Printf(TEXT("Interact [%s]   /   Light the brazier"),
            Key.IsValid() ? *Key.GetDisplayName().ToString() : TEXT("E"))
            : FString::Printf(TEXT("Tend the unlit brazier   /   %.0f m"), Distance / 100);
    }
    case EWatch::Approach: return TEXT("An attacker closes in");
    case EWatch::Manifest: return TEXT("Awakening of the Accursed");
    default: return {};
    }
}

void AWarlockStoryCampaignController::TendBrazier()
{
    if (FVillageRoute::InVillage(GetWorld())) { AcceptHelp(); return; }
    if (!HasCampaign() || !IsAwakening() || !GetCharacter() || Watch != EWatch::Waiting
        || !Hearth.IsValid() || !Stranger.IsValid() || !Floor.IsValid() || !Embers.IsValid()) return;
    FVector Here = GetPawn()->GetActorLocation();
    if (FVector::Dist2D(Here, Hearth->GetActorLocation()) > 200) return;
    AttackStart = Stranger->GetActorLocation();
    AttackEnd = FVector(Here.X+147, Here.Y, AttackStart.Z);
    Stranger->SetActorHiddenInGame(false);
    GetCharacter()->GetCharacterMovement()->StopMovementImmediately();
    GetCharacter()->DisableInput(this);
    SetIgnoreLookInput(true);
    Watch = EWatch::Approach;
}

void AWarlockStoryCampaignController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (!IsAwakening() || !HasCampaign() || !GetCharacter() || UGameplayStatics::IsGamePaused(this)) return;
    if (FVillageRoute::InVillage(GetWorld())) { VillageTick(DeltaSeconds); return; }
    if (!Hearth.IsValid())
    {
        auto Find = [this](FName Tag) -> AActor* {
            TArray<AActor*> Actors;
            UGameplayStatics::GetAllActorsWithTag(this, Tag, Actors);
            return Actors.Num() == 1 ? Actors[0] : nullptr;
        };
        Stranger = Find(TEXT("Stranger"));
        Floor = Find(TEXT("TrapFloor"));
        Embers = Find(TEXT("Embers"));
        Hearth = Find(TEXT("Hearth"));
        if (!Stranger.IsValid() || !Floor.IsValid() || !Embers.IsValid() || !Hearth.IsValid())
        {
            UE_LOG(LogTemp, Error, TEXT("Missing awakening set. Recovering to dungeon."));
            OpenRehearsalMap(false);
            return;
        }
        Stranger->SetActorHiddenInGame(true);
    }
    if (Watch == EWatch::Waiting || Watch == EWatch::Travel) return;

    WatchTime += DeltaSeconds;
    auto* Glow = Embers->FindComponentByClass<UPointLightComponent>();
    if (Watch == EWatch::Approach)
    {
        if (Glow) Glow->SetIntensity(47*FMath::Min(1.f,WatchTime*3));
        const float T = FMath::Min(WatchTime/2.4f,1.f);
        const FVector Spot = FMath::Lerp(AttackStart,AttackEnd,T*T);
        Stranger->SetActorLocation(Spot + FVector(0,0,4*FMath::Abs(FMath::Sin(WatchTime*10))));
        const FRotator Aim = (Stranger->GetComponentsBoundingBox(true).GetCenter() + FVector(0,0,46) - GetPawn()->GetPawnViewLocation()).Rotation();
        SetControlRotation(FMath::RInterpTo(GetControlRotation(),Aim,DeltaSeconds,6));
        if (T < 1) return;

        const auto* Entity = GetPlayerState<AWarlockStoryPlayerState>()->GetAncientEntity();
        using School = EWarlockStoryMagicSchool;
        const auto Power = Entity->EntityId == TEXT("WitheredKing") ? School::Necromancy :
            Entity->EntityId == TEXT("CrimsonSovereign") ? School::Blood : School::Void;
        if (Glow)
        {
            Glow->SetLightColor(Power == School::Blood ? FLinearColor(1,.025f,.012f) :
                Power == School::Void ? FLinearColor(.38f,.08f,1) : FLinearColor(.14f,1,.63f));
        }
        UWarlockStoryAudioOptions::PlayCue(this, FName(*StaticEnum<School>()->GetNameStringByValue(static_cast<int64>(Power))));
        TarnHands::CastGesture(*GetPawn());
        WarlockStoryNiagaraFx::PlaySpellImpact(*this, Power, Stranger->GetComponentsBoundingBox(true).GetCenter()+FVector(0,0,36), FVector::ForwardVector, 160);
        Watch = EWatch::Manifest;
        WatchTime = 0;
    }
    else if (Watch == EWatch::Manifest)
    {
        const float T = 1-FMath::Square(1-FMath::Min(1.f,WatchTime/.72f));
        // Tip back around the foot pivot and settle instead of hovering upright after impact.
        const float Tilt = FMath::SmoothStep(.12f,.80f,WatchTime);
        Stranger->SetActorLocationAndRotation(AttackEnd+FVector(343*T,0,240*T*(1-T)+22*Tilt),
            FRotator(84*Tilt,180,0));
        if (Glow) Glow->SetIntensity(220*FMath::Exp(-WatchTime*2));
        if (WatchTime < 1.85f) return;
        Floor->SetActorEnableCollision(false);
        Floor->SetActorHiddenInGame(true);
        GetCharacter()->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
        PlayerCameraManager->StartCameraFade(0,1,.83f,FLinearColor::Black,false,true);
        Watch = EWatch::Fall;
        WatchTime = 0;
    }
    else if (Watch == EWatch::Fall && WatchTime > 1.f)
    {
        Watch = EWatch::Travel;
        OpenRehearsalMap(false);
    }
}
