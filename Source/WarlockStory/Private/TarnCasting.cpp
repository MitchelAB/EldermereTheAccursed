#include "TarnCasting.h"

#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "HighlandMagicComponent.h"
#include "HighlandSpellStudies.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "WarlockStoryNiagaraFx.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryResourcesComponent.h"
#include "WarlockStorySpellDefinition.h"

namespace
{
    using ETarnSchool = EWarlockStoryMagicSchool;

    APawn* TarnPlayer(AActor& Caster)
    {
        APawn* Player=Cast<APawn>(&Caster);
        UWorld* World=Caster.GetWorld();
        if (!Player || !Caster.HasAuthority() || !Player->IsLocallyControlled() || !Player->IsPlayerControlled()
            || !UHighlandMagicComponent::Enabled(World) || !FParse::Param(FCommandLine::Get(),TEXT("TarnAdventure")))
            return nullptr;
        const FString Map=World->GetMapName();
        return Map==TEXT("L_TarnTrail_WP") || Map==TEXT("L_TarnCliffs_WP") ? Player : nullptr;
    }

    bool TarnHostile(const APawn& Player, const AActor* Target)
    {
        if (!IsValid(Target) || Target==&Player || !Target->ActorHasTag(TEXT("TarnHostile"))) return false;
        const auto* Pawn=Cast<APawn>(Target);
        return !Pawn || !Pawn->IsPlayerControlled();
    }

    UTarnCastState* TarnState(APawn& Player)
    {
        if (auto* State=Player.FindComponentByClass<UTarnCastState>()) return State;
        auto* State=NewObject<UTarnCastState>(&Player);
        State->RegisterComponent();
        return State;
    }

    UWarlockStorySpellDefinition* AreaDefinition(UObject* Outer, bool bPulse)
    {
        const TCHAR* Id=bPulse ? TEXT("VoidPulse") : TEXT("ForceRepulsion");
        const auto School=bPulse ? ETarnSchool::Void : ETarnSchool::Gravity;
        const auto Mode=bPulse ? EWarlockStorySpellTargeting::CasterArea : EWarlockStorySpellTargeting::PhysicsPush;
        const FString Package=FString::Printf(TEXT("/Game/WarlockStory/Dev/Highland/Spells/DA_%s"),Id);
        if (FPackageName::DoesPackageExist(Package))
        {
            auto* Data=LoadObject<UWarlockStorySpellDefinition>(nullptr,*(Package+TEXT(".DA_")+Id));
            if (!Data || Data->CatalogueId!=FName(Id) || Data->School!=School || Data->Targeting!=Mode ||
                !Data->bPracticeOnly || !(Data->ManaCost>0.f && Data->CooldownSeconds>0.f)) return nullptr;
            if (bPulse)
                return Data->Damage>0.f && Data->AreaRadius>0.f && Data->EffectDuration>0.f &&
                    Data->EffectDuration<Data->CooldownSeconds ? Data : nullptr;
            return Data->Range>0.f && Data->PushSpeed>0.f ? Data : nullptr;
        }
        // Local standalone tuning only, until the optional study assets are authored.
        auto* Data=NewObject<UWarlockStorySpellDefinition>(Outer,NAME_None,RF_Transient);
        Data->CatalogueId=FName(Id);
        Data->School=School;
        Data->Targeting=Mode;
        Data->bPracticeOnly=true;
        Data->ManaCost=bPulse ? 18.f : 10.f;
        Data->CooldownSeconds=bPulse ? 1.8f : 1.3f;
        Data->AreaRadius=490.f;
        Data->EffectDuration=.45f;
        Data->Damage=bPulse ? 32.f : 0.f;
        Data->DamageType=UDamageType::StaticClass();
        Data->Range=750.f;
        Data->PushSpeed=850.f;
        return Data;
    }

    bool VisibleFrom(const APawn& Player, const FVector& Origin, const AActor& Target)
    {
        FHitResult Hit;
        return !Player.GetWorld()->LineTraceSingleByChannel(Hit,Origin,Target.GetActorLocation(),
            ECC_Visibility,FCollisionQueryParams(NAME_None,false,&Player)) || Hit.GetActor()==&Target;
    }

    const UWarlockStorySpellDefinition* TarnDefinition(ETarnSchool School)
    {
        const TCHAR* Id=nullptr;
        switch (School)
        {
        case ETarnSchool::Necromancy: Id=TEXT("RaiseTheDead"); break;
        case ETarnSchool::Void: Id=TEXT("VoidBolt"); break;
        case ETarnSchool::Blood: Id=TEXT("BloodLance"); break;
        case ETarnSchool::Shadow: Id=TEXT("ShadowLash"); break;
        case ETarnSchool::Soul: Id=TEXT("SoulStrike"); break;
        case ETarnSchool::Gravity: Id=TEXT("GravitationalPull"); break;
        default: return nullptr;
        }
        const FString Asset=FString::Printf(TEXT("/Game/WarlockStory/Campaign/Spells/DA_%s.DA_%s"),Id,Id);
        const auto* Spell=LoadObject<UWarlockStorySpellDefinition>(nullptr,*Asset);
        return Spell && Spell->School==School && Spell->CatalogueId==FName(Id) ? Spell : nullptr;
    }
}

UTarnCastState::UTarnCastState()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=false;
}

bool UTarnCastState::Pay(FName Id, float Mana, float Cooldown)
{
    auto* Resources=GetOwner()->FindComponentByClass<UWarlockStoryResourcesComponent>();
    const double Now=GetWorld()->GetTimeSeconds();
    if (!Resources || Resources->GetHealth()<=0.f) return false;
    auto* View=GetOwner()->FindComponentByClass<UHighlandMagicComponent>();
    if (Now<Ready.FindRef(Id))
    {
        if (View) View->CastNotice(TEXT("Spell cooling down"),float(Ready.FindRef(Id)-Now));
        return false;
    }
    if (!Resources->TrySpendMana(Mana))
    {
        if (View) View->CastNotice(FString::Printf(TEXT("Not enough mana   /   %d required"),FMath::CeilToInt(Mana)));
        return false;
    }
    if (View) View->CastNotice(FString(),0.f);
    Ready.Add(Id,Now+Cooldown);
    Resources->NotifyCombatActivity();
    return true;
}

void UTarnCastState::Launch(FVector Origin,FVector Direction,float Range,float Damage,float Speed,float Radius,bool bBone)
{
    FShot& Shot=Shots.Add_GetRef({Origin,Direction,Range,Damage,Speed,Radius,bBone,{}});
    if (bBone)
    {
        // Narrow ivory shaft and a dark crimson wake. The art is a placeholder.
        UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
        auto* Material=LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/WarlockStory/Dev/Dungeon/Studies/M_GraveBone.M_GraveBone"));
        auto* Shaft=NewObject<UStaticMeshComponent>(GetOwner());
        Shaft->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Shaft->SetCanEverAffectNavigation(false);
        Shaft->SetCastShadow(false);
        Shaft->SetStaticMesh(Mesh);
        Shaft->SetMaterial(0,Material);
        Shaft->SetWorldScale3D(FVector(.075,.075,.88));
        Shaft->SetWorldLocationAndRotation(Origin,FRotationMatrix::MakeFromZ(Direction).Rotator());
        Shaft->RegisterComponent();
        Shot.Shaft=Shaft;
        WarlockStoryNiagaraFx::Play(*GetOwner(),TEXT("NS_NecromancyMist"),Origin+Direction*130.,FRotator::ZeroRotator,.5f);
    }
    SetComponentTickEnabled(true);
}

void UTarnCastState::TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Fn)
{
    Super::TickComponent(Dt,Type,Fn);
    APawn* Player=TarnPlayer(*GetOwner());
    auto* Resources=GetOwner()->FindComponentByClass<UWarlockStoryResourcesComponent>();
    for (int32 I=Shots.Num()-1; I>=0; --I)
    {
        FShot& Shot=Shots[I];
        const float Step=FMath::Min(Shot.Speed*Dt,Shot.Remaining);
        const FVector End=Shot.Position+Shot.Direction*Step;
        FHitResult Hit;
        if (Player && Resources && Resources->GetHealth()>0.f)
        {
            if (!GetWorld()->SweepSingleByChannel(Hit,Shot.Position,End,FQuat::Identity,ECC_Visibility,
                FCollisionShape::MakeSphere(Shot.Radius),FCollisionQueryParams(NAME_None,false,Player)))
            {
                Shot.Position=End;
                if (auto* Mesh=Shot.Shaft.Get()) Mesh->SetWorldLocation(End);
                Shot.Remaining-=Step;
                if (Shot.Remaining>0.f) continue;
            }
            else
            {
                if (Shot.bBone)
                    WarlockStoryNiagaraFx::PlaySpellImpact(*Player,ETarnSchool::Necromancy,Hit.ImpactPoint,Shot.Direction,0.f);
                if (TarnHostile(*Player,Hit.GetActor()))
                    UGameplayStatics::ApplyDamage(Hit.GetActor(),Shot.Damage,Player->GetController(),Player,UDamageType::StaticClass());
            }
        }
        if (auto* Mesh=Shot.Shaft.Get()) Mesh->DestroyComponent();
        Shots.RemoveAtSwap(I);
    }
    if (!PulseTargets.IsEmpty()) AdvancePulse(Resources && Resources->GetHealth()>0.f ? Player : nullptr,Dt);
    if (Shots.IsEmpty() && PulseTargets.IsEmpty()) SetComponentTickEnabled(false);
}

void UTarnCastState::AdvancePulse(APawn* Player,float Dt)
{
    if (!Player || !Pulse)
    {
        PulseTargets.Reset();
        return;
    }
    PulseAge+=Dt;
    const float Radius=Pulse->AreaRadius*FMath::Min(1.f,PulseAge/Pulse->EffectDuration);
    for (int32 I=PulseTargets.Num()-1; I>=0; --I)
    {
        AActor* Target=PulseTargets[I].Get();
        if (TarnHostile(*Player,Target) && Target->GetActorEnableCollision())
        {
            const FVector Offset=Target->GetActorLocation()-PulseCenter;
            if (Offset.SizeSquared()>FMath::Square(Radius)) continue;
            if (VisibleFrom(*Player,PulseCenter,*Target))
            {
                WarlockStoryNiagaraFx::PlaySpellImpact(*Player,ETarnSchool::Void,Target->GetActorLocation(),Offset.GetSafeNormal(),0.f);
                UGameplayStatics::ApplyDamage(Target,Pulse->Damage,Player->GetController(),Player,Pulse->DamageType);
            }
        }
        PulseTargets.RemoveAtSwap(I);
    }
    if (PulseAge>=Pulse->EffectDuration) PulseTargets.Reset();
}

bool UTarnCastState::CastArea(bool bPulse)
{
    APawn* Player=TarnPlayer(*GetOwner());
    if (!Player || GetWorld()->GetMapName()!=TEXT("L_TarnTrail_WP")) return false;
    const auto* State=Player->GetPlayerState<AWarlockStoryPlayerState>();
    // No implicit unlock for a bound character, even on the development map.
    if (State && State->GetActiveEntity()) return false;
    auto& Data=bPulse ? Pulse : Repulsion;
    if (!Data) Data=AreaDefinition(this,bPulse);
    if (!Data || GetWorld()->GetTimeSeconds()<Ready.FindRef(Data->CatalogueId)) return false;
    const FVector Center=Player->GetActorLocation();
    const FVector Forward=FRotator(0.,Player->GetControlRotation().Yaw,0.).Vector();
    const float Radius=bPulse ? Data->AreaRadius : Data->Range;
    FCollisionObjectQueryParams Types;
    Types.AddObjectTypesToQuery(ECC_Pawn);
    Types.AddObjectTypesToQuery(ECC_WorldDynamic);
    TArray<FOverlapResult> Nearby;
    GetWorld()->OverlapMultiByObjectType(Nearby,Center,FQuat::Identity,Types,FCollisionShape::MakeSphere(Radius),
        FCollisionQueryParams(NAME_None,false,Player));
    TArray<TWeakObjectPtr<AActor>> Candidates;
    TMap<ACharacter*,FVector> Launches;
    float MassCost=0.f;
    for (const auto& Entry:Nearby)
    {
        AActor* Target=Entry.GetActor();
        if (!TarnHostile(*Player,Target)) continue;
        if (bPulse)
        {
            Candidates.AddUnique(Target);
            continue;
        }
        auto* Victim=Cast<ACharacter>(Target);
        if (!Victim || Launches.Contains(Victim)) continue;
        const FVector Delta=Victim->GetActorLocation()-Center;
        const FVector Ray=Delta.GetSafeNormal2D();
        if (Delta.SizeSquared()>FMath::Square(Radius) || FVector::DotProduct(Forward,Ray)<.73 ||
            !VisibleFrom(*Player,Center,*Victim)) continue;
        const float Mass=FMath::Clamp(Victim->GetCharacterMovement()->Mass/100.f,.25f,5.f);
        const float Size=FMath::Clamp(Victim->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()/90.f,.5f,3.f);
        const float Speed=Data->PushSpeed/FMath::Sqrt(Mass*Size);
        MassCost+=2.f*Mass*Data->PushSpeed/850.f;
        Launches.Add(Victim,Ray*Speed+FVector(0,0,110));
    }
    if (!Pay(Data->CatalogueId,Data->ManaCost+MassCost,Data->CooldownSeconds)) return false;
    HighlandSpellStudies::Wave(*Player,Center,Forward,bPulse,Radius,bPulse ? Data->EffectDuration : .30f);
    if (bPulse)
    {
        PulseCenter=Center;
        PulseAge=0.f;
        PulseTargets=MoveTemp(Candidates);
        if (!PulseTargets.IsEmpty()) SetComponentTickEnabled(true);
    }
    for (const auto& Entry:Launches)
        Entry.Key->LaunchCharacter(Entry.Value,true,true);
    return true;
}

bool TarnCasting::CastVoidPulse(AActor& Caster)
{
    APawn* Player=TarnPlayer(Caster);
    return Player && TarnState(*Player)->CastArea(true);
}

bool TarnCasting::CastForceRepulsion(AActor& Caster)
{
    APawn* Player=TarnPlayer(Caster);
    return Player && TarnState(*Player)->CastArea(false);
}

bool TarnCasting::Cast(AActor& Caster,ETarnSchool School,FVector AimStart,FVector AimEnd,AActor* Hit,bool /*bLearned*/)
{
    APawn* Player=TarnPlayer(Caster);
    if (!Player || AimStart.ContainsNaN() || AimEnd.ContainsNaN() || AimStart.Equals(AimEnd)
        || FVector::Dist(AimStart,Caster.GetActorLocation())>220.) return false;
    const auto* Spell=TarnDefinition(School);
    if (!Spell) return false;
    const auto* State=Player->GetPlayerState<AWarlockStoryPlayerState>();
    if (State && State->GetActiveEntity() && !State->CanUseSpell(Spell)) return false;
    auto* Runtime=TarnState(*Player);
    if (!Runtime->Pay(Spell->CatalogueId,Spell->ManaCost,Spell->CooldownSeconds)) return false;
    const FVector Direction=(AimEnd-AimStart).GetSafeNormal();
    if (Spell->Targeting==EWarlockStorySpellTargeting::Summon) return true;
    if (Spell->Targeting==EWarlockStorySpellTargeting::Projectile)
    {
        Runtime->Launch(AimStart,Direction,Spell->Range,Spell->Damage,Spell->ProjectileSpeed,Spell->ProjectileRadius,false);
        return true;
    }
    // Accepted casts spend mana even when they miss. Recheck the first blocking surface.
    FHitResult First;
    if (!TarnHostile(*Player,Hit) || !Caster.GetWorld()->LineTraceSingleByChannel(First,AimStart,
        AimStart+Direction*Spell->Range,ECC_Visibility,FCollisionQueryParams(NAME_None,false,Player)) ||
        First.GetActor()!=Hit) return true;
    if (School==ETarnSchool::Gravity)
    {
        if (auto* Victim=::Cast<ACharacter>(Hit))
        {
            const FVector Pull=(Player->GetActorLocation()-Victim->GetActorLocation()).GetSafeNormal2D();
            Victim->LaunchCharacter(Pull*Spell->EffectStrength+FVector(0,0,110),true,true);
        }
        return true;
    }
    const float Multiplier=School==ETarnSchool::Soul && Hit->ActorHasTag(TEXT("Spectral")) ? 1.5f : 1.f;
    UGameplayStatics::ApplyDamage(Hit,Spell->Damage*Multiplier,Player->GetController(),Player,Spell->DamageType);
    return true;
}

bool TarnCasting::CastBoneSpear(AActor& Caster,bool bLearned)
{
    APawn* Player=TarnPlayer(Caster);
    auto* PC=Player ? ::Cast<APlayerController>(Player->GetController()) : nullptr;
    if (!PC || !bLearned) return false;
    const auto* State=Player->GetPlayerState<AWarlockStoryPlayerState>();
    if (State && State->GetActiveEntity() && !State->GetActiveEntity()->AllowsSchool(ETarnSchool::Necromancy)) return false;
    auto* Runtime=TarnState(*Player);
    // Provisional tuning until the advanced catalogue is authored.
    if (!Runtime->Pay(TEXT("BoneSpear"),16.f,1.15f)) return false;
    FVector Eye;
    FRotator Rotation;
    PC->GetPlayerViewPoint(Eye,Rotation);
    Runtime->Launch(Eye,Rotation.Vector(),2000.f,34.f,2350.f,4.f,true);
    return true;
}
