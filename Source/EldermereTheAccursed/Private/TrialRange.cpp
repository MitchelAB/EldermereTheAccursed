#include "TrialRange.h"
#include "DemoJourney.h"
#include "Grounds.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "NiagaraSystem.h"
#include "NavigationSystem.h"
#include "Engine/World.h"
using namespace Starter;

ATrialRange::ATrialRange(){PrimaryActorTick.bCanEverTick=true;}

void ATrialRange::Open(AWalker& Player)
{
    Hero=&Player;
    bVale=GetWorld()->GetMapName().EndsWith(TEXT("L_ValemereStudy"));
    TrailStart=Hero->GetActorLocation();
    C=Hero->Arts;
    struct FEntry {const TCHAR* Title;const TCHAR* School;EAim Aim;FLinearColor Color;};
    static const FEntry Entries[]={
        {TEXT("Void Bolt"),TEXT("Void"),EAim::Direction,{.57f,.16f,1}},
        {TEXT("Gravity Pull"),TEXT("Gravity"),EAim::Pull,{.55f,.71f,1}},
        {TEXT("Soul Strike"),TEXT("Soul"),EAim::Enemy,{.82f,1,1}},
        {TEXT("Raise the Dead"),TEXT("Necromancy"),EAim::Raise,{.94f,.77f,.51f}},
        {TEXT("Shadow Lash"),TEXT("Shadow"),EAim::Direction,{.46f,.43f,.87f}},
        {TEXT("Blood Lance"),TEXT("Blood"),EAim::Direction,{1,.11f,.07f}}
    };
    if(!ensure(Tuning.Num()==6))return;
    for(int I=0;I<6;++I)
    {
        const auto& E=Entries[I];
        TArray<FString> Data;
        Tuning[I].ParseIntoArray(Data,TEXT(","));
        if(!ensure(Data.Num()==5))return;
        auto V=[&](int N){return FCString::Atof(*Data[N]);};
        C->Library.Add(FArt{E.Title,E.Aim,I==Raise?ERhythm::Charged:ERhythm::Instant,V(0),V(1),V(2),V(3),V(4),E.Color,I==Raise,I==Lash});
        for(auto Suffix:{TEXT(""),TEXT("Impact"),TEXT("Flight")})
        {
            if(*Suffix=='F' && (I==Raise || I==Gravity)){Fx.Add(nullptr);continue;}
            FString Path=FString(TEXT("/Game/WarlockStory/Dev/Effects/Niagara/NS_Vigil"))+E.School+Suffix;
            Fx.Add(LoadObject<UNiagaraSystem>(nullptr,*Path));
        }
    }
    Cloth=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Prototype/M_Wool")),this);
    for(int I=0;I<Hero->GetMesh()->GetNumMaterials();++I)Hero->GetMesh()->SetMaterial(I,Cloth);
    C->Deliver=[this](int Id,FMark Mark){CastSpell(Id,Mark);};
    C->Eligible=[this](int Id,FMark Mark)
    {
        if(Id==Raise)return CanRaise(Mark);
        if(Id==Gravity && Mark.Object.IsValid())
        {
            auto* U=Cast<APracticeUnit>(Mark.Object.Get());
            return (U && !U->bDummy && U->Life>0 && !U->Load) || Stones.Contains(Cast<AStaticMeshActor>(Mark.Object.Get()));
        }
        return true;
    };
    C->ManaCost=[this](int Id,FMark Mark)
    {
        float Cost=C->Library[Id].Cost;
        if(Id==Gravity)
        {
            auto* S=Cast<AStaticMeshActor>(Mark.Object.Get());
            Cost+=(S && S->GetStaticMeshComponent()->IsSimulatingPhysics()?S->GetStaticMeshComponent()->GetMass():80.f)*.08f;
        }
        return Cost;
    };
    C->LifeCost=[this](int Id){return Id==Lance && C->Corruption>=High?BloodToll:0.f;};
    // Campaign uses the shared spell presentation but never Select or ResetCourt.
    if(UDemoJourney::Enabled())
    {
        Story=GetGameInstance()->GetSubsystem<UDemoJourney>();
        Story->Enter(*this);
        return;
    }
    Select(0);
    bVerify=FParse::Param(FCommandLine::Get(),TEXT("BondCheck"));
    bMeasure=FParse::Param(FCommandLine::Get(),TEXT("PerfCheck"));
}
void ATrialRange::SetCorruption(float Level)
{
    if(Story)return;
    C->Corruption=FMath::Clamp(Level,0.f,100.f);
    Cloth->SetVectorParameterValue(TEXT("Tint"),FLinearColor::LerpUsingHSV(FLinearColor(.28f,.22f,.16f),
        C->Library[C->Available[0]].Hue*.24f,C->Corruption/100));
}
void ATrialRange::Select(int Bond)
{
    if(Story || !HasAuthority() || Bond<0 || Bond>2)return;
    static const TCHAR* Names[]={TEXT("The Unbound Void"),TEXT("The Withered King"),TEXT("The Crimson Sovereign")};
    static const TArray<int32> Starts[]={{Bolt,Gravity,Soul},{Raise,Lash,Soul},{Lance,Soul}};
    C->Interrupt();
    BondId=Bond;
    C->Profile=Names[Bond];
    static const FLinearColor SoulTint[]={{.75f,.52f,1},{.83f,.97f,.78f},{1,.56f,.47f}};
    C->Library[Soul].Hue=SoulTint[Bond];
    C->Available=Starts[Bond];
    C->Affinity=[this](int Id){return Starts[BondId].Contains(Id);};
    C->Slots.Init(-1,4);
    for(int I=0;I<C->Available.Num();++I)C->Equip(I,C->Available[I]);
    SetCorruption(0);
    ResetCourt();
}
void ATrialRange::ResetCourt()
{
    if(Story)return;
    for(auto& S:Shots)if(S.Light.IsValid())S.Light->Destroy();
    Shots.Reset();
    Hits.Reset();
    for(auto& A:Units)if(IsValid(A))A->Destroy();
    for(auto& A:Stones)if(IsValid(A))A->Destroy();
    Units.Reset();
    Stones.Reset();
    Down=0;
    C->Restore();
    Hero->StopRoute();
    Hero->DodgeLeft=0;
    if(bVale)
    {
        Hero->SetActorLocation(TrailStart,false,nullptr,ETeleportType::TeleportPhysics);
        return;
    }
    Hero->SetActorLocation(FVector(-720,-260,93),false,nullptr,ETeleportType::TeleportPhysics);
    Unit({-770,-1010,0},0,true);
    Unit({1120,180,0});
    Unit({1490,-595,0});
    for(int I=0;I<3;++I)
    {
        auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(FVector(-1050-145*I,70+160*I,70),FRotator::ZeroRotator);
        auto* M=A->GetStaticMeshComponent();
        M->SetMobility(EComponentMobility::Movable);
        M->SetCanEverAffectNavigation(false);
        M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere")));
        M->SetVisibility(false,false);
        M->SetCollisionProfileName(TEXT("PhysicsActor"));
        M->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        M->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
        M->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
        M->SetWorldScale3D(FVector(.74+.12*I));
        auto* Skin=NewObject<UStaticMeshComponent>(A);
        Skin->SetupAttachment(M);
        Skin->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/WarlockStory/Dev/ArcaneKit/SM_ArcaneDebris")));
        Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        const auto Box=Skin->GetStaticMesh()->GetBounds();
        const double Factor=55./Box.BoxExtent.GetMax();
        Skin->SetRelativeScale3D(FVector(Factor));
        Skin->SetRelativeLocation(-Box.Origin*Factor);
        Skin->RegisterComponent();
        A->Tags={TEXT("Stone"),TEXT("Selectable")};
        if(I==2)A->Tags.Add(TEXT("Protected"));
        else
        {
            M->SetSimulatePhysics(true);
            M->SetMassOverrideInKg(NAME_None,I?95:24,true);
            M->SetLinearDamping(2.8f);
            M->SetAngularDamping(3);
            M->SetUseCCD(true);
        }
        Stones.Add(A);
    }
}
APracticeUnit* ATrialRange::Unit(FVector Feet,int Load,bool Dummy)
{
    auto* U=GetWorld()->SpawnActor<APracticeUnit>(Feet+FVector(0,0,90),FRotator(0,175,0));
    U->SetOwner(Load?Hero.Get():nullptr);
    U->Load=Load;
    U->Dress(Load>0,Dummy);
    const float Factor=ServantBonus*(Load==2?1.55f:1.f)*(C->Corruption>=High?1.3f:1.f);
    U->Life=U->MaxLife=Dummy?350:(Load?72*Factor:BeastLife);
    U->Power=Load?Factor*C->Library[Raise].Power:BeastPower;
    U->bRebel=Load && C->Corruption>=High && FMath::FRand()<.2f;
    Units.Add(U);
    return U;
}
int ATrialRange::Used() const
{
    int N=0;
    for(const auto& U:Units)if(U->Life>0)N+=U->Load;
    return N;
}
bool ATrialRange::CanRaise(FMark Mark) const
{
    auto* Body=Cast<APracticeUnit>(Mark.Object.Get());
    if(Mark.Object.IsValid() && (!Body || Body->Life>0 || !Body->ActorHasTag("Remains")))return false;
    if(Used()+(Body?2:1)>Capacity)return false;
    FNavLocation Ground;
    auto* Nav=UNavigationSystemV1::GetCurrent(GetWorld());
    return Nav && Nav->ProjectPointToNavigation(Body?Body->GetActorLocation()-FVector(0,0,90):Mark.Point,Ground,FVector(25,25,50));
}
void ATrialRange::Dismiss()
{
    C->Interrupt();
    for(auto& U:Units)if(U->Load && U->Life>0)Strike(-1,*U,U->Life);
}
void ATrialRange::Wave()
{
    if(Story)return;
    if(Units.Num()>14)return;
    FNavLocation P;
    auto* Nav=UNavigationSystemV1::GetCurrent(GetWorld());
    for(FVector Offset:{FVector(0,600,-90),FVector(-520,0,-90),FVector(535,0,-90),FVector(0,-530,-90)})
        if(Nav && Nav->ProjectPointToNavigation(Hero->GetActorLocation()+Offset,P,FVector(75,75,60)))
        {
            if(Units.ContainsByPredicate([&](const auto& U){return U->Life>0 && FVector::Dist2D(U->GetActorLocation(),P.Location)<160;}))continue;
            Unit(P.Location);
            break;
        }
}
