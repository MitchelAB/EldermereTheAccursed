#include "WarlockStoryBenchmarkBolt.h"

#include "NiagaraComponent.h"
#include "NiagaraActor.h"
#include "NiagaraSystem.h"
#include "EngineUtils.h"
#include "Engine/PointLight.h"
#include "Components/LightComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryNiagaraFx.h"

namespace
{
    using EReviewSchool = EWarlockStoryMagicSchool;
    constexpr EReviewSchool Samples[] = {
        EReviewSchool::Void, EReviewSchool::Blood, EReviewSchool::Shadow, EReviewSchool::Gravity,
        EReviewSchool::Necromancy, EReviewSchool::Soul, EReviewSchool::Infernal, EReviewSchool::Arcane,
        EReviewSchool::Lightning, EReviewSchool::Illusion, EReviewSchool::Healing, EReviewSchool::Protective,
        EReviewSchool::Nature
    };
    static_assert(UE_ARRAY_COUNT(Samples) + 6 == AWarlockStoryBenchmarkBolt::SampleCount);
}

FString AWarlockStoryBenchmarkBolt::SampleName() const
{
    if (!IsReviewing()) return FString();
    const auto School = Samples[SampleIndex % UE_ARRAY_COUNT(Samples)];
    return StaticEnum<EReviewSchool>()->GetNameStringByValue(int64(School))
        + (SampleIndex >= int32(UE_ARRAY_COUNT(Samples)) ? TEXT("Impact") : TEXT(""));
}

bool AWarlockStoryBenchmarkBolt::SelectSample(int32 Index)
{
#if !UE_BUILD_SHIPPING
    if (Index < 0 || Index >= SampleCount || GetNetMode() != NM_Standalone ||
        GetWorld()->GetMapName() != TEXT("L_VisualBenchmark")) return false;
    const auto School = Samples[Index % UE_ARRAY_COUNT(Samples)];
    const bool bImpact = Index >= int32(UE_ARRAY_COUNT(Samples));
    auto* System = WarlockStoryNiagaraFx::SchoolSystem(*this, School, bImpact);
    if (!System) return false;
    if (!IsReviewing())
    {
        for (auto* Other : TActorRange<ANiagaraActor>(GetWorld()))
        {
            Other->GetNiagaraComponent()->DeactivateImmediate();
            Other->SetActorHiddenInGame(true);
        }
    }
    // Reuse the benchmark's single local light. The ambient rig stays fixed.
    static const FColor Bounce[] = {
        {154,103,212}, {226,56,31}, {109,39,54}, {164,137,204}, {179,83,74}, {197,214,234},
        {237,138,58}, {134,174,215}, {153,181,228}, {164,141,191}, {231,206,149},
        {153,193,219}, {117,147,90}
    };
    static_assert(UE_ARRAY_COUNT(Bounce) == UE_ARRAY_COUNT(Samples));
    for (auto* Lamp : TActorRange<APointLight>(GetWorld()))
    {
        if (!Lamp->ActorHasTag(TEXT("SchoolStudyBounce"))) continue;
        Lamp->GetLightComponent()->SetLightColor(FLinearColor(Bounce[Index % UE_ARRAY_COUNT(Samples)]));
        Lamp->GetLightComponent()->SetIntensity(Index >= 6 && !bImpact ? 3.f : 9.f);
    }
    SampleIndex = Index;
    SetActorLocation(FVector(32, -16, 145));
    Presentation->SetVisibility(true);
    Presentation->SetAsset(System);
    Presentation->SetVariableVec2(TEXT("User.HoldDiameter"), WarlockStoryNiagaraFx::SchoolSize(School, bImpact));
    Presentation->Activate(true);
    return Presentation->GetAsset() == System && Presentation->IsActive();
#else
    return false;
#endif
}

AWarlockStoryBenchmarkBolt::AWarlockStoryBenchmarkBolt()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    Presentation = CreateDefaultSubobject<UNiagaraComponent>(TEXT("VoidBoltPresentation"));
    SetRootComponent(Presentation);
}

void AWarlockStoryBenchmarkBolt::BeginPlay()
{
    Super::BeginPlay();
    Start = GetActorLocation();
    if (FParse::Param(FCommandLine::Get(), TEXT("WarlockSchoolReview")))
    {
        SelectSample(0);
    }
    SetActorTickEnabled(Presentation->GetAsset() != nullptr);
}

void AWarlockStoryBenchmarkBolt::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (IsReviewing())
    {
        if (auto* Player = GetWorld()->GetFirstPlayerController())
        {
            const int32 Step = int32(Player->WasInputKeyJustPressed(EKeys::Right))
                - int32(Player->WasInputKeyJustPressed(EKeys::Left));
            if (Step) SelectSample((SampleIndex + Step + SampleCount) % SampleCount);
        }
        if (GEngine && !GIsAutomationTesting)
        {
            GEngine->AddOnScreenDebugMessage(7819, .1f, FColor(241,205,152),
                FString::Printf(TEXT("School review    %d / %d    %s    [Left / Right]"), SampleIndex+1, SampleCount, *SampleName()));
        }
        return;
    }
    Age = FMath::Fmod(Age + DeltaSeconds, 2.6f);
    const bool bInFlight = Age < 1.1f;
    Presentation->SetVisibility(bInFlight);
    if (bInFlight)
    {
        SetActorLocation(Start + Travel * (Age / 1.1f), false);
    }
}
