#include "DemoJourney.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

using EJ=EJourney;

void UDemoJourney::GrantMana(float Amount)
{
    Gains.RemoveAll([this](const FGain& G){return Clock-G.At>=1.f;});
    float Available=ManaLimit;
    for(const auto& G:Gains)Available-=G.Amount;
    float Gain=FMath::Max(0.f,FMath::Min3(Amount,Available,C->MaxMana-C->Mana));
    if(Gain>0){C->Mana+=Gain;Gains.Add({Clock,Gain});}
}

void UDemoJourney::OnHit(int Id,APracticeUnit& Target)
{
    if(!CanUse(Id) || Target.bDummy || Target.Load || !Target.ActorHasTag(TEXT("Enemy")))return;
    if(Id==Starter::Bolt){GrantMana(HitMana);++State.BoltMastery;}
    if(Id==Starter::Soul)++State.SoulMastery;
    if(Target.Life<=0 && Won())GrantMana(R->Hunger);
}

void UDemoJourney::RefreshAccess()
{
    C->Library[Starter::Bolt].Cost=0;
    C->Library[Starter::Bolt].Recharge=0;
    C->Library[Starter::Soul].Hue={.75f,.52f,1};
    C->Available.Reset();C->Slots.Init(-1,4);
    if(Learned())C->Available.Add(Starter::Bolt);
    if(CanUse(Starter::Soul))C->Available.Add(Starter::Soul);
    for(int I=0;I<State.Loadout.Num() && I<4;++I)
    {
        if(!Escaped() && I>0)continue;
        if(State.Loadout[I]==TEXT("VoidBolt") && Learned())C->Slots[I]=Starter::Bolt;
        if(State.Loadout[I]==TEXT("SoulStrike") && CanUse(Starter::Soul))C->Slots[I]=Starter::Soul;
    }
    C->Eligible=[this](int Id,FMark Mark){return !Dead && !StoryLocked() && !FailedSave && CanUse(Id) && CastLock<=0;};
    C->Deliver=[this](int Id,FMark Mark){
        CastLock=FMath::Clamp(CastSeconds,.1f,2.f);
        if(Escaped())C->Corruption=FMath::Clamp(C->Corruption+CorruptionGain,0.f,100.f);
        R->CastSpell(Id,Mark);
    };
}

static AStaticMeshActor* CryptMesh(AWalker* W,FVector At,const TCHAR* Path,FVector Size,bool Block=false)
{
    auto* Actor=W->GetWorld()->SpawnActor<AStaticMeshActor>(At,FRotator::ZeroRotator);
    auto* Mesh=Actor->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Path));
    Mesh->SetCollisionEnabled(Block?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
    Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    Mesh->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Mesh->SetWorldScale3D(Size);
    return Actor;
}
static void Door(UDemoJourney& Journey)
{
    auto* A=CryptMesh(Journey.W,{0,0,124},TEXT("/Engine/BasicShapes/Cube"),{.36,2.64,2.48},true);
    A->GetStaticMeshComponent()->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/WarlockStory/Dev/ArcaneKit/M_ArcaneIron")));
    Journey.Gate=A;
}
static void Seal(UDemoJourney& Journey)
{
    auto* SealActor=CryptMesh(Journey.W,{-60,0,100},TEXT("/Engine/BasicShapes/Sphere"),{.32,1.1,1.1},true);
    auto* M=SealActor->GetStaticMeshComponent();
    auto* Glow=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Prototype/M_Cinder")),SealActor);
    Glow->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.42f,.09f,.82f));
    Glow->SetScalarParameterValue(TEXT("Glow"),2);
    M->SetMaterial(0,Glow);
    SealActor->Tags.Add(TEXT("Selectable"));
    Journey.Sigil=SealActor;
}
void UDemoJourney::OnSeal(AActor* Object)
{
    if(!Object || Object!=Sigil.Get() || State.Stage!=EJ::Seal || W->GetActorLocation().X>=0)return;
    if(!Save(EJ::Gallery))return;
    Sigil->Destroy();Gate->Destroy();
    Notify(TEXT("The Void    /    The seal yields. Keep stone between you and their claws."));
    Encounter();
}
static void SizeCryptBeast(APracticeUnit& Unit,double Scale)
{
    // The pick capsule stays centred at 90 cm. Preserve the mesh's foot plane.
    Unit.SetActorScale3D(FVector(Scale));
    if(Unit.Beast)Unit.Beast->SetRelativeLocation(FVector(0,0,-90./Scale));
}
void UDemoJourney::Encounter()
{
    if(State.Stage>=EJ::Arrival && State.Stage<=EJ::Victory && !R->ActorHasTag(TEXT("CryptBed")))
    {
        R->Tags.Add(TEXT("CryptBed"));
        auto* Bed=CryptMesh(W,{0,0,-115},TEXT("/Engine/BasicShapes/Cube"),{210,210,.5},false);
        Bed->GetStaticMeshComponent()->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/WarlockStory/Dev/ArcaneKit/M_ArcaneIron")));
    }
    if(State.Stage>=EJ::Arrival && State.Stage<=EJ::Seal && !Gate.IsValid())Door(*this);
    if(State.Stage==EJ::Seal && !Sigil.IsValid())Seal(*this);
    const float Scale=.75f+.25f*State.Difficulty;
    if(State.Stage==EJ::Stag)
    {
        Door(*this);
        auto* U=R->Unit({1510,0,0});
        SizeCryptBeast(*U,1.42);
        U->Life=U->MaxLife=BossHP*Scale;
        Boss=U;Pattern=0;Rest=.65f;Windup=Heat=0;
    }
    if(State.Stage==EJ::Gallery)
    {
        for(int I=0;I<2;++I)
        {
            auto* Foe=R->Unit(I?FVector(1030,330,0):FVector(640,-365,0));
            Foe->Life=Foe->MaxLife=R->BeastLife*Scale*(I?1.1f:.62f);
            Foe->Power=R->BeastPower*Scale*(I?.85f:.62f);
            if(I)SizeCryptBeast(*Foe,1.18);
        }
    }
    if(State.Stage==EJ::First)
    {
        auto* U=R->Unit({-798,-972,0});
        U->Life=U->MaxLife=R->BeastLife*.55f*Scale;
        U->Power=R->BeastPower*.6f*Scale;
    }
}
void UDemoJourney::Crypt(float Dt)
{
    if(State.Stage==EJ::Stag){Stag(Dt);return;}
    if(State.Stage==EJ::Gallery && !Combat())
    {
        State.XP+=60;
        if(Save(EJ::Threshold))Notify(TEXT("The gallery falls silent. A heavy tread echoes beyond."));
        return;
    }
    if(State.Stage==EJ::First && !Combat())
    {
        State.XP+=25;
        if(Save(EJ::Seal)){Encounter();Notify(TEXT("The Void    /    A fracture. Strike it with your bolt."));}
        return;
    }
}
