#include "Preview.h"
#include "Animation/AnimSequence.h"
#include "Arcana.h"
#include "TrialRange.h"
#include "DemoJourney.h"
#include "BloodFlow.h"
#include "BurialDress.h"
#include "Motion02.h"
#include "Components/AudioComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"

namespace Duet
{
static void Spark(AActor* Owner,FVector P,const TCHAR* Suffix)
{
    if(!FApp::CanEverRender())return;
    FString Path=FString(TEXT("/Game/WarlockStory/Dev/Effects/Niagara/NS_VigilVoid"))+Suffix;
    if(auto* Fx=LoadObject<UNiagaraSystem>(nullptr,*Path))
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(Owner,Fx,P,Owner->GetActorRotation());
}
static bool Sight(AActor* A,AActor* B)
{
    if(!A || !B || A->GetWorld()!=B->GetWorld())return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(PreviewSight),false,A);
    Q.AddIgnoredActor(B);
    FHitResult Hit;
    return !A->GetWorld()->LineTraceSingleByObjectType(Hit,A->GetActorLocation(),B->GetActorLocation(),FCollisionObjectQueryParams(ECC_WorldStatic),Q);
}
static bool Proof(){return FParse::Param(FCommandLine::Get(),TEXT("MPProbe"));}
}
APreviewHero::APreviewHero()
{
    bSessionActor=true;
    GetCharacterMovement()->bRunPhysicsWithNoController=true;
    bReplicates=true;bAlwaysRelevant=true;
    SetReplicateMovement(true);SetNetUpdateFrequency(35);
    GetCharacterMovement()->NetworkSmoothingMode=ENetworkSmoothingMode::Exponential;
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    GetCapsuleComponent()->SetCanEverAffectNavigation(false);
}
void APreviewHero::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APreviewHero,Nameplate);DOREPLIFETIME(APreviewHero,Blood);
    DOREPLIFETIME(APreviewHero,HP);DOREPLIFETIME(APreviewHero,MP);
    DOREPLIFETIME(APreviewHero,Link);DOREPLIFETIME(APreviewHero,Aim);
    DOREPLIFETIME(APreviewHero,CastId);DOREPLIFETIME(APreviewHero,TickId);
    DOREPLIFETIME(APreviewHero,RollId);DOREPLIFETIME(APreviewHero,Recovering);
}
void APreviewHero::BeginPlay()
{
    Super::BeginPlay();
    if(HasAuthority())GetCharacterMovement()->SetMovementMode(MOVE_Falling);
    Arts->SetComponentTickEnabled(false);
    Look=NewObject<UDemoJourney>(GetGameInstance());
    Look->W=this;Look->C=Arts;Look->State.Stage=EJourney::Settlement;
    Look->State.Claimed=Look->State.Equipped=true;
    Arts->Library.Init(FArt{TEXT("Void Bolt"),EAim::Direction,ERhythm::Instant,0,0,1400,.43f,38,{.51f,.11f,1}},7);
    Arts->Library[Starter::Drain].Duration=.28f;
}
void APreviewHero::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Look){BloodFlow::Reset(*Look);Look->EndDrain();}
    Super::EndPlay(Reason);
}
void APreviewHero::Gain(float Amount)
{
    if(!HasAuthority() || HP<=0)return;
    double Time=GetWorld()->GetTimeSeconds();
    Ledger.RemoveAll([Time](auto& X){return Time-X.Key>=1.;});
    float Budget=Look->ManaLimit;
    for(const auto& Entry:Ledger)Budget-=Entry.Value;
    const float Accepted=FMath::Min3(Amount,100-MP,Budget);
    if(Accepted>0){MP+=Accepted;Ledger.Emplace(Time,Accepted);}
}
void APreviewHero::Cancel()
{
    if(HasAuthority()){Link=nullptr;Contact=0;LeaseUntil=0;}
}
void APreviewHero::Damage(float Amount)
{
    if(!HasAuthority() || Recovering || GetWorld()->GetTimeSeconds()<InvulnerableUntil)return;
    HP=FMath::Max(0.f,HP-Amount);
    if(HP==0)
    {
        Cancel();StopRoute();Recovering=true;ReviveAt=GetWorld()->GetTimeSeconds()+3;
        UE_LOG(LogTemp,Display,TEXT("MP defeat"));
    }
}
bool APreviewHero::CanReach(APreviewFoe* Target) const
{
    return HasAuthority() && IsValid(Target) && Target->HP>0 && Target->GetWorld()==GetWorld() &&
        HP>0 && !Recovering && !IsRolling() &&
        FVector::Dist(GetActorLocation(),Target->GetActorLocation())<=Look->DrainRange && Duet::Sight(const_cast<APreviewHero*>(this),Target);
}
void APreviewHero::Apply(APreviewFoe& Target,float Power)
{
    if(!HasAuthority() || Recovering || HP<=0 || Target.HP<=0 || Power<=0)return;
    const float Loss=FMath::Min(Target.HP,Power);
    Target.HP-=Loss;++Target.Hit;
    const float BeforeHP=HP,BeforeMP=MP;
    if(Blood)
    {
        HP=FMath::Min(100.f,HP+Look->DrainHealing*Loss/Power+Look->VitalityShare*Loss);
        Gain(Look->DrainMana*Loss/Power);
        ++TickId;
    }
    else
    {
        Gain(Look->HitMana);
        if(Target.HP<=0)Gain(GetDefault<ATrialRange>()->Hunger);
    }
    if(Duet::Proof())UE_LOG(LogTemp,Display,TEXT("MP hit %d hp %.2f mp %.2f foe %.2f"),int(Blood),HP-BeforeHP,MP-BeforeMP,Target.HP);
    if(Target.HP<=0)
    {
        Target.ResetAt=GetWorld()->GetTimeSeconds()+12;
        Target.Telling=false;Target.GetCharacterMovement()->StopMovementImmediately();
        UE_LOG(LogTemp,Display,TEXT("MP enemy defeated"));
        for(TActorIterator<APreviewHero> It(GetWorld());It;++It)if(It->Link==&Target)It->Cancel();
    }
}
void APreviewHero::Fire(FVector P,APreviewFoe* Target)
{
    const double T=GetWorld()->GetTimeSeconds();
    if(!HasAuthority() || T<NextCast || HP<=0 || Recovering || IsRolling() || Link || P.ContainsNaN())return;
    const auto From=GetActorLocation();
    if(Blood)
    {
        if(!CanReach(Target) || MP<Look->DrainCost)return;
        Link=Target;P=Target->GetActorLocation();
        MP-=Look->DrainCost;Contact=0;LeaseUntil=T+.65;
    }
    else
    {
        if(Target)
        {
            if(!IsValid(Target) || Target->HP<=0 || !Duet::Sight(this,Target))return;
            P=Target->GetActorLocation();
        }
        if(FVector::Dist2D(P,From)<10 || FVector::Dist(P,From)>1450)return;
        const FVector V=(P-From).GetSafeNormal();
        auto* Shot=GetWorld()->SpawnActor<APreviewBolt>(From,V.Rotation());
        if(!Shot)return;
        Shot->Caster=this;Shot->Velocity=V*1380;
    }
    Aim=P;NextCast=T+FMath::Max(.2f,Look->CastSeconds);++CastId;
    if(!Walking())SetActorRotation(FRotator(0,(P-From).Rotation().Yaw,0));
    ForceNetUpdate();
    if(Duet::Proof())UE_LOG(LogTemp,Display,TEXT("MP accepted cast %d mana %.2f"),int(Blood),MP);
}
void APreviewHero::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Look || Nameplate.IsEmpty())return;
    if(HasAuthority())
    {
        const double T=GetWorld()->GetTimeSeconds();
        if(GetActorLocation().Z< -2500 || FMath::Max(FMath::Abs(GetActorLocation().X),FMath::Abs(GetActorLocation().Y))>48850)
        {Recovering=true;ReviveAt=T;Cancel();StopRoute();}
        if(Recovering && T>=ReviveAt)
        {
            SetActorLocation(FVector(800,416,350),false,nullptr,ETeleportType::TeleportPhysics);
            GetCharacterMovement()->StopMovementImmediately();
            Recovering=false;HP=MP=100;InvulnerableUntil=T+2;
            UE_LOG(LogTemp,Display,TEXT("MP recovered at settlement"));
        }
        bool Combat=false;
        for(TActorIterator<APreviewFoe> It(GetWorld());It;++It)
            if(It->HP>0 && FVector::Dist2D(It->GetActorLocation(),GetActorLocation())<1500){Combat=true;break;}
        Gain(Dt*(Combat?Look->FightRegen:Look->PeaceRegen));
        if(Link)
        {
            if(!CanReach(Link) || T>LeaseUntil)Cancel();
            else
            {
                Contact+=Dt;
                const float Interval=FMath::Max(.1f,Look->DrainInterval);
                while(Link && Contact>=Interval){Contact-=Interval;Apply(*Link,Look->DrainDamage);}
            }
        }
    }
    Effects(Dt);
}
APreviewBolt::APreviewBolt()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    bReplicates=true;SetReplicateMovement(true);SetNetUpdateFrequency(45);
    PrimaryActorTick.bCanEverTick=true;
}
void APreviewBolt::BeginPlay()
{
    Super::BeginPlay();
    if(HasAuthority())SetLifeSpan(1.05f);
    if(FApp::CanEverRender())
    {
        Duet::Spark(this,GetActorLocation(),TEXT(""));
        auto* FX=LoadObject<UNiagaraSystem>(nullptr,TEXT("/Game/WarlockStory/Dev/Effects/Niagara/NS_VigilVoidFlight"));
        if(FX)UNiagaraFunctionLibrary::SpawnSystemAttached(FX,GetRootComponent(),NAME_None,FVector::ZeroVector,FRotator::ZeroRotator,EAttachLocation::SnapToTarget,true);
    }
}
void APreviewBolt::Impact_Implementation(FVector_NetQuantize Where){Duet::Spark(this,Where,TEXT("Impact"));}
void APreviewBolt::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!HasAuthority())return;
    auto* Source=Caster.Get();
    if(!Source || Source->Recovering){Destroy();return;}
    const FVector A=GetActorLocation(),B=A+Velocity*Dt;
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(PreviewBolt),false,Source);
    if(GetWorld()->SweepSingleByChannel(Hit,A,B,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(15),Q))
    {
        if(auto* Foe=Cast<APreviewFoe>(Hit.GetActor()))Source->Apply(*Foe,38);
        Impact(Hit.ImpactPoint);Destroy();return;
    }
    SetActorLocation(B);
}

void APreviewHero::Effects(float Dt)
{
    if(!Styled)
    {
        Look->State.Bond=Blood?TEXT("CrimsonSovereign"):TEXT("UnboundVoid");
        if(FApp::CanEverRender())BurialDress::Fit(GetMesh(),TEXT("Farmer"),Look);
        if(FApp::CanEverRender())BurialDress::Mantle(GetMesh(),Blood,true);
        Styled=true;
    }
    if(SeenRoll!=RollId && !HasAuthority()){RemoteRoll=.21f;DodgeLeft=DodgeCooldown;}
    RemoteRoll=FMath::Max(0.f,RemoteRoll-Dt);
    SeenRoll=RollId;
    if(!FApp::CanEverRender())return;
    Arts->PreviewPose(CastId!=SeenCast && !Blood,Link!=nullptr,Link?Link->GetActorLocation():FVector(Aim),Dt);
    SeenCast=CastId;
    if(Link)
    {
        Look->DrainTarget=Link.Get();Look->DrainPulse=SeenTick!=TickId?1:FMath::Max(0.f,Look->DrainPulse-Dt*5);
        SeenTick=TickId;
        Look->DrainSound();
        if(Look->Breath.IsValid())Look->Breath->SetVolumeMultiplier(bSessionCamera?.34f:.12f);
    }
    else if(Look->Breath.IsValid() || Look->DrainTarget.IsValid())Look->EndDrain();
    if(Blood)BloodFlow::Tick(*Look,Dt);
}
APreviewFoe::APreviewFoe()
{
    bReplicates=true;SetReplicateMovement(true);SetNetUpdateFrequency(25);
    PrimaryActorTick.bCanEverTick=true;
    GetCapsuleComponent()->InitCapsuleSize(57,90);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    GetCapsuleComponent()->SetCanEverAffectNavigation(false);
    GetCharacterMovement()->bRunPhysicsWithNoController=true;
    GetCharacterMovement()->MaxWalkSpeed=207;
}
void APreviewFoe::BeginPlay()
{
    Super::BeginPlay();Home=GetActorLocation();
    if(!FApp::CanEverRender())return;
    FString Base=TEXT("/Game/WarlockStory/Dev/Highland/Beast/");
    GetMesh()->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,*(Base+TEXT("SK_TarnBeast"))));
    GetMesh()->SetRelativeLocation({0,0,-90});
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    for(auto Part:{TEXT("Idle"),TEXT("Run"),TEXT("Attack"),TEXT("Death")})
        Clips.Add(LoadObject<UAnimSequence>(nullptr,*(Base+TEXT("AN_TarnBeast_")+Part)));
}
void APreviewFoe::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APreviewFoe,HP);DOREPLIFETIME(APreviewFoe,Telling);DOREPLIFETIME(APreviewFoe,Hit);
}
void APreviewFoe::Tick(float Dt)
{
    Super::Tick(Dt);
    if(HasAuthority())
    {
        double T=GetWorld()->GetTimeSeconds();
        FVector At=GetActorLocation();
        if(HP<=0)
        {
            if(T>ResetAt){HP=155;SetActorLocation(Home);Next=T+1;}
        }
        else if(Telling)
        {
            if(T>=Next)
            {
                if(auto* Victim=Prey.Get();Victim && FVector::Dist(At,Victim->GetActorLocation())<213 && Duet::Sight(this,Victim))Victim->Damage(14);
                Telling=false;Next=T+.93;
            }
        }
        else
        {
            double Range=880;
            APreviewHero* Victim=nullptr;
            for(TActorIterator<APreviewHero> It(GetWorld());It;++It)
            {
                double D=FVector::Dist(At,It->GetActorLocation());
                if(!It->Recovering && D<Range && Duet::Sight(this,*It)){Range=D;Victim=*It;}
            }
            FVector D=((Victim?Victim->GetActorLocation():Home)-At).GetSafeNormal2D();
            if(Victim || FVector::Dist2D(Home,At)>80)
            {
                SetActorRotation(D.Rotation());
                if(Range>149)AddMovementInput(D,1,true);
                else if(T>=Next){Prey=Victim;Telling=true;Next=T+.62;}
            }
        }
    }
    int Pose=HP<=0?3:Telling?2:GetVelocity().Size2D()>8?1:0;
    if(Pose!=LastPose && Clips.IsValidIndex(Pose) && Clips[Pose])
    {GetMesh()->PlayAnimation(Clips[Pose],Pose<2);LastPose=Pose;}
    if(Hit!=SeenHit){SeenHit=Hit;GetMesh()->SetRelativeLocation({-7,0,-90});}
    else GetMesh()->SetRelativeLocation(FMath::VInterpTo(GetMesh()->GetRelativeLocation(),FVector(0,0,-90),Dt,18));
}
