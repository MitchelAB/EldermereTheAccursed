#include "WarlockStoryPlayerController.h"
#include "WarlockStoryAudioOptions.h"
#include "Components/InputComponent.h"

#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "WarlockStoryArcanePhysicsProp.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellcastingComponent.h"
#include "WarlockStoryTargetDummy.h"
#include "WarlockStoryTestEnemy.h"
#include "WarlockStoryUndeadMinion.h"

namespace
{
    const FName SpawnMarker(TEXT("ArcaneEnemySpawn"));
    const FName SpawnedEnemy(TEXT("ArcaneSpawnedEnemy"));
}

const FName AWarlockStoryPlayerController::GatewayPracticeGate(TEXT("Practice.GatewayUnlocked"));

bool AWarlockStoryPlayerController::IsGatewayPracticeWorld(const UObject* WorldContext)
{
#if UE_BUILD_SHIPPING || UE_BUILD_TEST
    return false;
#else
    return WorldContext && WorldContext->GetWorld()
        && UGameplayStatics::GetCurrentLevelName(WorldContext, true) == TEXT("L_GatewayPractice");
#endif
}

void AWarlockStoryPlayerController::GatewayPractice(FString Action, FString Argument)
{
    if (!IsLocalController() || !IsGatewayPracticeWorld(this))
    {
        return;
    }
    if (Action.IsEmpty() || Action.Equals(TEXT("help"), ESearchCase::IgnoreCase))
    {
        ClientMessage(TEXT("GatewayPractice entity <UnboundVoid|WitheredKing|CrimsonSovereign>, open, close, clear. Aim at the stone arch and interact."));
        return;
    }
    ServerGatewayPractice(FName(*Action), FName(*Argument));
}

void AWarlockStoryPlayerController::ServerGatewayPractice_Implementation(FName Action, FName Argument)
{
    auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    if (!State || !IsGatewayPracticeWorld(this))
    {
        return;
    }
    if (Action == TEXT("entity") || Action == TEXT("clear"))
    {
        ClientMessage(State->SetPracticeEntity(Action == TEXT("clear") ? NAME_None : Argument)
            ? TEXT("Temporary gateway practice entity updated.") : TEXT("Unknown practice entity."));
    }
    else if (Action == TEXT("open") || Action == TEXT("close"))
    {
        const bool bOpen = Action == TEXT("open");
        State->SetStoryGate(GatewayPracticeGate, bOpen);
        ClientMessage(bOpen ? TEXT("Practice story gate unlocked.") : TEXT("Practice story gate locked."));
    }
}

bool AWarlockStoryPlayerController::IsArcanePracticeWorld(const UObject* WorldContext)
{
#if UE_BUILD_SHIPPING || UE_BUILD_TEST
    return false;
#else
    return WorldContext && WorldContext->GetWorld()
        && UGameplayStatics::GetCurrentLevelName(WorldContext, true) == TEXT("L_ArcaneTestingGrounds");
#endif
}

bool AWarlockStoryPlayerController::IsCorruptionPracticeWorld(const UObject* WorldContext)
{
#if UE_BUILD_SHIPPING || UE_BUILD_TEST
    return false;
#else
    return IsArcanePracticeWorld(WorldContext) || AWarlockStoryCampaignGameMode::IsCampaignStaging(WorldContext);
#endif
}

void AWarlockStoryPlayerController::CorruptionPractice(FString Action)
{
    if (!IsLocalController() || !IsCorruptionPracticeWorld(this))
    {
        return;
    }
    if (Action.Equals(TEXT("Expose"), ESearchCase::IgnoreCase))
    {
        ServerPracticeCorruption(false);
    }
    else if (Action.Equals(TEXT("Resist"), ESearchCase::IgnoreCase))
    {
        ServerPracticeCorruption(true);
    }
    else
    {
        ClientMessage(TEXT("CorruptionPractice Expose or CorruptionPractice Resist."));
    }
}

void AWarlockStoryPlayerController::ServerPracticeCorruption_Implementation(bool bResist)
{
    if (auto* State = GetPlayerState<AWarlockStoryPlayerState>(); State && IsCorruptionPracticeWorld(this))
    {
        State->ApplyCorruptionEvent(bResist ? AWarlockStoryPlayerState::PracticeResistanceEvent
            : AWarlockStoryPlayerState::PracticeExposureEvent);
    }
}

void AWarlockStoryPlayerController::RequestConduitEquip(FGuid InstanceId)
{
    if (IsLocalController())
    {
        ServerEquipConduit(InstanceId);
    }
}

void AWarlockStoryPlayerController::ServerEquipConduit_Implementation(FGuid InstanceId)
{
    if (auto* State = GetPlayerState<AWarlockStoryPlayerState>(); State && GetPawn())
    {
        State->EquipConduit(InstanceId);
    }
}

void AWarlockStoryPlayerController::Arcane(FString Action, FString Argument)
{
    if (!IsArcanePracticeWorld(this) || !IsLocalController())
    {
        return;
    }
    if (Action.IsEmpty() || Action == TEXT("help"))
    {
        ClientMessage(TEXT("Arcane entity <UnboundVoid|WitheredKing|CrimsonSovereign>, restore, cooldowns, spawn, caster, clear, invulnerable, reset, status. Tab equips spells."));
        return;
    }

    auto* PracticePawn = Cast<AWarlockStoryCharacter>(GetPawn());
    if (!PracticePawn)
    {
        return;
    }
    if (Action == TEXT("status"))
    {
        const auto* Resources = PracticePawn->GetResources();
        ClientMessage(FString::Printf(TEXT("Frame delta %.1f ms | HP %.0f/%.0f | Mana %.0f/%.0f"),
            GetWorld()->GetDeltaSeconds() * 1000.0, Resources->GetHealth(), Resources->GetMaxHealth(),
            Resources->GetMana(), Resources->GetMaxMana()));
        return;
    }
    if (Action == TEXT("entity"))
    {
        ServerChoosePracticeEntity(FName(*Argument));
        return;
    }
    if (!HasAuthority())
    {
        ClientMessage(TEXT("The local listen host controls shared practice state."));
        return;
    }

    if (Action == TEXT("invulnerable"))
    {
        PracticePawn->SetCanBeDamaged(!PracticePawn->CanBeDamaged());
        ClientMessage(PracticePawn->CanBeDamaged() ? TEXT("Practice invulnerability off.") : TEXT("Practice invulnerability on."));
        return;
    }
    if (Action == TEXT("spawn") || Action == TEXT("caster"))
    {
        ATargetPoint* Best = nullptr;
        double BestDistance = TNumericLimits<double>::Max();
        for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
        {
            const double Distance = FVector::DistSquared(It->GetActorLocation(), PracticePawn->GetActorLocation());
            if (It->ActorHasTag(SpawnMarker) && Distance < BestDistance)
            {
                Best = *It;
                BestDistance = Distance;
            }
        }
        auto* Enemy = Best ? GetWorld()->SpawnActor<AWarlockStoryTestEnemy>(Best->GetActorLocation(), Best->GetActorRotation()) : nullptr;
        if (Enemy)
        {
            Enemy->Tags.Add(SpawnedEnemy);
            if (Action == TEXT("caster"))
            {
                Enemy->BecomePracticeCaster();
            }
        }
        ClientMessage(Enemy ? TEXT("Spawned a test enemy at the nearest marker.") : TEXT("No free test enemy marker."));
        return;
    }
    if (Action == TEXT("clear") || Action == TEXT("reset"))
    {
        for (TActorIterator<AWarlockStoryTestEnemy> It(GetWorld()); It; ++It)
        {
            if (It->ActorHasTag(SpawnedEnemy))
            {
                It->Destroy();
            }
        }
    }
    if (Action == TEXT("reset"))
    {
        for (TActorIterator<AWarlockStoryUndeadMinion> It(GetWorld()); It; ++It)
        {
            It->Destroy();
        }
        for (TActorIterator<AWarlockStoryTargetDummy> It(GetWorld()); It; ++It)
        {
            It->Interact_Implementation(PracticePawn);
        }
        for (TActorIterator<AWarlockStoryArcanePhysicsProp> It(GetWorld()); It; ++It)
        {
            It->Reset();
        }
        PracticePawn->SetCanBeDamaged(true);
        PracticePawn->GetResources()->ResetCombatManaRecovery();
    }
    if (Action == TEXT("restore") || Action == TEXT("reset"))
    {
        auto* Resources = PracticePawn->GetResources();
        Resources->RestoreHealth(Resources->GetMaxHealth());
        Resources->RestoreMana(Resources->GetMaxMana());
    }
    if (Action == TEXT("cooldowns") || Action == TEXT("reset"))
    {
        PracticePawn->GetSpellcasting()->ResetPracticeCooldowns();
    }
}

void AWarlockStoryPlayerController::ServerChoosePracticeEntity_Implementation(FName EntityId)
{
    auto* State = GetPlayerState<AWarlockStoryPlayerState>();
    if (IsArcanePracticeWorld(this) && State)
    {
        ClientMessage(State->SetPracticeEntity(EntityId)
            ? FString::Printf(TEXT("Practice entity set to %s."), *EntityId.ToString())
            : TEXT("Unknown practice entity. Use Arcane help."));
    }
}

void AWarlockStoryPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ThisClass::OpenPauseMenu);
    InputComponent->BindKey(EKeys::F10, IE_Pressed, this, &ThisClass::OpenAudioOptions);
}

void AWarlockStoryPlayerController::OpenPauseMenu()
{
    if (auto* PawnActor = Cast<AWarlockStoryCharacter>(GetPawn()))
    {
        PawnActor->GetSpellcasting()->CancelChargedCast();
        UWarlockStoryAudioOptions::Open(this, nullptr, nullptr, true);
    }
}

void AWarlockStoryPlayerController::OpenAudioOptions()
{
    if (auto* PawnActor = Cast<AWarlockStoryCharacter>(GetPawn()))
    {
        PawnActor->GetSpellcasting()->CancelChargedCast();
    }
    UWarlockStoryAudioOptions::Open(this);
}
