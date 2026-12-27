#include "WarlockStoryPracticeEscape.h"

#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"
#include "WarlockStoryCampaignSetup.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStoryResourcesComponent.h"

#define LOCTEXT_NAMESPACE "PracticeEscape"

AWarlockStoryPracticeEscape::AWarlockStoryPracticeEscape()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("RouteRoot")));
    Entrance = CreateDefaultSubobject<UBoxComponent>(TEXT("Entrance"));
    Passage = CreateDefaultSubobject<UBoxComponent>(TEXT("Passage"));
    Exit = CreateDefaultSubobject<UBoxComponent>(TEXT("Exit"));

    Entrance->SetRelativeLocation(FVector(0, 0, 110));
    Passage->SetRelativeLocation(FVector(490, 0, 110));
    Exit->SetRelativeLocation(FVector(1185, 0, 110));
    for (UBoxComponent* Threshold : {Entrance.Get(), Passage.Get(), Exit.Get()})
    {
        Threshold->SetupAttachment(GetRootComponent());
        Threshold->SetBoxExtent(FVector(40, 166, 110));
        Threshold->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Threshold->SetCollisionResponseToAllChannels(ECR_Ignore);
        Threshold->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
        Threshold->SetGenerateOverlapEvents(true);
        Threshold->SetCanEverAffectNavigation(false);
    }
}

void AWarlockStoryPracticeEscape::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority() && AWarlockStoryCampaignGameMode::IsCampaignStaging(this))
    {
        Entrance->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnThresholdEntered);
        Passage->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnThresholdEntered);
        Exit->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnThresholdEntered);
    }
}

void AWarlockStoryPracticeEscape::OnThresholdEntered(UPrimitiveComponent* Threshold, AActor* OtherActor,
    UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& Hit)
{
    auto* Pawn = Cast<AWarlockStoryCharacter>(OtherActor);
    auto* Campaign = Pawn ? Cast<AWarlockStoryCampaignController>(Pawn->GetController()) : nullptr;
    if (!Campaign || !Campaign->CanEnterPracticeEscape() || Pawn->GetResources()->GetHealth() <= 0.0f)
    {
        return;
    }
    if (Threshold == Entrance)
    {
        EnteredPawn = Pawn;
        bPassedMiddle = false;
        return;
    }
    if (EnteredPawn.Get() != Pawn)
    {
        return;
    }
    if (Threshold == Passage)
    {
        bPassedMiddle = true;
    }
    else if (Threshold == Exit && bPassedMiddle)
    {
        if (Campaign->SavePracticeEscape())
        {
            EnteredPawn.Reset();
            bPassedMiddle = false;
        }
        else
        {
            Campaign->ClientMessage(LOCTEXT("Retry", "The practice escape could not save. Step out and cross the exit again.").ToString());
        }
    }
}

#undef LOCTEXT_NAMESPACE
