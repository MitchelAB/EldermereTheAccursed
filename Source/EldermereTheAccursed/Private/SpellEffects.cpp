#include "DemoJourney.h"
#include "TrialRange.h"
#include "Grounds.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
using namespace Starter;

void ATrialRange::Burst(int Id,FVector At,FVector Direction,bool Impact)
{
    if(!FApp::CanEverRender() || (Story && Story->LessFlash))return;
    auto* System=Fx[Id*3+(Impact?1:0)].Get();
    if(!System)return;
    auto* N=UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,System,At,Direction.Rotation(),FVector(Impact?1.35:1.),true,true);
    if(N)
    {
        const double Width=Story && Id==Bolt?(Impact?240:138):Impact?190:(Id==Raise?145:108);
        N->SetVariableVec2(TEXT("User.HoldDiameter"),FVector2D(Width,Width));
        FTimerHandle Timer;
        GetWorldTimerManager().SetTimer(Timer,[Weak=TWeakObjectPtr<UNiagaraComponent>(N)](){
            if(auto* Effect=Weak.Get())Effect->DestroyComponent();
        },Impact?.55f:.28f,false);
        N->SetVariableLinearColor(TEXT("User.Color"),C->Library[Id].Hue);
        N->SetVariableVec3(TEXT("User.Direction"),Direction);
    }
}
void ATrialRange::Strike(int Id,APracticeUnit& U,float Amount)
{
    if(U.Life<=0)return;
    if(Story && Id>=0)Amount*=Story->PowerScale();
    const float Loss=FMath::Min(U.Life,Amount);
    U.Life-=Loss;
    if(Numbers && Loss>1)Hits.Add({U.GetActorLocation()+FVector(0,0,128),Loss,.72f});
    if(Id==Lance && BondId==2)C->Life=FMath::Min(C->MaxLife,C->Life+Loss*Leech);
    if(Story)Story->OnHit(Id,U);
    if(U.Life>0)return;
    if(!Story && Id>=0 && BondId==0 && !U.Load && !U.bDummy)C->Mana=FMath::Min(C->MaxMana,C->Mana+Hunger);
    U.Age=0;
    U.Tell=0;
    U.Tags.Remove(TEXT("Enemy"));
    U.Tags.Remove(TEXT("Ally"));
    if(!U.Load && !U.bDummy)U.Tags.Add(TEXT("Remains"));
    else {U.SetActorHiddenInGame(true); U.SetActorEnableCollision(false);}
    U.Motion(0,0);
    if(Story)
    {
        // Demo corpses have no gameplay interactions. Avoid intercepting subsequent clicks.
        U.SetActorEnableCollision(false);
        if(U.Beast && U.Clips.IsValidIndex(3) && U.Clips[3])
        {
            FTimerHandle FreezePose;
            GetWorldTimerManager().SetTimer(FreezePose,[Weak=TWeakObjectPtr<USkeletalMeshComponent>(U.Beast)](){
                if(auto* Mesh=Weak.Get())Mesh->SetComponentTickEnabled(false);
            },U.Clips[3]->GetPlayLength()+.2f,false);
        }
    }
}
void ATrialRange::PullObject(AActor& Target)
{
    if(Target.ActorHasTag("Protected"))return;
    FVector D=(Hero->GetActorLocation()-Target.GetActorLocation()).GetSafeNormal2D();
    float Force=C->Library[Gravity].Power*(C->Corruption>=High?1.42f:1);
    if(auto* Stone=Cast<AStaticMeshActor>(&Target))
    {
        auto* Mesh=Stone->GetStaticMeshComponent();
        if(Mesh->IsSimulatingPhysics())Mesh->AddImpulse((D+FVector(0,0,.27))*Force*62);
    }
    if(auto* U=Cast<APracticeUnit>(&Target))
    {
        U->Pull=D*Force*2.;
        U->Disrupted=1.08f;
        U->Tell=0;
    }
    Burst(Gravity,Target.GetActorLocation(),D);
}
void ATrialRange::CastSpell(int Id,FMark Mark)
{
    const auto& A=C->Library[Id];
    const bool Tainted=C->Corruption>=High;
    AActor* Object=Mark.Object.Get();
    const FVector From=Hero->GetActorLocation()+FVector(0,0,14);
    const FVector Dir=(Mark.Point-From).GetSafeNormal2D();
    Burst(Id,Id==Raise?Mark.Point+FVector(0,0,25):From+Dir*55,Dir,false);
    if(Id==Raise)
    {
        FVector Ground=Object?Object->GetActorLocation()-FVector(0,0,90):Mark.Point;
        if(Object)
        {
            Object->Tags.Remove(TEXT("Remains"));
            Object->SetActorEnableCollision(false);
            Object->SetActorHiddenInGame(true);
        }
        Unit(Ground,Object?2:1);
        Burst(Raise,Ground+FVector(0,0,55));
    }
    else if(Id==Gravity && Object)
    {
        PullObject(*Object);
        if(Tainted)for(auto& S:Stones)if(S.Get()!=Object && FVector::Dist(S->GetActorLocation(),Mark.Point)<325 && C->Validate(EAim::Stone,A.Range,{S->GetActorLocation(),S.Get()}))PullObject(*S);
    }
    else if(Id==Soul)
    {
        auto* U=Cast<APracticeUnit>(Object);
        if(!U)return;
        if(BondId==0)U->Disrupted=1.55f;
        if(BondId==1)U->Decay=2.3f;
        Strike(Id,*U,A.Power*(Tainted?1.38f:1.f)*(BondId==2?1.3f:1.f));
        Burst(Id,U->GetActorLocation(),Dir);
        // Short reflected light gives the same spiritual hit a different bond tint.
        if(FApp::CanEverRender() && (!Story || !Story->LessFlash))
        {
            auto* Echo=NewObject<UPointLightComponent>(U);
            Echo->SetupAttachment(U->GetRootComponent());
            Echo->SetRelativeLocation({0,0,50});
            Echo->SetCastShadows(false);
            Echo->SetLightColor(A.Hue);
            Echo->SetIntensity(15);
            Echo->SetAttenuationRadius(270);
            Echo->RegisterComponent();
            FTimerHandle EndLight;
            GetWorldTimerManager().SetTimer(EndLight,[Weak=TWeakObjectPtr<UPointLightComponent>(Echo)](){
                if(auto* Glow=Weak.Get())Glow->DestroyComponent();
            },.23f,false);
        }
        if(Tainted)for(auto& Other:Units)if(Other!=U && Other->Life>0 && FVector::Dist(Other->GetActorLocation(),U->GetActorLocation())<220 && C->Validate(EAim::Enemy,A.Range,{Other->GetActorLocation(),Other.Get()}))
            Strike(Id,*Other,A.Power*.34f);
    }
    else
    {
        auto* Missile=GetWorld()->SpawnActor<AActor>();
        auto* Root=NewObject<UStaticMeshComponent>(Missile);
        Missile->SetRootComponent(Root);
        Root->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere")));
        Root->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Root->SetCastShadow(false);
        Root->RegisterComponent();
        Missile->SetActorLocationAndRotation(From,Dir.Rotation());
        auto* Cinder=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Prototype/M_Cinder"));
        auto* Glow=UMaterialInstanceDynamic::Create(Cinder,Missile);
        Glow->SetVectorParameterValue(TEXT("Tint"),A.Hue);
        Glow->SetScalarParameterValue(TEXT("Glow"),Id==Lash || (Story && Story->LessFlash)?1.f:8.f);
        Root->SetMaterial(0,Glow);
        Root->SetWorldScale3D(Id==Lance?FVector(.92,.07,.07):FVector(.34,.16,.16));
        if(FApp::CanEverRender() && (!Story || !Story->LessFlash))
        {
            if(Story && Id==Bolt)
            {
                // A dark spindle with three split, tapering streams. The missile owns all visual components.
                auto* Core=UMaterialInstanceDynamic::Create(Cinder,Missile);
                Core->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.014,.002,.03));
                Core->SetScalarParameterValue(TEXT("Glow"),.45f);
                Root->SetMaterial(0,Core);
                Root->SetWorldScale3D(FVector(.47,.25,.25));
                for(int Strand=0;Strand<3;++Strand)
                {
                    const FVector Axis=FVector::RightVector.RotateAngleAxis(120.f*Strand,FVector::ForwardVector);
                    auto* Stream=NewObject<UStaticMeshComponent>(Missile);
                    Stream->SetupAttachment(Root);
                    Stream->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Stream->SetCanEverAffectNavigation(false);
                    Stream->SetCastShadow(false);
                    Stream->SetStaticMesh(Root->GetStaticMesh());
                    Stream->SetMaterial(0,Glow);
                    Stream->SetRelativeLocation(Axis*52-FVector(56+Strand*19,0,0));
                    Stream->SetRelativeRotation((-Axis*.14+FVector::ForwardVector).Rotation());
                    Stream->SetRelativeScale3D(FVector(1.68+Strand*.31,.145,.145));
                    Stream->RegisterComponent();
                }
            }
            auto* L=NewObject<UPointLightComponent>(Missile);
            L->SetupAttachment(Root);
            L->SetLightColor(A.Hue);
            L->SetCastShadows(false);
            L->SetIntensity(Story && Id==Bolt?24:11);
            L->SetAttenuationRadius(248);
            L->RegisterComponent();
        }
        if(FApp::CanEverRender() && (!Story || !Story->LessFlash) && Fx[3*Id+2])
        {
            auto* Flight=UNiagaraFunctionLibrary::SpawnSystemAttached(Fx[3*Id+2],Root,NAME_None,FVector::ZeroVector,FRotator::ZeroRotator,EAttachLocation::SnapToTarget,true);
            if(Flight)
            {
                const bool bVoid=Story && Id==Bolt;
                Flight->SetVariableVec2(TEXT("User.HoldDiameter"),bVoid?FVector2D(154,154):FVector2D(116,116));
                if(bVoid)Flight->SetVariableLinearColor(TEXT("User.Color"),A.Hue);
            }
        }
        Shots.Add({Id,From,Dir,A.Range,Missile});
    }
}
void ATrialRange::Volley(float Dt)
{
    for(int I=Shots.Num()-1;I>=0;--I)
    {
        auto& S=Shots[I];
        const int Id=S.Id;
        float Travel=FMath::Min(S.Left,Dt*BoltSpeed*(Id==Lash?2.5f:1.f));
        FVector End=S.P+S.Dir*Travel;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(Bolt),false,Hero);
        for(auto& O:Units)if(O->Load || O->Life<=0)Query.AddIgnoredActor(O);
        FHitResult Hit;
        const bool Contact=GetWorld()->SweepSingleByChannel(Hit,S.P,End,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(Id==Lash?43:19),Query);
        S.P=Contact?Hit.Location:End;
        S.Left-=Travel;
        if(S.Light.IsValid())
        {
            if(Id==Lash)
            {
                const FVector Origin=Hero->GetActorLocation();
                S.Light->SetActorLocationAndRotation((Origin+S.P)*.5,(S.P-Origin).Rotation());
                S.Light->SetActorScale3D(FVector((S.P-Origin).Size()/100,.068,.068));
            }
            else S.Light->SetActorLocation(S.P);
        }
        if(Contact || S.Left<=0)
        {
            auto* Direct=Cast<APracticeUnit>(Hit.GetActor());
            const float Power=C->Library[Id].Power;
            if(Direct && Direct->ActorHasTag("Enemy"))Strike(Id,*Direct,Power);
            if(Story && Id==Bolt && !Direct && Contact)Story->OnSeal(Hit.GetActor());
            Burst(Id,S.P,S.Dir);
            if(C->Corruption>=High && Contact)
            {
                Burst(Id,S.P+FVector(0,0,48),-S.Dir);
                for(auto& Other:Units)
                    if(Other!=Direct && Other->Life>0 && FVector::Dist(Other->GetActorLocation(),S.P)<(Id==Lash?325:195)
                        && !GetWorld()->LineTraceTestByChannel(S.P,Other->GetActorLocation(),ECC_WorldStatic))
                        Strike(Id,*Other,.46f*Power);
            }
            if(S.Light.IsValid())S.Light->Destroy();
            Shots.RemoveAtSwap(I);
        }
    }
}
void ATrialRange::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!C || !HasAuthority())return;
    if(Story){Story->Step(Dt);return;}
    if(bVerify)Verify(Dt);
    if(bMeasure)Profile(Dt);
    for(auto& N:Hits)N.Time-=Dt;
    Hits.RemoveAll([](const FNumber& N){return N.Time<=0;});
    if(C->Life<=0)
    {
        if(!Down){++Deaths;C->Interrupt();Hero->StopRoute();}
        Down+=Dt;
        if(Down>1.6f)ResetCourt();
        return;
    }
    Volley(Dt);
    for(int I=Units.Num()-1;I>=0;--I)
    {
        auto* U=Units[I].Get();
        Think(*U,Dt);
        if(U->Life<=0 && !U->bDummy && (U->Load || !U->ActorHasTag("Remains") || U->Age>42))
        {U->Destroy();Units.RemoveAtSwap(I);}
    }
}
