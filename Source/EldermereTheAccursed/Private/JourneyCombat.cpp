#include "DemoJourney.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "Components/BoxComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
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
    if(Id==NativeSpell())++State.Road.Practice;
    if(Id==Starter::Drain)++State.DrainMastery;
    if(!Crimson() && Target.Life<=0 && Won())GrantMana(R->Hunger);
}

void UDemoJourney::RefreshAccess()
{
    C->Library[Starter::Bolt].Cost=0;
    C->Library[Starter::Bolt].Recharge=0;
    R->BondId=Crimson()?2:0;
    C->Profile=BondName();
    C->Library[Starter::Soul].Hue=Crimson()?FLinearColor(1,.56f,.47f):FLinearColor(.75f,.52f,1);
    C->Available.Reset();C->Slots.Init(-1,4);
    if(Learned())C->Available.Add(StarterId());
    if(CanUse(Starter::Soul))C->Available.Add(Starter::Soul);
    if(CanUse(NativeSpell()))C->Available.Add(NativeSpell());
    for(int I=0;I<State.Loadout.Num() && I<4;++I)
    {
        if(!Escaped() && I>0)continue;
        if(State.Loadout[I]==State.StarterKey() && Learned())C->Slots[I]=StarterId();
        if(State.Loadout[I]==NativeKey() && CanUse(NativeSpell()))C->Slots[I]=NativeSpell();
        if(State.Loadout[I]==TEXT("SoulStrike") && CanUse(Starter::Soul))C->Slots[I]=Starter::Soul;
    }
    C->Eligible=[this](int Id,FMark Mark){return !Dead && !StoryLocked() && !FailedSave && CanUse(Id) && CastLock<=0 &&
        (Id!=Starter::Drain || DrainEligible(Mark.Object.Get()));};
    C->OnInterrupted=[this](){EndDrain();};
    C->Channel=[this](int Id,FMark Target,float Dt){if(Id==Starter::Drain)SustainDrain(Target,Dt);};
    C->Deliver=[this](int Id,FMark Mark){
        CastLock=FMath::Clamp(CastSeconds,.1f,2.f);
        if(Escaped())C->Corruption=FMath::Clamp(C->Corruption+CorruptionGain,0.f,100.f);
        if(Id==Starter::Drain){BeginDrain(Mark);return;}
        if(Id==Starter::Pulse){Pulse();if(C->Corruption>=R->High)NextPulse=.39f;return;}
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
static AStaticMeshActor* Door(UDemoJourney& Journey,double X)
{
    auto* A=CryptMesh(Journey.W,{X,0,0},TEXT("/Game/Crypt02/SM_Portcullis"),{1,1,1});
    auto* Lock=NewObject<UBoxComponent>(A);
    Lock->SetupAttachment(A->GetRootComponent());
    Lock->SetRelativeLocation({0,0,150});
    Lock->SetBoxExtent({16,164,150});
    Lock->SetCanEverAffectNavigation(false);
    Lock->SetCollisionProfileName(TEXT("BlockAll"));
    Lock->RegisterComponent();
    return A;
}
static void Seal(UDemoJourney& Journey)
{
    auto* SealActor=CryptMesh(Journey.W,{-1660,0,109},TEXT("/Game/Crypt02/SM_GravenSeal"),{1,1,1});
    auto* Pick=NewObject<UBoxComponent>(SealActor);
    Pick->SetupAttachment(SealActor->GetRootComponent());
    Pick->SetBoxExtent({24,77,106});
    Pick->SetCanEverAffectNavigation(false);
    Pick->SetCollisionProfileName(TEXT("BlockAll"));
    Pick->RegisterComponent();
    auto* M=SealActor->GetStaticMeshComponent();
    auto* Glow=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Prototype/M_Cinder")),SealActor);
    Glow->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.48f,.14f,.79f));
    Glow->SetScalarParameterValue(TEXT("Glow"),Journey.LessFlash?1.3f:3.2f);
    M->SetMaterial(0,Glow);
    SealActor->Tags.Add(TEXT("Selectable"));
    Journey.Sigil=SealActor;
    if(Journey.Crimson())Journey.GrowHeart(SealActor);
}
void UDemoJourney::OnSeal(AActor* Object)
{
    if(!Object || Object!=Sigil.Get() || State.Stage!=EJ::Seal || W->GetActorLocation().X>=-1600)return;
    if(Crimson() && (C->Active!=Starter::Drain || DrainTarget.Get()!=Object || DrainElapsed<DrainSealSeconds))return;
    if(!Save(EJ::Gallery))return;
    if(!Crimson())R->Burst(Starter::Bolt,Sigil->GetActorLocation(),FVector::UpVector);
    Sigil->Destroy();Gate->Destroy();
    Notify(Crimson()?TEXT("A whisper    /    A thirsty little thing, wasn't it? Two more hearts beyond the door."):TEXT("The Void    /    The seal breaks. Two more behind it. Do you hear them?"));
    Encounter();
}
static void SizeCryptBeast(APracticeUnit& Unit,double Scale)
{
    // The pick capsule stays centred at 90 cm. Preserve the mesh's foot plane.
    Unit.SetActorScale3D(FVector(Scale));
    if(Unit.Beast)Unit.Beast->SetRelativeLocation(FVector(0,0,-90./Scale));
}
static void CryptBeast(APracticeUnit& U,bool Stag=false)
{
    const FString Root=TEXT("/Game/Stag02/");
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*(Root+(Stag?TEXT("SK_Stag02"):TEXT("SK_Tarn02"))));
    if(!Mesh)return;
    U.Beast->SetSkeletalMesh(Mesh);
    if(Stag)
    {
        U.Clips.Reset();
        for(const TCHAR* Clip:{TEXT("Idle"),TEXT("Run"),TEXT("Attack"),TEXT("Death"),TEXT("Charge"),TEXT("Stomp"),TEXT("Hazard")})
            U.Clips.Add(LoadObject<UAnimSequence>(nullptr,*(Root+TEXT("AN_Stag02_")+Clip)));
        U.Clips.Add(U.Clips[2].Get());
    }
    U.Clip=-1;
    U.Motion(0,0);
}
void UDemoJourney::Encounter()
{
    if(State.Stage<EJ::Arrival || Escaped())return;
    if(!Won() && !ExitDoor.IsValid())ExitDoor=Door(*this,3550);
    if(State.Stage<=EJ::Seal && !Gate.IsValid())Gate=Door(*this,-1620);
    if(State.Stage==EJ::Seal && !Sigil.IsValid())Seal(*this);
    const float Scale=.75f+.25f*State.Difficulty;
    if(State.Stage==EJ::Stag)
    {
        Gate=Door(*this,1100);
        auto* U=R->Unit({2180,0,0});
        CryptBeast(*U,true);
        SizeCryptBeast(*U,1.42);
        U->Life=U->MaxLife=BossHP*Scale;
        Boss=U;Pattern=0;Rest=.65f;Windup=Heat=0;
    }
    if(State.Stage==EJ::Gallery)
    {
        for(int I=0;I<2;++I)
        {
            auto* Foe=R->Unit(I?FVector(140,245,0):FVector(-405,-245,0));
            CryptBeast(*Foe);
            Foe->Life=Foe->MaxLife=R->BeastLife*Scale*(I?1.1f:.62f);
            Foe->Power=R->BeastPower*Scale*(I?.85f:.62f);
            if(I)SizeCryptBeast(*Foe,1.18);
        }
    }
    if(State.Stage==EJ::First)
    {
        auto* U=R->Unit({-4600,0,0});
        CryptBeast(*U);
        U->Life=U->MaxLife=R->BeastLife*.55f*Scale;
        U->Power=R->BeastPower*.6f*Scale;
    }
}
void UDemoJourney::Crypt(float Dt)
{
    auto Here=W->GetActorLocation();
    if(State.Stage==EJ::Arrival && !SeenWhisper && Here.Y>-1100)
    {
        SeenWhisper=true;
        Notify(Crimson()?TEXT("A whisper    /    You've gone quite pale. Come closer. Let me show you a remedy."):TEXT("A whisper    /    You can lie down beside them, or you can listen."));
    }
    if(State.Stage==EJ::Seal && !SeenHall && Here.X>-3150)
    {
        SeenHall=true;
        Notify(Crimson()?TEXT("Farmer    /    Something in the roots is beating. It's keeping the gate shut."):TEXT("Farmer    /    The roots are moving in a draught. There must be a way out."));
    }
    if(State.Stage==EJ::Victory && !SeenRoad && Here.X>3700)
    {
        SeenRoad=true;
        Notify(TEXT("Farmer    /    Smoke on the far bank. Someone there will know the road home."));
    }
    if(State.Stage==EJ::Stag){Stag(Dt);return;}
    if(State.Stage==EJ::Gallery && !Combat())
    {
        State.XP+=60;
        if(Save(EJ::Threshold))Notify(TEXT("Something is scraping its antlers against the tombs."));
        return;
    }
    if(State.Stage==EJ::First && !Combat())
    {
        State.XP+=25;
        if(Save(EJ::Seal)){Encounter();Notify(Crimson()?TEXT("A whisper    /    Delicious. Now drain the beating growth from the gate. Don't let go."):TEXT("The Void    /    See the violet knot on the oak doors? Split it."));}
        return;
    }
}
