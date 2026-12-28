#include "DemoJourney.h"
#include "BurialDress.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "ValeMarch.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

void UDemoJourney::OpenAtlas()
{
    Atlas=true;Dragging=false;
    AtlasOffset=FVector2D::ZeroVector;
    Magnify=Escaped()?14.f:2.f;
    InkRuns.Reset();
    // Draw horizontal spans from the existing immutable survey snapshot.
    // Low two bits store ink. Rebuild only on opening, never while dragging.
    int Radius=Escaped()?840:128;
    for(int X=-Radius;X<Radius;++X)
    {
        int Start=0,Previous=-1;
        for(int Y=-Radius;Y<=Radius;++Y)
        {
            int Ink=-1;
            if(Y<Radius && Known(X,Y))
            {
                double N=X*Cell*.01,E=Y*Cell*.01;
                Ink=!R->bVale?3:March::Road(N,E)<1.6?1:Escaped() && fabs(N-March::River(E))<5?2:0;
            }
            if(Ink==Previous)continue;
            if(Previous>=0)InkRuns.Emplace(X,Start,((Y-Start)<<2)|Previous);
            Previous=Ink;Start=Y;
        }
    }
}
void UDemoJourney::WearRobe()
{
    if(!Won() || FailedSave || Combat() || Travelling || Dead)return;
    bool Picking=WaitingRobe();
    State.RobeId=TEXT("AccursedMantle01");
    State.Robed=!State.Robed;
    if(!Save(State.Stage))
    {
        if(Picking)State.RobeId.Reset();
        State.Robed=!State.Robed;
        return;
    }
    if(Stand.IsValid())Stand->Destroy();
    BurialDress::Mantle(W->GetMesh(),Crimson(),State.Robed);
    Feedback=Picking?TEXT("Accursed robes discovered"):State.Robed?TEXT("Robes equipped"):TEXT("Robes stowed");
    FeedbackTime=3;PathDelay=0;
    Notify(State.Robed?TEXT("Hooded robes equipped    /    I   Manage equipment"):TEXT("Farmer clothes equipped"));
    UE_LOG(LogTemp,Display,TEXT("JOURNEY AccursedMantle01 worn %d"),State.Robed);
}
void UDemoJourney::RobeStand()
{
    if(!WaitingRobe() || Escaped() || Stand.IsValid())return;
    auto* A=W->GetWorld()->SpawnActor<AActor>();
    Stand=A;
    auto* Root=NewObject<USceneComponent>(A);
    A->SetRootComponent(Root);Root->RegisterComponent();
    A->SetActorLocation(Floor({4120,98,0}));
    auto* Cloth=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/People02/M_Costume"));
    for(int i=0;i<7;i++)
    {
        auto* Part=NewObject<UStaticMeshComponent>(A);
        Part->SetupAttachment(Root);
        Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,i<2?TEXT("/Engine/BasicShapes/Cube"):TEXT("/Engine/BasicShapes/Sphere")));
        Part->SetCanEverAffectNavigation(false);Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetRelativeLocation(FVector(i==6?14:0,0,i==0?26:i==1?53:49+i*4));
        Part->SetRelativeScale3D(i==0?FVector(.52,.76,.52):i==1?FVector(.61,.87,.064):i==6?FVector(.34,.39,.29):FVector(.66,.91-.033*i,.17));
        auto* M=UMaterialInstanceDynamic::Create(Cloth,A);
        M->SetVectorParameterValue(TEXT("Tint"),i==1 || i==4?FLinearColor(.48f,.25f,.056f):i==0?FLinearColor(.14f,.084f,.045f):Crimson()?FLinearColor(.18f,.022f,.035f):FLinearColor(.071f,.042f,.13f));
        Part->SetMaterial(0,M);Part->RegisterComponent();
    }
    auto* Lamp=NewObject<UPointLightComponent>(A);Lamp->SetupAttachment(Root);Lamp->SetRelativeLocation(FVector(0,0,141));
    Lamp->SetLightColor({1,.63f,.31f});Lamp->SetCastShadows(false);Lamp->SetAttenuationRadius(244);Lamp->SetIntensity(620);
    Lamp->RegisterComponent();
}
