#include "HighlandMagicComponent.h"
#include "HighlandServant.h"
#include "TarnCasting.h"
#include "TarnHands.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "WarlockStoryAudioOptions.h"
#include "TarnEnemies.h"
#include "WarlockStoryTestEnemy.h"
#include "WarlockStoryResourcesComponent.h"
#include "Kismet/GameplayStatics.h"
#include "HighlandSpellStudies.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryNiagaraFx.h"

namespace
{
    using EPassSchool=EWarlockStoryMagicSchool;
    constexpr EPassSchool PassSchools[]={
        EPassSchool::Void,EPassSchool::Blood,EPassSchool::Shadow,EPassSchool::Gravity,
        EPassSchool::Necromancy,EPassSchool::Soul,EPassSchool::Infernal,EPassSchool::Arcane,
        EPassSchool::Lightning,EPassSchool::Illusion,EPassSchool::Healing,EPassSchool::Protective,EPassSchool::Nature};
    constexpr int32 PassCount=UE_ARRAY_COUNT(PassSchools);
    const FColor PassTints[]={{154,103,212},{226,56,31},{109,39,54},{164,137,204},{179,83,74},{197,214,234},
        {237,138,58},{134,174,215},{153,181,228},{164,141,191},{231,206,149},{153,193,219},{117,147,90}};
    static_assert(UE_ARRAY_COUNT(PassTints)==PassCount);
}

bool UHighlandMagicComponent::Enabled(const UWorld* World)
{
#if UE_BUILD_SHIPPING
    return false;
#else
    return World && World->GetNetMode()==NM_Standalone &&
        (World->GetMapName()==TEXT("L_HighlandWalk_WP") || World->GetMapName()==TEXT("L_TarnWalk_WP")
         || World->GetMapName()==TEXT("L_TarnCliffs_WP") || World->GetMapName()==TEXT("L_RainArch")
         || (World->GetMapName()==TEXT("L_TarnTrail_WP") && FParse::Param(FCommandLine::Get(),TEXT("TarnAdventure"))))
        && FParse::Param(FCommandLine::Get(),TEXT("HighlandMagic"));
#endif
}

UHighlandMagicComponent::UHighlandMagicComponent()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

void UHighlandMagicComponent::UpdateAmbience()
{
    // The Tarn terrain generator places the lake at (233,68) metres with 112/64 m radii.
    const FVector P = GetOwner()->GetActorLocation();
    const double Basin = FVector2D((P.X-23300.)/11200., (P.Y-6800.)/6400.).Size();
    const float NearWater = 1.f-FMath::SmoothStep(.88f,1.48f,float(Basin));
    const float Gain = UWarlockStoryAudioOptions::EffectsGain();
    auto Mix = [](UAudioComponent* Layer, float Volume)
    {
        if (!Layer) return;
        if (Volume <= 0.f)
        {
            if (Layer->IsPlaying()) Layer->Stop();
            return;
        }
        if (!Layer->IsPlaying()) Layer->FadeIn(.8f,Volume);
        else Layer->AdjustVolume(.24f, Volume);
    };
    Mix(Wind, Gain*(.42f-.13f*NearWater));
    Mix(Shore, Gain*.60f*NearWater);
}

void UHighlandMagicComponent::BeginPlay()
{
    Super::BeginPlay();
    if (!Enabled(GetWorld())) { SetComponentTickEnabled(false); return; }
    bRainArch=GetWorld()->GetMapName()==TEXT("L_RainArch");
    bTrail=GetWorld()->GetMapName()==TEXT("L_TarnTrail_WP");
    bLakeDemo=bTrail || GetWorld()->GetMapName()==TEXT("L_TarnCliffs_WP");
    if (GetWorld()->GetMapName().StartsWith(TEXT("L_Tarn")))
    {
        auto Layer = [this](const TCHAR* Asset) -> UAudioComponent*
        {
            auto* Wave = LoadObject<USoundWave>(nullptr, Asset);
            if (!Wave || !Wave->bLooping) return nullptr;
            auto* Audio = NewObject<UAudioComponent>(GetOwner());
            Audio->SetAutoActivate(false);
            Audio->bAllowSpatialization = false;
            Audio->bStopWhenOwnerDestroyed = true;
            Audio->SetSound(Wave);
            Audio->RegisterComponent();
            return Audio;
        };
        Wind = Layer(TEXT("/Game/WarlockStory/Dev/Effects/Audio/A_TarnWind.A_TarnWind"));
        Shore = Layer(TEXT("/Game/WarlockStory/Dev/Effects/Audio/A_TarnWater.A_TarnWater"));
    }
    if (bTrail) Patrol.SetNum(3);
    if (bTrail || bRainArch) TarnHands::Install(*GetOwner());
    for (int32 I=0; I<PassCount+6; ++I)
        Effects.Add(I>=PassCount ? WarlockStoryNiagaraFx::SchoolSystem(*this,PassSchools[I-PassCount],true)
                                 : WarlockStoryNiagaraFx::FlightSystem(*this,PassSchools[I]));
    Sprite=NewObject<UNiagaraComponent>(GetOwner());
    Sprite->SetAutoActivate(false);
    Sprite->RegisterComponent();
    Glow=NewObject<UPointLightComponent>(GetOwner());
    if (bRainArch)
    {
        Glow->SetMobility(EComponentMobility::Movable);
        Glow->SetIntensityUnits(ELightUnits::Candelas);
    }
    Glow->SetCastShadows(false);
    Glow->SetAttenuationRadius(310.f);
    Glow->SetIntensity(0);
    Glow->RegisterComponent();
}

FString UHighlandMagicComponent::Label() const
{
    if (bTrail)
    {
        static const TCHAR* Names[]={TEXT("Void Bolt"),TEXT("Blood Lance"),TEXT("Shadow Lash"),
            TEXT("Gravitational Pull"),TEXT("Raise the Dead"),TEXT("Soul Strike")};
        return Names[Index];
    }
    if (PassSchools[Index]==EPassSchool::Necromancy) return TEXT("Raise the Dead");
    return StaticEnum<EPassSchool>()->GetNameStringByValue(int64(PassSchools[Index]));
}

void UHighlandMagicComponent::Step(int32 Delta)
{
    Show(EView::Idle);
    const int32 Count=bTrail ? 6 : PassCount;
    Index=(Index+Delta%Count+Count)%Count;
}

void UHighlandMagicComponent::Show(EView Next)
{
    if (!Sprite) return;
    if (bTrail || bRainArch)
    {
        TarnHands::SetGathering(*GetOwner(),Next==EView::Held);
        if (Next==EView::Flying)
        {
            TarnHands::CastGesture(*GetOwner());
            UWarlockStoryAudioOptions::PlayCue(this,FName(*StaticEnum<EPassSchool>()->GetNameStringByValue(int64(PassSchools[Index]))));
        }
    }
    Mode=Next;
    Age=0;
    Sprite->DeactivateImmediate();
    Active=false;
    Glow->SetIntensity(0);
    if (Next==EView::Idle) return;
    const int32 Slot=Index+(Next==EView::Impact ? PassCount : 0);
    if (!Effects.IsValidIndex(Slot) || !Effects[Slot]) { Mode=EView::Idle; return; }
    Sprite->SetAsset(Effects[Slot]);
    Glow->SetLightColor(FLinearColor(PassTints[Index]));
    Place(Next==EView::Impact ? End : Start,.35f);
    Sprite->Activate(true);
    Active=Sprite->IsActive();
}

void UHighlandMagicComponent::Place(FVector Position,float Size)
{
    Sprite->SetWorldLocation(Position);
    const auto Diameter=IsImpact() ? WarlockStoryNiagaraFx::SchoolSize(PassSchools[Index],true)
                                   : WarlockStoryNiagaraFx::FlightSize(PassSchools[Index]);
    Sprite->SetVariableVec2(TEXT("User.HoldDiameter"),Diameter*Size);
    // Isolate the bounced Void light study from the approved school previews.
    if (bRainArch && PassSchools[Index]==EPassSchool::Void)
    {
        const bool bHeld = Mode==EView::Held;
        const float Rise = bHeld ? FMath::SmoothStep(0.f,.6f,Age) : 1.f;
        const FVector ToCaster=(Start-End).GetSafeNormal();
        const FVector Bounce=bHeld ? FMath::Lerp(GetOwner()->GetActorLocation()+FVector(0,0,64),Position,.33) :
            Position + ToCaster*(IsImpact() ? 70. : 0.);
        Glow->SetWorldLocation(Bounce);
        Glow->SetAttenuationRadius(bHeld ? 235.f : 475.f);
        Glow->SetLightColor(FLinearColor(.34f,.09f,1.f));
        Glow->SetIntensity((bHeld ? 5.f : 48.f)*Size*Rise);
        return;
    }
    Glow->SetWorldLocation(Position);
    Glow->SetIntensity((Index<6 ? 10.f : 3.f)*Size);
}

void UHighlandMagicComponent::Dismiss()
{
    if (Servant) Servant->DestroyComponent();
    Servant=nullptr;
}

bool UHighlandMagicComponent::SummonGround(FVector& Point) const
{
    const FVector Feet=GetOwner()->GetActorLocation();
    FVector Eye;
    FRotator Aim;
    GetWorld()->GetFirstPlayerController()->GetPlayerViewPoint(Eye,Aim);
    const FVector Forward=FRotator(0,Aim.Yaw,0).Vector();
    const FCollisionQueryParams Query(NAME_None,false,GetOwner());
    FHitResult Sight;
    double Desired=390.;
    if (GetWorld()->LineTraceSingleByChannel(Sight,Eye,Eye+Aim.Vector()*600.,ECC_Visibility,Query))
        Desired=FMath::Clamp(FVector::Dist2D(Feet,Sight.ImpactPoint),145.,525.);
    for (double Offset : {0.,65.,-65.,100.,-100.})
    for (double Range : {Desired,Desired*.75,145.})
    {
        if (!bTrail && Offset!=0.) return false;
        const FVector Target=Feet+Forward.RotateAngleAxis(Offset,FVector::UpVector)*Range;
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit,Target+FVector(0,0,80),Target-FVector(0,0,300),ECC_Visibility,Query)
            && Hit.ImpactNormal.Z>.72 && !Hit.bStartPenetrating && !Cast<APawn>(Hit.GetActor())
            && (!bTrail || !GetWorld()->OverlapBlockingTestByChannel(Hit.ImpactPoint+FVector(0,0,92),
                FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(28,78),Query))
            && !GetWorld()->LineTraceTestByChannel(Feet,Hit.ImpactPoint+FVector(0,0,90),ECC_Visibility,Query))
        {
            Point=Hit.ImpactPoint;
            return true;
        }
    }
    return false;
}

void UHighlandMagicComponent::Fire()
{
    if (!Sprite) return;
    if (PassSchools[Index]==EPassSchool::Necromancy)
    {
        FVector Ground;
        if (!SummonGround(Ground))
        {
            if (bTrail) CastNotice(TEXT("Aim at open ground"));
            return;
        }
        auto* Raised=HighlandServant::Raise(*GetOwner(),Ground);
        if (!Raised) return;
        if (bTrail && !TarnCasting::Cast(*GetOwner(),PassSchools[Index],GetOwner()->GetActorLocation(),Ground,nullptr,bLearned))
        {
            Raised->DestroyComponent();
            return;
        }
        Dismiss();
        Servant=Raised;
        ServantAge=0;
        Start=End=Ground+FVector(0,0,34);
        Flight=.55f;
        Show(EView::Flying);
        return;
    }
    FVector Eye;
    FRotator Aim;
    GetWorld()->GetFirstPlayerController()->GetPlayerViewPoint(Eye,Aim);
    FVector RayEnd=Eye+Aim.Vector()*3300.;
    FHitResult Hit;
    const bool Blocked=GetWorld()->LineTraceSingleByChannel(Hit,Eye,RayEnd,ECC_Visibility,FCollisionQueryParams(NAME_None,false,GetOwner()));
    if (bTrail && !TarnCasting::Cast(*GetOwner(),PassSchools[Index],Eye,Blocked ? Hit.ImpactPoint : RayEnd,Hit.GetActor(),bLearned)) return;
    End=RayEnd;
    if (Blocked)
        End=Hit.ImpactPoint-Aim.Vector()*FMath::Min(19.,Hit.Distance*.2);
    const double Depth=FMath::Min(115.,FVector::Distance(Eye,End)*.55);
    Start=Eye+Aim.Vector()*Depth;
    if (PassSchools[Index]==EPassSchool::Gravity)
        Start=End;
    Flight=FMath::Clamp(float(FVector::Distance(Start,End)/3300.),.18f,.85f);
    if (PassSchools[Index]==EPassSchool::Shadow || PassSchools[Index]==EPassSchool::Soul)
        Flight=.2f;
    Show(EView::Flying);
}

void UHighlandMagicComponent::Hold()
{
    if (!Sprite) return;
    FVector Eye;
    FRotator Aim;
    GetWorld()->GetFirstPlayerController()->GetPlayerViewPoint(Eye,Aim);
    Start=Eye+Aim.Vector()*230.;
    if (PassSchools[Index]==EPassSchool::Necromancy)
    {
        if (!SummonGround(Start)) return;
        Start.Z+=34.;
    }
    Show(EView::Held);
}

void UHighlandMagicComponent::Release()
{
    if (Mode==EView::Held) Show(EView::Idle);
}

// Temporary standalone safeguard until the design defines deep water movement.
void UHighlandMagicComponent::CheckLakeDepth()
{
    auto* Character=Cast<ACharacter>(GetOwner());
    if (!Character) return;
    const FVector P=Character->GetActorLocation();
    auto* Movement=Character->GetCharacterMovement();
    const double Feet=P.Z-Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    constexpr double LakeZ=-600.;
    if (Feet>LakeZ+70. && Movement->IsMovingOnGround() && Movement->CurrentFloor.IsWalkableFloor())
    {
        LastDryGround=P;
        return;
    }
    if (!LastDryGround.IsSet() || Feet>LakeZ-50. || P.X<12150 || P.X>34450 || P.Y<150 || P.Y>13650) return;
    if (Character->TeleportTo(LastDryGround.GetValue()+FVector(0,0,8),Character->GetActorRotation()))
    {
        Movement->StopMovementImmediately();
        CastNotice(TEXT("Returned to the bank"),2.f);
    }
}

void UHighlandMagicComponent::TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt,Type,Fn);
    if (bLakeDemo) CheckLakeDepth();
    if ((Wind || Shore) && GetWorld()->AllowAudioPlayback() && (AmbienceDelay -= Dt) <= 0.f)
    {
        UpdateAmbience();
        AmbienceDelay = .25f;
    }
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (!PC || !Sprite) return;
    AActor* Enemy=bTrail ? UpdateTrail(*PC) : nullptr;
    if (!bTrail && PC->WasInputKeyJustPressed(EKeys::T)) HighlandSpellStudies::SpawnTargets(*GetOwner());
    if (!bTrail && PC->WasInputKeyJustPressed(EKeys::One)) HighlandSpellStudies::CastPulse(*GetOwner());
    if (!bTrail && PC->WasInputKeyJustPressed(EKeys::Two)) HighlandSpellStudies::CastRepulsion(*GetOwner());
    if (PC->WasInputKeyJustPressed(EKeys::G)) Dismiss();
    if (Servant)
    {
        ServantAge+=Dt;
        HighlandServant::Animate(*Servant,*GetOwner(),ServantAge,Dt,Enemy);
    }
    if (PC->WasInputKeyJustPressed(EKeys::Right) || PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)) Step(1);
    if (PC->WasInputKeyJustPressed(EKeys::Left) || PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)) Step(-1);
    Age+=Dt;
    if (Mode==EView::Held)
    {
        FVector Eye;
        FRotator Aim;
        PC->GetPlayerViewPoint(Eye,Aim);
        if (PassSchools[Index]==EPassSchool::Necromancy)
        {
            FVector Ground;
            if (SummonGround(Ground)) Place(Ground+FVector(0,0,34),.9f);
            else Release();
        }
        else
        {
            FHitResult Hit;
            const bool Blocked=GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Aim.Vector()*250.,
                ECC_Visibility,FCollisionQueryParams(NAME_None,false,GetOwner()));
            const float Depth=Blocked ? Hit.Distance*.85f : 230.f;
            Place(Eye+Aim.Vector()*Depth,.72f*Depth/230.f);
        }
    }
    else if (Mode==EView::Flying)
    {
        const float T=FMath::Min(1.f,Age/Flight);
        const FVector Position=FMath::Lerp(Start,End,T);
        const float NearScale=FMath::Min(1.f,float(FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(),Position)/125.));
        Place(Position,(.38f+.62f*T)*NearScale);
        if (T>=1.f) Show(Index<6 ? EView::Impact : EView::Idle);
    }
    else if (IsImpact())
    {
        const float T=Age/.65f;
        if (T>=1.f) Show(EView::Idle);
        else Place(End,(.75f+.65f*T)*FMath::Min(1.f,(1.f-T)*3.f));
    }
}

namespace
{
    const FVector TrailBook(23000,-1260,467);
    const FVector TrailStops[]={{18000,118,974},{20900,-475,491},{24600,-243,239}};
}

void UHighlandMagicComponent::ReadBook()
{
    if (bTrail && !bLearned && FVector::Dist(GetOwner()->GetActorLocation(),TrailBook)<250.)
    {
        bLearned=true;
        auto* Vitals=GetOwner()->FindComponentByClass<UWarlockStoryResourcesComponent>();
        Vitals->RestoreHealth(100);
        Vitals->RestoreMana(100);
        WarlockStoryNiagaraFx::Play(*GetOwner(),TEXT("NS_NecromancyMist"),TrailBook,FRotator::ZeroRotator,.65f);
    }
}

void UHighlandMagicComponent::Spear()
{
    if (!bTrail) return;
    if (!bLearned) { CastNotice(TEXT("Find the grimoire to learn Bone Spear")); return; }
    if (TarnCasting::CastBoneSpear(*GetOwner(),true))
    {
        TarnHands::CastGesture(*GetOwner());
        UWarlockStoryAudioOptions::PlayCue(this,TEXT("Necromancy"));
    }
}

bool UHighlandMagicComponent::Complete() const
{
    if (!bLearned) return false;
    for (const auto& E : Patrol)
        if (!E.IsValid() || E->GetHealth()>0) return false;
    return true;
}

FString UHighlandMagicComponent::Objective() const
{
    if (Complete()) return TEXT("Trail cleared     /     Explore freely or press R to replay");
    const FVector P=GetOwner()->GetActorLocation();
    const double Distance=FVector::Dist(P,TrailBook);
    if (!bLearned && Distance<250.) return TEXT("E    Read the grimoire and learn Bone Spear");
    for (const auto& E : Patrol)
        if (E.IsValid() && E->GetHealth()>0 && FVector::Dist(P,E->GetActorLocation())<1250)
            return FString::Printf(TEXT("Beast    %d health     /     %d of 3 defeated"),FMath::CeilToInt(E->GetHealth()),
                Patrol.FilterByPredicate([](const auto& F){ return F.IsValid() && F->GetHealth()<=0; }).Num());
    if (!bLearned) return FString::Printf(TEXT("Follow the road to the grimoire    %d m"),FMath::CeilToInt32(Distance*.01));
    for (int32 I=0; I<Patrol.Num(); ++I)
        if (Patrol[I].IsValid() && Patrol[I]->GetHealth()>0)
            return FString::Printf(TEXT("Hunt the beast %s    %d m"),P.X<TrailStops[I].X ? TEXT("ahead") : TEXT("back along the road"),
                FMath::CeilToInt32(FVector::Dist(P,Patrol[I]->GetActorLocation())*.01));
    return TEXT("Waiting for the trail to load");
}

AActor* UHighlandMagicComponent::UpdateTrail(APlayerController& PC)
{
    UWorld& World=*GetWorld();
    const double Now=World.GetTimeSeconds();
    const auto* Vitals=GetOwner()->FindComponentByClass<UWarlockStoryResourcesComponent>();
    if ((Vitals && Vitals->GetHealth()<=0) || PC.WasInputKeyJustPressed(EKeys::R))
    {
        UGameplayStatics::OpenLevel(&World,FName(*World.GetMapName()));
        return nullptr;
    }
    if (Now>=NextSpawn)
    {
        NextSpawn=Now+.5;
        for (int32 I=0; I<Patrol.Num(); ++I)
            if (!Patrol[I].IsValid()) Patrol[I]=TarnEnemies::Spawn(World,TrailStops[I],I!=1);
    }
    if (PC.WasInputKeyJustPressed(EKeys::One) && TarnCasting::CastVoidPulse(*GetOwner()))
    {
        TarnHands::CastGesture(*GetOwner());
        UWarlockStoryAudioOptions::PlayCue(this,TEXT("Void"));
    }
    if (PC.WasInputKeyJustPressed(EKeys::Two) && TarnCasting::CastForceRepulsion(*GetOwner()))
    {
        TarnHands::CastGesture(*GetOwner());
        UWarlockStoryAudioOptions::PlayCue(this,TEXT("Gravity"));
    }
    if (PC.WasInputKeyJustPressed(EKeys::E)) ReadBook();
    if (PC.WasInputKeyJustPressed(EKeys::Three)) Spear();
    if (PC.WasInputKeyJustPressed(EKeys::Q)) { Step(4-Index); Fire(); }
    if (!Servant) return nullptr;
    const auto* Walker=Cast<UHighlandWalkerBody>(Servant);
    const FVector Origin=(Walker ? Walker->Ground : Servant->GetComponentLocation())+FVector(0,0,85);
    double Best=2200.;
    AWarlockStoryTestEnemy* Target=nullptr;
    for (const auto& E : Patrol)
    {
        if (!E.IsValid() || E->GetHealth()<=0) continue;
        const FVector Point=E->GetActorLocation();
        const double Range=FVector::Dist(Origin,Point);
        if (Range>=Best || FVector::Distance(GetOwner()->GetActorLocation(),Point)>1100.) continue;
        FCollisionQueryParams Query(NAME_None,false,GetOwner());
        Query.AddIgnoredActor(E.Get());
        if (World.LineTraceTestByChannel(Origin,Point,ECC_Visibility,Query)) continue;
        Best=Range;
        Target=E.Get();
    }
    if (Target && ServantAge>.65f && Now>=NextAttack && Best<=185.)
    {
        NextAttack=Now+1.32;
        if (UGameplayStatics::ApplyDamage(Target,22.f,&PC,GetOwner(),nullptr)>0)
        {
            HighlandServant::Strike(*Servant,Target->GetActorLocation());
            ++Strikes;
        }
    }
    return Target && Target->GetHealth()>0 ? Target : nullptr;
}

void UHighlandMagicComponent::TookHit(FVector Source)
{
    HitSource=Source;
    HurtAt=GetWorld()->GetTimeSeconds();
}

void UHighlandMagicComponent::LandedHit(bool bKilled)
{
    bKill=bKilled;
    HitAt=GetWorld()->GetTimeSeconds();
}

float UHighlandMagicComponent::DamageFlash() const
{
    return FMath::Clamp(1.f-float(GetWorld()->GetTimeSeconds()-HurtAt)/.72f,0.f,1.f);
}

float UHighlandMagicComponent::HitFlash() const
{
    return FMath::Clamp(1.f-float(GetWorld()->GetTimeSeconds()-HitAt)/(bKill ? .48f : .25f),0.f,1.f);
}

void UHighlandMagicComponent::CastNotice(const FString& Text,float Duration)
{
    CastHint=Text;
    NoticeUntil=GetWorld()->GetTimeSeconds()+Duration;
}

FString UHighlandMagicComponent::Notice() const
{
    return GetWorld()->GetTimeSeconds()<NoticeUntil ? CastHint : FString();
}
