#include "WarlockStoryConduitPickup.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "WarlockStoryConduit.h"
#include "WarlockStoryPlayerController.h"
#include "WarlockStoryPlayerState.h"

#define LOCTEXT_NAMESPACE "ConduitPickup"

AWarlockStoryConduitPickup::AWarlockStoryConduitPickup()
{
    auto* Target = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionTarget"));
    Target->InitBoxExtent(FVector(25, 25, 20));
    Target->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Target->SetCollisionResponseToAllChannels(ECR_Ignore);
    Target->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    Target->SetCanEverAffectNavigation(false);
    SetRootComponent(Target);
    DisplayMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DisplayMesh"));
    DisplayMesh->SetupAttachment(Target);
    DisplayMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DisplayMesh->SetCanEverAffectNavigation(false);
}

FText AWarlockStoryConduitPickup::GetInteractionPrompt_Implementation() const
{
    return Definition ? FText::Format(LOCTEXT("Collect", "Collect {0}"), Definition->DisplayName) : FText::GetEmpty();
}

void AWarlockStoryConduitPickup::Interact_Implementation(APawn* InstigatorPawn)
{
    auto* State = InstigatorPawn ? InstigatorPawn->GetPlayerState<AWarlockStoryPlayerState>() : nullptr;
    if (!HasAuthority() || !State || !Definition)
    {
        return;
    }
    // This staged display provides one copy per character and stays visible to other players.
    if (!State->OwnsConduitDefinition(Definition->DefinitionId) && State->AddConduit(Definition->DefinitionId).IsValid())
    {
        if (auto* Player = Cast<AWarlockStoryPlayerController>(InstigatorPawn->GetController()))
        {
            Player->ClientMessage(LOCTEXT("Collected", "Conduit collected. Open CampaignMenu to equip it.").ToString());
        }
    }
}

#undef LOCTEXT_NAMESPACE
