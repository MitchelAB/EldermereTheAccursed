#include "TarnHands.h"
#include "VillageRoute.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryPlayerState.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Misc/App.h"

namespace TarnHands
{
    void Install(AActor& Owner)
    {
#if !UE_BUILD_SHIPPING
        const auto* Pawn = Cast<APawn>(&Owner);
        if (!Pawn || !Pawn->IsLocallyControlled() || !FApp::CanEverRender()
            || Owner.GetNetMode() != NM_Standalone
            || (Owner.GetWorld()->GetMapName()!=TEXT("L_TarnTrail_WP") && Owner.GetWorld()->GetMapName()!=TEXT("L_RainArch") && !FVillageRoute::InDungeon(Owner.GetWorld()) && Owner.GetWorld()->GetMapName()!=TEXT("L_Awakening") && !FVillageRoute::InVillage(Owner.GetWorld()))
            || Owner.FindComponentByClass<UTarnHandRig>()) return;
        if (auto* Camera = Owner.FindComponentByClass<UCameraComponent>())
        {
            auto* Rig = NewObject<UTarnHandRig>(&Owner, NAME_None, RF_Transient);
            if (Rig->Mount(*Camera)) Rig->RegisterComponent();
        }
#endif
    }

    void SetGathering(AActor& Owner, bool bHeld)
    {
        if (auto* Rig = Owner.FindComponentByClass<UTarnHandRig>()) Rig->Gather(bHeld);
    }

    void CastGesture(AActor& Owner)
    {
        if (auto* Rig = Owner.FindComponentByClass<UTarnHandRig>()) Rig->CastGesture();
    }
}

UTarnHandRig::UTarnHandRig()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
    SetIsReplicatedByDefault(false);
}

bool UTarnHandRig::Mount(UCameraComponent& Camera)
{
    TArray<UStaticMesh*> Models;
    for (const TCHAR* Name : {TEXT("Cuff"), TEXT("Palm"), TEXT("Thumb"), TEXT("Digit"), TEXT("Tip")})
    {
        const FString Path = FString::Printf(TEXT("/Game/WarlockStory/Dev/Highland/Hands/SM_Tarn%s.SM_Tarn%s"), Name, Name);
        auto* Asset = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Path)).LoadSynchronous();
        if (!Asset) return false;
        Models.Add(Asset);
    }
    bSandbox=GetWorld()->GetMapName()==TEXT("L_TarnTrail_WP") && FParse::Param(FCommandLine::Get(),TEXT("TarnAdventure"));
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/WarlockStory/Dev/Highland/Hands/M_TarnMarkedLeather.M_TarnMarkedLeather"));
    if (Surface) Marks=UMaterialInstanceDynamic::Create(Surface,this);
    // All transforms below are in camera space. Avoid inheriting a parent's nonuniform
    // finger scale at the next knuckle. The meshes are symmetric across the hand.
    for (int32 I = 0; I < 22; ++I)
    {
        const int32 Part = I % 11;
        auto* Mesh = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        Mesh->SetOnlyOwnerSee(true);
        Mesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
        Mesh->SetupAttachment(&Camera);
        Mesh->SetStaticMesh(Models[Part < 3 ? Part : 3 + (Part-3)%2]);
        if (Marks && Part!=0)
            for (int32 Slot=0; Slot<Mesh->GetNumMaterials(); ++Slot)
                if (GetNameSafe(Mesh->GetMaterial(Slot))==TEXT("M_TarnHandLeather"))
                    Mesh->SetMaterial(Slot,Marks);
        Parts.Add(Mesh);
    }
    Pose(-1., 0, 0., 0.);
    Pose(1., 11, 0., 0.);
    for (UStaticMeshComponent* Mesh : Parts) Mesh->RegisterComponent();
    return true;
}

void UTarnHandRig::EndPlay(const EEndPlayReason::Type Reason)
{
    for (const auto& Mesh : Parts)
        if (IsValid(Mesh.Get())) Mesh->DestroyComponent();
    Parts.Reset();
    Super::EndPlay(Reason);
}

void UTarnHandRig::CastGesture()
{
    Windup = FMath::Lerp(.12, .025, GatherAmount);
    CastAge = 0.;
    bGathering = false;
}

void UTarnHandRig::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt, Type, Fn);
    if (Parts.Num() != 22) return;
    Clock += Dt;
    CastAge += Dt;
    const double Pace = FMath::Clamp(GetOwner()->GetVelocity().Size2D()/510., 0., 1.);
    Speed = FMath::FInterpTo(Speed, Pace, double(Dt), 9.);
    StepPhase += Dt * (5. + Speed*6.);
    GatherAmount = FMath::FInterpTo(GatherAmount, bGathering ? 1. : 0., double(Dt), 11.);
    UpdateMarks();
    for (int32 I = 0; I < 2; ++I)
    {
        const double T = CastAge - (I == 0 ? .022 : 0.);
        const double Gather = FMath::SmoothStep(0., Windup, T) * (1.-FMath::SmoothStep(Windup, Windup+.12, T));
        const double Push = FMath::SmoothStep(Windup, Windup+.115, T) * (1.-FMath::SmoothStep(Windup+.16, Windup+.57, T));
        Pose(I ? 1. : -1., I*11, FMath::Max(GatherAmount, Gather), Push);
    }
}

void UTarnHandRig::Pose(double Side, int32 Offset, double Pull, double Push)
{
    const auto Place = [&](int32 Part, FVector At, FQuat Rotation, FVector Scale = FVector::OneVector)
    {
        Parts[Offset+Part]->SetRelativeTransform(FTransform(Rotation, At, Scale));
    };
    const double Sway = FMath::Sin(StepPhase)*Speed*(1.-FMath::Max(Pull, Push));
    const double Breath = FMath::Sin(Clock*1.64+Side*.37);
    const FVector Wrist(36. + Side*1.35*Sway - 4.*Pull + 14.*Push,
        Side*(22.5 - 3.1*Pull - 2.*Push) + .6*Sway,
        -20.1 + .3*Breath + .68*Side*Sway + 8.*Pull + 8.*Push + 1.2*Side);
    const FVector Elbow(3., Side*30., -31.);
    const FRotator Sleeve = (Wrist-Elbow).Rotation();
    const double Roll = Side*(38.+18.*Pull+40.*Push);
    Place(0, Wrist, FRotator(Sleeve.Pitch,Sleeve.Yaw,Roll*.69).Quaternion());
    const FQuat Palm = FRotator(17.+12.*Pull+2.*Push+Side*(3.+3.*Push)+Breath,
        -Side*(18.+3.*Pull-8.*Push), Roll).Quaternion();
    Place(1, Wrist, Palm);
    const auto Point = [&](double X, double Y, double Z) { return Wrist + Palm.RotateVector(FVector(X,Side*Y,Z)); };
    Place(2, Point(3.4,-2.6,-.56), Palm*FRotator(-17.-7.*Pull+11.*Push,-Side*(53.+12.*Push),0.).Quaternion());

    // Index to little finger. Each proximal segment drives its own curved distal half.
    constexpr double Xs[] = {9.04,9.47,9.24,8.63};
    constexpr double Lengths[] = {1.,1.08,1.015,.79};
    constexpr double Widths[] = {.99,1.,.94,.84};
    for (int32 I = 0; I < 4; ++I)
    {
        const double Curl = (11.+6.*I+Breath*1.6+11.*Pull)*(1.-Push);
        const double Spread = Side*(I-1.5)*(6.2+2.*Pull+6.*Push);
        const FVector Base = Point(Xs[I], (I-1.5)*2.02, .05-.1*FMath::Abs(I-1.5));
        const FVector Scale(Lengths[I],Widths[I],Widths[I]);
        const FQuat Proximal = Palm*FRotator(-Curl+8.*Push, Spread, 0.).Quaternion();
        const FQuat Distal = Proximal*FRotator(-Curl*1.02,0.,0.).Quaternion();
        Place(3+I*2, Base, Proximal, Scale);
        Place(4+I*2, Base+Proximal.RotateVector(FVector(3.88*Lengths[I],0,0)), Distal, Scale);
    }
}

void UTarnHandRig::AdvancePreview(bool ChangeEntity)
{
    if (!bSandbox) return;
    if (ChangeEntity) PreviewBond=(PreviewBond+1)%3;
    else PreviewLevel=(PreviewLevel+1)%5;
}

FString UTarnHandRig::PreviewLabel() const
{
    if (!bSandbox) return FString();
    const TCHAR* Profiles[]={TEXT("Void"),TEXT("Withered King"),TEXT("Crimson Sovereign")};
    return FString::Printf(TEXT("Hand preview    F6   %s     F7   %d%%"),Profiles[PreviewBond],PreviewLevel*25);
}

void UTarnHandRig::UpdateMarks()
{
    if (!Marks) return;
    const auto* Pawn=Cast<APawn>(GetOwner());
    const auto* State=Pawn ? Pawn->GetPlayerState<AWarlockStoryPlayerState>() : nullptr;
    const auto* Entity=State ? State->GetActiveEntity() : nullptr;
    if (bSandbox && !Entity)
    {
        if (auto* PC=Cast<APlayerController>(Pawn->GetController()))
        {
            if (PC->WasInputKeyJustPressed(EKeys::F6)) AdvancePreview(true);
            if (PC->WasInputKeyJustPressed(EKeys::F7)) AdvancePreview(false);
        }
        Amount=PreviewLevel*.25f;
        Bond=PreviewBond;
    }
    else
    {
        Amount=Entity ? FMath::Clamp(float(State->GetCorruption())/AWarlockStoryPlayerState::MaxCorruption,0.f,1.f) : 0.f;
        Bond=Entity && Entity->EntityId==TEXT("WitheredKing") ? 1 :
            Entity && Entity->EntityId==TEXT("CrimsonSovereign") ? 2 : 0;
    }
    const double Flare=FMath::SmoothStep(0.,Windup,CastAge)*(1.-FMath::SmoothStep(Windup+.12,Windup+.64,CastAge));
    Marks->SetScalarParameterValue(TEXT("Bond"),float(Bond));
    Marks->SetScalarParameterValue(TEXT("Taint"),Amount);
    Marks->SetScalarParameterValue(TEXT("Surge"),float(FMath::Max(Flare,GatherAmount*.77)));
}
