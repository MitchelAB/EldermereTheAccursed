#include "ValeMarch.h"
#include "DemoJourney.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationSystem.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace March
{

constexpr int Span=40;
double Ease(double A,double B,double T){return FMath::SmoothStep(A,B,T);}
double Lane(double X){return FMath::Lerp(3.6*sin(.26*X)+.13*X,14*sin(.029*X)+.086*X,Ease(31,56,fabs(X)));}
double Spur(double Y){return FMath::Lerp(-3+1.55*sin(.33*Y),-13+12*sin(.039*Y),Ease(24,55,fabs(Y)));}
double Loop(double X){return 230+18*sin(.026*X);}
double River(double Y){return 156+13*sin(.029*Y)+4*sin(.057*Y);}
double Road(double X,double Y)
{
    return FMath::Min3(FMath::Min(fabs(Y-Lane(X)),fabs(X-Spur(Y))*1.35),
        FMath::Min(fabs(X+211-14*sin(.028*Y))*1.29,fabs(X-304+21*sin(.025*Y))*1.09),
        FMath::Min(fabs(fabs(Y)-Loop(X)),fabs(hypot(X+126,Y-103)-102)*1.45));
}
double Water(double X,double Y){return fabs(X-River(Y));}
double Crossing(double X,double Y){return FMath::Min(fabs(Y-Lane(X)),fabs(fabs(Y)-Loop(X)));}
double Edge(double X,double Y){return FMath::Max(fabs(X),fabs(Y));}
struct FSite {double X,Y,Yaw;bool Farm;};
constexpr FSite Sites[]={
    {-64,-9,25,true},{-96,111,63,false},{-214,79,180,true},{-346,-246,147,false},
    {-131,217,21,true},{-206,-153,190,false},{58,8,93,false},{-18,-104,6,true},
    {125,-244,47,true},{197,19,-73,false},{303,141,135,true},{379,-235,12,false},
    {315,-76,18,true},{-35,334,78,false},{-20,-408,20,false},{437,49,78,true}};
double Vale(double X,double Y)
{
    // Match ValeTerrain.py at half-metre intervals inside the existing village.
    const double D=FMath::Min(fabs(Y-(3.6*sin(.26*X)+.13*X))/sqrt(1+FMath::Square(.936*cos(.26*X)+.13)),Y> -6?fabs(X+3-1.55*sin(.33*Y))*1.35:200);
    const double Bank=FMath::Clamp((D-1.25)*.3,0.,1.);
    return .078*X+.47*sin(.17*X+.2*Y)+.51*cos(.22*Y)-.22*cos(.24*X-.28*Y)+3.9*FMath::Clamp((X-13)*.06,0.,1.)+
        Bank*(.71*sin(.43*X+.06*Y)*cos(.42*Y)+.27*sin(.68*Y-.4*X)+.11*cos(1.34*X+1.21*Y))+
        2.9*exp(-(FMath::Square(X-35)+FMath::Square(Y-9))*.033)+FMath::Max(fabs(Y)-21.,0.)*.25;
}
double Hills(double X,double Y)
{
    const double RiverBank=Ease(6,68,Water(X,Y));
    return 1.35+RiverBank*(8.7*sin(.018*X+.007*Y)*cos(.022*Y)+5*sin(.024*Y-.01*X)+
        2.4*cos(.048*X+.033*Y)+1.1*sin(.104*X)*sin(.097*Y)+
        .31*sin(.32*Y-.18*X)*Ease(1,6,Road(X,Y)));
}
double Height(double X,double Y)
{
    double H=Hills(X,Y);
    if(fabs(X)<70 && fabs(Y)<55)
    {
        double Core=Vale(X,Y);
        constexpr double Pads[][2]={{-12,3},{1.93,7.87},{9.1,11.3},{7.4,-5.8},{-9.4,-11}};
        for(auto& P:Pads)Core=FMath::Lerp(Vale(P[0],P[1]),Core,FMath::Clamp((hypot(X-P[0],Y-P[1])-3.45)/2.45,0.,1.));
        H=FMath::Lerp(Core,H,Ease(0,22,FMath::Max(fabs(X)-41,fabs(Y)-29)));
    }
    for(auto& Site:Sites)if(fabs(X-Site.X)<15 && fabs(Y-Site.Y)<15)
        H=FMath::Lerp(Hills(Site.X,Site.Y),H,Ease(7,15,hypot(X-Site.X,Y-Site.Y)));
    const double Bank=Water(X,Y);
    if(Bank<7)H-=3.7*(1-Ease(3.5,6.8,Bank));
    return H+(16+2*cos(.16*X+.13*Y))*Ease(476,486,Edge(X,Y));
}
FIntPoint Index(FVector P){return {int32(FMath::RoundToInt(P.X/4000)),int32(FMath::RoundToInt(P.Y/4000))};}
int Gap(FIntPoint A,FIntPoint B){return FMath::Max(FMath::Abs(A.X-B.X),FMath::Abs(A.Y-B.Y));}
}

void FValeMarch::Open(UDemoJourney& J)
{
    auto* World=J.W->GetWorld();
    for(TActorIterator<AStaticMeshActor> It(World);It;++It)
    {
        const auto P=It->GetActorLocation()*.01;
        const bool Rim=It->ActorHasTag(TEXT("TallBlock")) && It->GetStaticMeshComponent()->Bounds.BoxExtent.GetMax()>2800;
        const bool Belt=(fabs(P.X)>41 || fabs(P.Y)>29) && (It->ActorHasTag(TEXT("Fir")) ||
            It->ActorHasTag(TEXT("Crag")) || It->ActorHasTag(TEXT("Sedge")) || It->ActorHasTag(TEXT("Bramble")));
        if(Rim || Belt || It->ActorHasTag(TEXT("Fold")))It->Destroy();
    }
    auto* Nav=UNavigationSystemV1::GetCurrent(World);
    for(TActorIterator<ANavMeshBoundsVolume> It(World);It;++It)
    {
        FVector Place,Half;
        It->GetActorBounds(false,Place,Half);
        It->GetRootComponent()->SetMobility(EComponentMobility::Movable);
        It->SetActorScale3D(It->GetActorScale3D()*FVector(50600/Half.X,50600/Half.Y,5100/Half.Z));
        if(Nav)Nav->OnNavigationBoundsUpdated(*It);
    }
    if(!Safe(J.State.Position))J.State.Position=FVector(800,416,0);
    const auto Centre=March::Index(J.State.Position);
    for(int A=-1;A<=1;++A)for(int B=-1;B<=1;++B)Create(J,Centre+FIntPoint(A,B));
    if(!Tiles.Contains(FIntPoint(0,0)))Create(J,FIntPoint(0,0));
    UE_LOG(LogTemp,Display,TEXT("MARCH linked %d tiles at %s"),Tiles.Num(),*J.State.Position.ToString());
}
bool FValeMarch::Safe(FVector P)
{
    if(P.ContainsNaN())return false;
    double X=P.X*.01,Y=P.Y*.01;
    if(March::Edge(X,Y)>478)return false;
    for(double Bridge:Bridges())if(fabs(Y-Bridge)<2.1)return true;
    return March::Water(X,Y)>5.;
}
TArray<double,TInlineAllocator<3>> FValeMarch::Bridges()
{
    TArray<double,TInlineAllocator<3>> Result;
    for(int I=-1;I<=1;++I)
    {
        double Y=I*230;
        for(int K=0;K<12;++K)Y=I?I*March::Loop(March::River(Y)):March::Lane(March::River(Y));
        Result.Add(Y);
    }
    return Result;
}
void FValeMarch::Stream(UDemoJourney& J)
{
    auto* W=J.W;
    const auto P=W->GetActorLocation();
    const auto Centre=March::Index(P);
    if(P.Z< -2600 || March::Edge(P.X,P.Y)>48900)
    {
        W->StopRoute();
        J.Load();
        return;
    }
    if(Ready && Centre==Last)return;
    Last=Centre;Ready=false;
    for(auto It=Tiles.CreateIterator();It;++It)if(It.Key()!=FIntPoint(0,0) && March::Gap(Centre,It.Key())>3)
    {
        if(It.Value().IsValid())It.Value()->Destroy();
        It.RemoveCurrent();
        return;
    }
    for(int D=0;D<=2;++D)for(int A=-D;A<=D;++A)for(int B=-D;B<=D;++B)
    {
        auto Key=Centre+FIntPoint(A,B);
        if(March::Gap(Key,FIntPoint(0,0))<=12 && !Tiles.Contains(Key)){Create(J,Key);return;}
    }
    Ready=true;
}
void FValeMarch::Create(UDemoJourney& J,FIntPoint Key)
{
    using namespace March;
    if(Gap(Key,FIntPoint(0,0))>12)return;
    const double X0=Key.X*Span-20,Y0=Key.Y*Span-20;
    auto* World=J.W->GetWorld();
    auto* Tile=World->SpawnActor<AActor>();
    Tiles.Add(Key,Tile);
    Tile->Tags.Add(TEXT("Fold"));
    auto* Mesh=NewObject<UProceduralMeshComponent>(Tile);
    Tile->SetRootComponent(Mesh);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    Mesh->SetCollisionObjectType(ECC_WorldStatic);
    Mesh->bUseComplexAsSimpleCollision=true;
    Mesh->SetCanEverAffectNavigation(true);
    Mesh->SetCastShadow(false);
    Mesh->SetWorldLocation({X0*100,Y0*100,0});
    Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Marches/M_Moor")));
    const int N=Gap(Key,FIntPoint(0,0))<=1?80:40;
    const double Step=double(Span)/N;
    TArray<FVector> Points,Normals;
    TArray<int32> Indices;
    Points.Reserve((N+1)*(N+1));Indices.Reserve(N*N*6);
    for(int I=0;I<=N;++I)for(int K=0;K<=N;++K)
    {
        const int A=Points.Num(),B=A+N+1;
        const double X=X0+I*Step,Y=Y0+K*Step;
        double Z=Height(X,Y);
        if(N==80 && fabs(X)==60 && K%2)Z=.5*(Height(X,Y-.5)+Height(X,Y+.5));
        if(N==80 && fabs(Y)==60 && I%2)Z=.5*(Height(X-.5,Y)+Height(X+.5,Y));
        Points.Add({I*Step*100,K*Step*100,Z*100});
        if(I<N && K<N)Indices.Append({A,B+1,B,A,A+1,B+1});
    }
    for(int I=0;I<=N;++I)for(int K=0;K<=N;++K)
    {
        int A=I*(N+1)+K;
        const FVector U=Points[A+(I<N?N+1:0)]-Points[A-(I?N+1:0)];
        const FVector V=Points[A+(K<N?1:0)]-Points[A-(K?1:0)];
        Normals.Add((U^V).GetSafeNormal());
    }
    Mesh->CreateMeshSection(0,Points,Indices,Normals,{},{},{},true);
    Mesh->RegisterComponent();
    auto Block=[&](double X,double Y,double Z,double DX,double DY,double DZ,double Yaw)
    {
        auto* Box=NewObject<UBoxComponent>(Tile);
        Box->SetupAttachment(Mesh);
        Box->SetRelativeLocationAndRotation({(X-X0)*100,(Y-Y0)*100,Z*100},FRotator(0,Yaw,0));
        Box->SetBoxExtent({DX*50,DY*50,DZ*50});
        Box->SetCollisionProfileName(TEXT("BlockAll"));
        Box->RegisterComponent();
    };
    auto Prop=[&](FString Name,double X,double Y,double Z,double Yaw,double Scale,bool Screen=true)
    {
        auto* M=NewObject<UStaticMeshComponent>(Tile);
        M->SetupAttachment(Mesh);
        M->SetRelativeLocationAndRotation({(X-X0)*100,(Y-Y0)*100,Z*100},FRotator(0,Yaw,0));
        M->SetRelativeScale3D(FVector(Scale));
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCanEverAffectNavigation(false);
        M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Name));
        M->SetCullDistance(5500);
        M->RegisterComponent();
        if(Screen)J.W->TrackSight(M);
        return M;
    };

    auto Here=[&](double X,double Y){return X>=X0 && X<X0+Span && Y>=Y0 && Y<Y0+Span;};
    const auto Crossings=Bridges();
    if(Key.X==4)
    {
        TArray<FVector> WaterPoints;
        TArray<int32> WaterIndices;
        for(int I=0;I<=80;++I)
        {
            double Y=Y0+.5*I;
            int A=WaterPoints.Num();
            for(int S:{-1,1})WaterPoints.Add(FVector((River(Y)-X0+6*S)*100,(Y-Y0)*100,66));
            if(I==80)break;
            WaterIndices.Append({A,A+2,A+1,A+1,A+2,A+3});
            if(I%2==0 && !Crossings.ContainsByPredicate([Y](double CY){return fabs(Y+.5-CY)<2.6;}))
                Block(River(Y+.5),Y+.5,1.,11.8,1.1,4,0);
        }
        Mesh->SetMaterial(1,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Marches/M_Flow")));
        TArray<FVector> Up;Up.Init(FVector::UpVector,WaterPoints.Num());
        Mesh->CreateMeshSection(1,WaterPoints,WaterIndices,Up,{},{},{},false);
        for(double Y:Crossings)if(Y>=Y0 && Y<Y0+Span)
        {
            double X=River(Y);
            Prop(TEXT("/Game/Marches/SM_Span"),X,Y,1.39,0,1,false);
            Block(X,Y,1.26,18,4.38,.26,0);
            for(int S:{-1,1})Block(X,Y+S*2.14,1.89,17.7,.22,1.18,0);
        }
    }
    for(auto& S:Sites)if(Here(S.X,S.Y))
    {
        double Z=Height(S.X,S.Y);
        if(S.Farm)
        {
            Prop(TEXT("/Game/Valemere/SM_Hall"),S.X,S.Y,Z-.11,S.Yaw,1);
            Block(S.X,S.Y,Z+2,6.28,5.14,5.6,S.Yaw);
            const double Angle=FMath::DegreesToRadians(S.Yaw);
            double X=S.X-6*sin(Angle),Y=S.Y+6*cos(Angle);
            Prop(TEXT("/Game/Valemere/SM_Byre"),X,Y,Z-.18,S.Yaw+6,.89);
            Block(X,Y,Z+1.7,4.13,3.62,4.8,S.Yaw+6);
            Prop(TEXT("/Game/Valemere/SM_Casks"),S.X-4*cos(Angle),S.Y-4*sin(Angle),Z,S.Yaw,1,false);
        }
        else
        {
            Prop(TEXT("/Game/Marches/SM_Watch"),S.X,S.Y,Z,S.Yaw,1);
            Block(S.X,S.Y,Z+4.9,6.9,6.9,11,S.Yaw);
            Prop(TEXT("/Game/Valemere/SM_Ruin"),S.X-6,S.Y,Z-.32,7,.82);
            for(int Sign:{-1,1})Block(S.X-6,S.Y+Sign*2.7,Z+1,1.3,2.8,3,7);
        }
    }
    // Distances in metres. Anchors belong to their streamed tile, never to the camera.
    auto Dress=[&](const TCHAR* Asset,double X,double Y,double Yaw,double Size,double Sink=.04){
        if(Here(X,Y))Prop(Asset,X,Y,Height(X,Y)-Sink,Yaw,Size,Size>.85);
    };
    for(auto& S:Sites)
    {
        if(S.Farm)
        {
            Dress(TEXT("/Game/Marches/SM_Firewood"),S.X-3.6,S.Y-3,S.Yaw,1.1);
            Dress(TEXT("/Game/Marches/SM_Wain"),S.X+5.1,S.Y-3.3,S.Yaw-15,.94);
            for(int K=0;K<3;++K)Dress(TEXT("/Game/Valemere/SM_Hurdle"),S.X-3+K*3,S.Y-6,88+K*3,.8);
        }
        else
        {
            Dress(TEXT("/Game/Marches/SM_Shrine"),S.X+4,S.Y-3,S.Yaw-35,.84);
            for(int K=0;K<6;++K)Dress(TEXT("/Game/Marches/SM_Shelf"),S.X-4+K*1.27,S.Y-5+sin(K),K*17,.41+.14*cos(K),.12);
        }
    }
    Dress(TEXT("/Game/Marches/SM_Produce"),4.7,6.34,-72,1);
    Dress(TEXT("/Game/Marches/SM_Firewood"),5.4,-3,62,1);
    Dress(TEXT("/Game/Marches/SM_Bills"),-.7,-3.7,38,1,0);
    Dress(TEXT("/Game/Marches/SM_Wain"),-6,5.5,45,.88);
    Dress(TEXT("/Game/Marches/SM_Shrine"),-6.5,-5,46,.89);
    Dress(TEXT("/Game/Marches/SM_Firewood"),-10.4,.21,31,1.2);
    Dress(TEXT("/Game/Road02/SM_Awning"),-11,-6.9,97,.92);
    for(int X:{47,66,71,76})
        Dress(TEXT("/Game/Road02/SM_Harvest"),X,Lane(X)-1.32,X*11,.8);
    Dress(TEXT("/Game/Marches/SM_Wain"),89,Lane(89)-2.18,26,1.1);
    Dress(TEXT("/Game/Marches/SM_Snag"),92,Lane(92)-2.1,11,1);
    Dress(TEXT("/Game/Valemere/SM_Casks"),58,2.9,71,.77);
    Dress(TEXT("/Game/Marches/SM_Shrine"),-97,Lane(-97)+2.64,-27,1.07);
    Dress(TEXT("/Game/Road02/SM_Awning"),Spur(85)+3.2,85,-94,.94);
    Dress(TEXT("/Game/Valemere/SM_Casks"),Spur(85)+2.6,84,90,.83);
    Dress(TEXT("/Game/Marches/SM_Shrine"),Spur(-125)-2.1,-125,71,1.27);
    for(auto Location:{FVector2D(4.7,5.95),FVector2D(-.7,-3.5),FVector2D(-9,-6),FVector2D(89,Lane(89)-2)})
    if(Here(Location.X,Location.Y))
    {
        auto* Lamp=NewObject<UPointLightComponent>(Tile);
        Lamp->SetupAttachment(Mesh);
        Lamp->SetRelativeLocation({(Location.X-X0)*100,(Location.Y-Y0)*100,Height(Location.X,Location.Y)*100+156});
        Lamp->SetCastShadows(false);Lamp->SetIntensity(82);Lamp->SetLightColor(FLinearColor(1,.48,.14));
        Lamp->SetAttenuationRadius(405);Lamp->RegisterComponent();
    }
    if((Key.X==4 && Key.Y%2==0) || (Key.X==2 && Key.Y==0))
    {
        auto* Fog=NewObject<ULocalFogVolumeComponent>(Tile);
        Fog->SetupAttachment(Mesh);Fog->SetRelativeLocation({1950,2040,140});
        Fog->SetRelativeScale3D(FVector(2.2));Fog->SetRadialFogExtinction(.32f);Fog->RegisterComponent();
    }
    FRandomStream Dice(77561+Key.X*47+Key.Y);
    TMap<FString,UInstancedStaticMeshComponent*> Groups;
    auto Scatter=[&](const FString& Name,double X,double Y,double Z,float Scale)
    {
        auto*& Group=Groups.FindOrAdd(Name);
        if(!Group)
        {
            Group=NewObject<UInstancedStaticMeshComponent>(Tile);
            Group->SetupAttachment(Mesh);
            Group->SetCanEverAffectNavigation(false);Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetCastShadow(false);Group->SetCullDistances(2600,3750);
            Group->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*(Name.StartsWith(TEXT("/"))?Name:TEXT("/Game/Valemere/SM_")+Name)));
            Group->RegisterComponent();
        }
        Group->AddInstance(FTransform(FRotator(0,Dice.FRand()*360,0),FVector((X-X0)*100,(Y-Y0)*100,Z*100),FVector(Scale)));
    };
    for(int I=0;I<320;++I)
    {
        double X=X0+Span*Dice.FRand(),Y=Y0+Span*Dice.FRand();
        if(fabs(X)<41 && fabs(Y)<29)continue;
        const double D=Road(X,Y);
        const double Bank=Water(X,Y);
        if(Bank>5.6 && Bank<7.9 && D>2.4)
            Scatter(TEXT("/Game/Marches/SM_Rush"),X,Y,Height(X,Y),Dice.FRandRange(.86,1.47));
        if(D<2.15 || Water(X,Y)<6.7 || Edge(X,Y)>485)continue;
        bool Clear=false;
        for(auto& S:Sites)if(hypot(S.X-X,S.Y-Y)<9){Clear=true;break;}
        if(Clear)continue;
        double Z=Height(X,Y);
        double Grove=.5+.22*sin(.043*X+.017*Y)+.25*cos(.058*Y-.021*X)+.17*cos(.126*X+.074*Y);
        const bool Woods=X>40 && X<138 && fabs(Y)<72;
        if(Woods)Grove=FMath::Max(.69,Grove);
        if(I<42 && D>3.7 && !Woods && (Z>6.5 || X<-258) && Grove<.55)
            Scatter(TEXT("/Game/Marches/SM_Shelf"),X,Y,Z-.16,Dice.FRandRange(.45,1.15));
        if(I<18 && D>3.8 && Grove>.61)
            Scatter(TEXT("/Game/Marches/SM_Snag"),X,Y,Z-.015,Dice.FRandRange(.46,.98));
        if(I<(Woods?108:68) && D>3.45 && Grove>.39 && Dice.FRand()<Grove-.18)
        {
            // Tall meshes fade individually. Trunks, not whole canopies, block travel.
            bool Bare=Dice.FRand()<.19;
            double Scale=Dice.FRandRange(.78,1.38);
            Prop(Bare?TEXT("/Game/Valemere/SM_Thorn1"):TEXT("/Game/Valemere/SM_Fir"),X,Y,Z-.31,Dice.FRand()*360,Scale);
            Scatter(TEXT("/Game/Marches/SM_Root"),X,Y,Z-.01,Scale);
            Block(X,Y,Z+1,.44*Scale,.44*Scale,3.7,0);
        }
        else if(I<12 && Grove<.38 && D>3.6)
        {
            float S=Dice.FRandRange(.38,.94);
            Scatter(TEXT("Crag"),X,Y,Z-.25,S);
            Block(X,Y,Z+.25,1.35*S,1.18*S,1.55*S,0);
        }
        else Scatter(I%7==0?TEXT("Bramble"):TEXT("Sedge"),X,Y,Z-.04,Dice.FRandRange(.58,1.51));
    }
}
