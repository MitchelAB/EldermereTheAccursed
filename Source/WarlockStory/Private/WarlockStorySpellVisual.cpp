#include "WarlockStorySpellVisual.h"
#include "WarlockStoryAudioOptions.h"

#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Scalability.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "WarlockStoryNiagaraFx.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryCharacter.h"
#include "WarlockStorySpellcastingComponent.h"

namespace
{
    constexpr float TravelTime = 0.12f;
    constexpr float ImpactTime = 0.30f;

    void SetEffect(UStaticMeshComponent& Mesh, UMaterialInstanceDynamic& Material, float Opacity)
    {
        Mesh.SetVisibility(Opacity > 0.0f);
        Material.SetScalarParameterValue(TEXT("Opacity"), Opacity);
    }
}

AWarlockStorySpellVisual::AWarlockStorySpellVisual()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("EffectOrigin"));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    const auto CreateEffect = [this](const TCHAR* Name)
    {
        auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Mesh->SetupAttachment(RootComponent);
        Mesh->SetStaticMesh(Shape.Object);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        Mesh->SetVisibility(false);
        return Mesh;
    };
    Flash = CreateEffect(TEXT("CastFlash"));
    Trail = CreateEffect(TEXT("FlightTrail"));
    Impact = CreateEffect(TEXT("ImpactPulse"));
}

void AWarlockStorySpellVisual::Play(const FVector& Start, const FVector& End, FColor Color, bool bHit, float InAreaRadius,
    EWarlockStoryMagicSchool InEffectSchool, FName InImpactSystem)
{
    static const TSoftObjectPtr<UMaterialInterface> MaterialAsset(
        FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/Effects/M_FixtureSpellEffect.M_FixtureSpellEffect")));
    UMaterialInterface* Material = MaterialAsset.LoadSynchronous();
    if (!Material)
    {
        Destroy();
        return;
    }

    const FLinearColor Tint = FLinearColor(Color) * 3.0f;
    const auto CreateMaterial = [Material, Tint](UStaticMeshComponent& Mesh)
    {
        UMaterialInstanceDynamic* Instance = Mesh.CreateDynamicMaterialInstance(0, Material);
        Instance->SetVectorParameterValue(TEXT("EffectColor"), Tint);
        return Instance;
    };
    FlashMaterial = CreateMaterial(*Flash);
    TrailMaterial = CreateMaterial(*Trail);
    ImpactMaterial = CreateMaterial(*Impact);
    SetActorLocation(Start);
    Destination = End;
    bShowImpact = bHit;
    AreaRadius = InAreaRadius;
    EffectSchool = InEffectSchool;
    ImpactSystem = InImpactSystem;
    Impact->SetWorldLocation(End);
    SetLifeSpan(bHit ? TravelTime + ImpactTime : TravelTime);
    SetActorTickEnabled(true);
    UpdateEffect();
}

void AWarlockStorySpellVisual::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Elapsed += DeltaSeconds;
    if (Duration > 0.0f)
    {
        UpdateIntro();
        return;
    }
    UpdateEffect();
}

void AWarlockStorySpellVisual::UpdateEffect()
{
    const float Flight = FMath::Clamp(Elapsed / TravelTime, 0.0f, 1.0f);
    Flash->SetRelativeScale3D(FVector(FMath::Lerp(0.12f, 0.30f, Flight)));
    SetEffect(*Flash, *FlashMaterial, 0.8f * (1.0f - Flight));

    const FVector Start = GetActorLocation();
    if (bShowImpact && Flight >= 1.0f && !bPlayedImpact)
    {
        bPlayedImpact = true;
        if (!ImpactSystem.IsNone())
        {
            WarlockStoryNiagaraFx::Play(*this, *ImpactSystem.ToString(), Destination, FRotator::ZeroRotator,
                AreaRadius > 0.0f ? FMath::Clamp(AreaRadius / 170.0f, 1.0f, 2.6f) : 1.0f);
        }
        else
        {
            WarlockStoryNiagaraFx::PlaySpellImpact(*this, EffectSchool, Destination,
                (Destination - Start).GetSafeNormal(), AreaRadius);
        }
    }
    const FVector Head = FMath::Lerp(Start, Destination, Flight);
    const FVector Tail = FMath::Lerp(Start, Destination, FMath::Max(Flight - 0.18f, 0.0f));
    Trail->SetWorldLocationAndRotation((Head + Tail) * 0.5, (Destination - Start).Rotation());
    Trail->SetRelativeScale3D(FVector(FVector::Distance(Head, Tail) / 100.0, 0.075, 0.075));
    SetEffect(*Trail, *TrailMaterial, Flight < 1.0f ? 0.85f : 0.0f);

    const float Pulse = FMath::Clamp((Elapsed - TravelTime) / ImpactTime, 0.0f, 1.0f);
    const bool bArea = AreaRadius > 0.0f;
    const float ImpactScale = bArea ? FMath::Lerp(0.15f, AreaRadius / 50.0f, Pulse) : FMath::Lerp(0.15f, 0.55f, Pulse);
    Impact->SetRelativeScale3D(FVector(ImpactScale));
    const float ImpactOpacity = bArea ? 0.28f : 0.85f;
    SetEffect(*Impact, *ImpactMaterial, bShowImpact && Flight >= 1.0f ? ImpactOpacity * (1.0f - Pulse) : 0.0f);
}

// Standalone introductory casts use a short-lived, local layer over the school Niagara systems.
// Strokes share two materials per cast, reuse their meshes each frame, and never participate in traces.
void AWarlockStorySpellVisual::PlayIntro(EWarlockStoryMagicSchool School, const FVector& Start,
    const FVector& End, FLinearColor Accent, bool bHit, AActor* Follow)
{
    using ESchool = EWarlockStoryMagicSchool;
    // Projectile wakes and charge previews have a second visual at contact or release.
    if (Follow ? School != ESchool::Necromancy : (School != ESchool::Void && School != ESchool::Blood))
    {
        UWarlockStoryAudioOptions::PlayCue(this, FName(*StaticEnum<ESchool>()->GetNameStringByValue(static_cast<int64>(School))));
    }
    static const TSoftObjectPtr<UMaterialInterface> Glow(
        FSoftObjectPath(TEXT("/Game/WarlockStory/Dev/Effects/M_FixtureSpellEffect.M_FixtureSpellEffect")));
    auto* Base = Glow.LoadSynchronous();
    if (!Base)
    {
        Destroy();
        return;
    }
    SetActorLocation(Start);
    Destination = End;
    EffectSchool = School;
    Anchor = Follow;
    bFollowing = Follow != nullptr;
    if (Follow)
    {
        AddTickPrerequisiteActor(Follow);
    }
    FLinearColor Core(0.82f, 0.86f, 0.94f);
    Duration = 0.38f;
    switch (School)
    {
    case ESchool::Shadow:
        Core = FLinearColor(0.055f, 0.022f, 0.075f);
        Accent = FLinearColor(0.49f, 0.025f, 0.05f);
        Duration = 0.32f;
        break;
    case ESchool::Gravity:
        Core = FLinearColor(0.23f, 0.11f, 0.59f);
        Accent = FLinearColor(0.59f, 0.48f, 0.92f);
        break;
    case ESchool::Necromancy:
        Core = FLinearColor(0.84f, 0.70f, 0.46f);
        Accent = FLinearColor(0.58f, 0.025f, 0.035f);
        Duration = 0.72f;
        break;
    case ESchool::Blood:
        Core = FLinearColor(0.57f, 0.012f, 0.025f);
        Accent = FLinearColor(0.94f, 0.48f, 0.10f);
        break;
    case ESchool::Void:
        Core = FLinearColor(0.18f, 0.034f, 0.46f);
        Accent = FLinearColor(0.52f, 0.29f, 0.87f);
        break;
    default:
        break;
    }
    // A short, shadowless pool of light on nearby surfaces. Low FX skips it.
    if (Scalability::GetQualityLevels().EffectsQuality > 0)
    {
        Spill = NewObject<UPointLightComponent>(this);
        Spill->SetupAttachment(RootComponent);
        Spill->SetMobility(EComponentMobility::Movable);
        Spill->SetCastShadows(false);
        Spill->SetAttenuationRadius(295.0f);
        Spill->SetIntensity(0);
        Spill->SetLightColor(School == ESchool::Shadow ? Accent : Core);
        Spill->RegisterComponent();
    }
    FlashMaterial = UMaterialInstanceDynamic::Create(Base, this);
    TrailMaterial = UMaterialInstanceDynamic::Create(Base, this);
    FlashMaterial->SetVectorParameterValue(TEXT("EffectColor"), Core * 4.3f);
    TrailMaterial->SetVectorParameterValue(TEXT("EffectColor"), Accent * 3.6f);
    if (School == ESchool::Shadow)
    {
        static const TSoftObjectPtr<UMaterialInterface> Charcoal(FSoftObjectPath(TEXT(
            "/Game/WarlockStory/Dev/Spellbook/ProjectileStudies/M_Stage6VoidBolt_DarkCore.M_Stage6VoidBolt_DarkCore")));
        if (auto* Dark = Charcoal.LoadSynchronous())
        {
            FlashMaterial = UMaterialInstanceDynamic::Create(Dark, this);
        }
    }
    // Bind loop lifetime to this cosmetic actor so cancellation, travel and projectile
    // destruction remove the sprite even if Niagara never finishes on its own.
    const auto Layer = [this, School](bool bImpact) -> UNiagaraComponent*
    {
        auto* System = bImpact ? WarlockStoryNiagaraFx::SchoolSystem(*this, School, true)
                               : WarlockStoryNiagaraFx::FlightSystem(*this, School);
        if (!System) return nullptr;
        auto* LayerComponent = NewObject<UNiagaraComponent>(this);
        LayerComponent->SetupAttachment(RootComponent);
        LayerComponent->SetAutoActivate(false);
        LayerComponent->SetAsset(System);
        LayerComponent->SetVariableVec2(TEXT("User.HoldDiameter"), bImpact ?
            WarlockStoryNiagaraFx::SchoolSize(School,true) : WarlockStoryNiagaraFx::FlightSize(School));
        LayerComponent->RegisterComponent();
        LayerComponent->Activate(true);
        return LayerComponent;
    };
    const bool bProjectile = School == ESchool::Blood || School == ESchool::Void;
    if (!bProjectile || Follow)
    {
        SchoolSprite = Layer(false);
    }
    if ((bHit || bProjectile) && !Follow && School!=ESchool::Necromancy)
    {
        ContactSprite = Layer(true);
    }
    if (bHit && !ContactSprite && !(School==ESchool::Necromancy && SchoolSprite))
    {
        if (School == ESchool::Necromancy)
        {
            WarlockStoryNiagaraFx::Play(*this, TEXT("NS_ShadowSmoke"), End - FVector(0, 0, 63), FRotator::ZeroRotator, 0.65f);
        }
        else
        {
            WarlockStoryNiagaraFx::PlaySpellImpact(*this, School, End, (End - Start).GetSafeNormal(), 0.0f);
        }
    }
    SetLifeSpan(Follow ? 10.0f : Duration);
    SetActorTickEnabled(true);
    UpdateIntro();
}

void AWarlockStorySpellVisual::Stroke(const FVector& From, const FVector& To, double Diameter, bool bAccent)
{
    if (StrokeIndex == Strokes.Num())
    {
        auto* Part = NewObject<UStaticMeshComponent>(this);
        Part->SetStaticMesh(Trail->GetStaticMesh());
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetupAttachment(RootComponent);
        Part->SetMaterial(0, bAccent ? TrailMaterial.Get() : FlashMaterial.Get());
        Part->RegisterComponent();
        Strokes.Add(Part);
    }
    const FVector Span = To - From;
    const FVector Scale(Span.Size() * 1.16, Diameter, Diameter);
    Strokes[StrokeIndex++]->SetWorldTransform(FTransform(Span.Rotation(), (From + To) * 0.5, Scale * 0.01));
}

void AWarlockStorySpellVisual::UpdateIntro()
{
    using ESchool = EWarlockStoryMagicSchool;
    if (bFollowing && !Anchor.IsValid())
    {
        Destroy();
        return;
    }
    StrokeIndex = 0;
    const double T = FMath::Clamp(double(Elapsed / Duration), 0.0, 1.0);
    const double Fade = bFollowing ? FMath::Min(1.0, Elapsed * 13.0) : 1.0 - T * T;
    FlashMaterial->SetScalarParameterValue(TEXT("Opacity"), 0.68 * Fade);
    TrailMaterial->SetScalarParameterValue(TEXT("Opacity"), 0.78 * Fade);
    const FVector Origin = GetActorLocation();
    const FVector Axis = (Destination - Origin).GetSafeNormal();
    if (Spill)
    {
        const bool bRaise = EffectSchool == ESchool::Necromancy;
        const FVector LightPosition = bFollowing
            ? (bRaise ? Anchor->GetActorLocation() + Anchor->GetActorForwardVector() * 155.0 : Anchor->GetActorLocation())
            : Destination - Axis * 52.0 + FVector::UpVector * 14.0;
        Spill->SetWorldLocation(LightPosition);
        Spill->SetIntensity((bFollowing ? 21.0f : 38.0f) * Fade);
    }
    if (ContactSprite)
    {
        // Keep close Shadow Lash contact on the target and leave the silhouette readable.
        const double Scale=EffectSchool==ESchool::Shadow ?
            FMath::Clamp(FVector::Dist(Origin,Destination)/330.,.28,1.) : 1.;
        ContactSprite->SetWorldLocation(Destination - Axis * (16.*Scale));
        ContactSprite->SetVariableVec2(TEXT("User.HoldDiameter"),
            WarlockStoryNiagaraFx::SchoolSize(EffectSchool, true) * (0.6 + 0.5 * T) * Fade * Scale);
    }
    const bool bProjectile = EffectSchool == ESchool::Void || EffectSchool == ESchool::Blood;
    if (SchoolSprite && EffectSchool != ESchool::Necromancy)
    {
        // Use the authoritative projectile's location. Instant traces only animate their light.
        FVector Center = Origin;
        double Size = Fade;
        if (bFollowing)
        {
            Center = Anchor->GetActorLocation();
            Size *= FMath::Clamp(FVector::Dist(Origin, Center) / 385., .19, .78);
            // The axial profile is centred on the actual projectile.
        }
        else if (EffectSchool == ESchool::Gravity)
        {
            Center = Destination - Axis * (15. + T * 126.);
            Size *= 1. - T * .55;
        }
        else
        {
            Center = FMath::Lerp(Origin, Destination, .64 + .31 * T);
            Size *= FMath::Clamp(FVector::Distance(Origin, Center) / 530., .16, .72);
        }
        SchoolSprite->SetWorldLocation(Center);
        SchoolSprite->SetVariableVec2(TEXT("User.HoldDiameter"), WarlockStoryNiagaraFx::FlightSize(EffectSchool) * Size);
        if (bProjectile || EffectSchool == ESchool::Gravity) return;
    }
    if (bProjectile && ContactSprite) return;
    const FRotationMatrix Frame(Axis.Rotation());
    const FVector Right = Frame.GetUnitAxis(EAxis::Y);
    const FVector Up = Frame.GetUnitAxis(EAxis::Z);
    const auto Radial = [&](double Angle) { return Right * FMath::Cos(Angle) + Up * FMath::Sin(Angle); };

    if (EffectSchool == ESchool::Necromancy)
    {
        FVector Ground = Destination - FVector(0, 0, 69);
        if (bFollowing)
        {
            const auto* Caster = Cast<AWarlockStoryCharacter>(Anchor.Get());
            if (!Caster || !Caster->GetSpellcasting()->IsCharging())
            {
                Destroy();
                return;
            }
            Ground = Caster->GetActorLocation() + Caster->GetViewRotation().Vector().GetSafeNormal2D() * 195.0
                - FVector(0, 0, 76);
        }
        if (SchoolSprite)
        {
            SchoolSprite->SetWorldLocation(Ground + FVector(0, 0, 33));
            SchoolSprite->SetVariableVec2(TEXT("User.HoldDiameter"),
                WarlockStoryNiagaraFx::FlightSize(EffectSchool) * Fade * (bFollowing ? .72 : 1.));
            return;
        }
        // Bone arches curl inward as the charge builds, then rise around the servant.
        const double Radius = bFollowing ? 69.0 - 29.0 * T : 42.0 + 21.0 * T;
        for (int32 I = 0; I < 8; ++I)
        {
            const double Angle = I * UE_DOUBLE_PI / 4.0 + Elapsed * 0.85;
            const FVector Out(FMath::Cos(Angle), FMath::Sin(Angle), 0);
            const FVector Base = Ground + Out * Radius;
            const double Height = bFollowing ? 10.0 + T * 29.0 : 30.0 + T * 99.0;
            const FVector Joint = Base + Out * 7.0 + FVector::UpVector * Height * 0.55;
            Stroke(Base, Joint, 2.4, false);
            Stroke(Joint, Base - Out * 11.0 + FVector::UpVector * Height, 1.4, false);
            Stroke(Base, Ground + Out.RotateAngleAxis(35.0, FVector::UpVector) * Radius, 1.9, true);
        }
    }
    else if (EffectSchool == ESchool::Shadow || EffectSchool == ESchool::Soul)
    {
        const bool bLash = EffectSchool == ESchool::Shadow;
        if (SchoolSprite)
        {
            FlashMaterial->SetScalarParameterValue(TEXT("Opacity"), .18 * Fade);
            TrailMaterial->SetScalarParameterValue(TEXT("Opacity"), .31 * Fade);
        }
        const double Reach = bLash ? 1.0 - FMath::Square(FMath::Max(0.0, (T - 0.36) / 0.64)) : 1.0;
        const auto Point = [&](double U, bool bEdge)
        {
            const double Phase = U * (bLash ? 7.5 : 12.0) - T * 6.0;
            const double Envelope = FMath::Sin(U * UE_DOUBLE_PI);
            const FVector Curl = bLash ? Right * FMath::Sin(Phase) * 43.0 + Up * FMath::Cos(Phase * 1.45) * 17.0
                : Radial(Phase + (bEdge ? UE_DOUBLE_PI : 0.0)) * (6.0 + 18.0 * T);
            return FMath::Lerp(Origin, Destination, U * Reach) + Curl * Envelope
                + (bLash && bEdge ? Up * (3.5 - 2.5 * U) * Fade : FVector::ZeroVector);
        };
        for (int32 I = 0; I < 14; ++I)
        {
            const double U = I / 14.0;
            const double V = (I + 1) / 14.0;
            const double Width = SchoolSprite ? .35 + .34 * U : 1.;
            Stroke(Point(U, false), Point(V, false), (bLash ? 8.0 - 6.0 * U : 2.1) * Fade * Width, false);
            Stroke(Point(U, true), Point(V, true), 1.25 * Fade * Width, true);
        }
    }
    else if (EffectSchool == ESchool::Gravity)
    {
        for (int32 I = 0; I < 12; ++I)
        {
            const double Angle = I * UE_DOUBLE_PI / 6.0 + 1.9 * T;
            const double Radius = 59.0 * (1.0 - T) + 9.0;
            const FVector Center = Destination - Axis * (15.0 + T * 126.0);
            const FVector Rim = Center + Radial(Angle) * Radius;
            Stroke(Rim, Center + Radial(Angle + 0.41) * Radius, 2.2, false);
            Stroke(Rim, Rim - Axis * (20.0 + 42.0 * T) - Radial(Angle) * 8.0, 1.1, true);
        }
    }
    else
    {
        const bool bBlood = EffectSchool == ESchool::Blood;
        if (bFollowing)
        {
            // The wake follows actual projectile movement, including a shortened initial trail.
            const double Length = FMath::Min(Elapsed * 1050.0, 122.0);
            for (int32 I = 0; I < 3; ++I)
            {
                FVector Previous = Anchor->GetActorLocation();
                for (int32 J = 1; J <= 6; ++J)
                {
                    const double U = J / 6.0;
                    const double Angle = 2.09 * I + Elapsed * 9.0 + (bBlood ? U * 2.0 : J * 0.96);
                    const FVector Next = Anchor->GetActorLocation() - Axis * (U * Length)
                        + Radial(Angle) * (bBlood ? 13.0 * U : 6.0 + 14.0 * U);
                    Stroke(Previous, Next, (I == 2 ? 1.6 : 4.4) * (1.1 - U), I == 2);
                    Previous = Next;
                }
            }
        }
        else
        {
            for (int32 I = 0; I < 9; ++I)
            {
                const FVector Ray = Radial(I * 2.4);
                const double Radius = (30.0 + (I % 4) * 10.0) * FMath::Sqrt(T);
                const FVector Center = Destination - Axis * (9.0 + 21.0 * T);
                const FVector Tip = Center + Ray * Radius - FVector::UpVector * (bBlood ? 42.0 * T * T : 0.0);
                const FVector Joint = bBlood ? Tip - Ray * (11.0 * Fade) + FVector::UpVector * T * 10.0
                    : Center + Ray * Radius * 0.55 + Radial(I * 2.4 + 1.57) * 7.0;
                Stroke(Joint, Tip, bBlood ? 3.1 : 1.8, I % 4 == 0);
                if (!bBlood)
                {
                    Stroke(Center, Joint, 2.4, false);
                }
            }
        }
    }
}
