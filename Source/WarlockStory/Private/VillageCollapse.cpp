#include "VillageCollapse.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

// Matching broken edges share vertices until the fracture wave reaches them.
// The existing floor controls support independently of the cosmetic fragments.
FVillageCollapse::FVillageCollapse(AActor& Floor, const FVector& Impact)
{
    auto* Surface=Floor.FindComponentByClass<UStaticMeshComponent>();
    if (!Surface) return;
    const FBox Bounds=Surface->Bounds.GetBox();
    // Enclose the hole below the route so daylight cannot show through the cracks.
    // Reuse the floor's 100 cm cube and the existing crypt recess finish.
    auto* Shadow=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/WarlockStory/Dev/Dungeon/Studies/M_GraveShadow.M_GraveShadow"));
    const auto Lining=[&](FVector Center,FVector Size)
    {
        auto* Wall=NewObject<UStaticMeshComponent>(&Floor);
        Wall->SetStaticMesh(Surface->GetStaticMesh());
        Wall->SetMaterial(0,Shadow ? Shadow : Surface->GetMaterial(0));
        Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Wall->SetCanEverAffectNavigation(false);
        Wall->SetWorldLocation(Center);
        Wall->SetWorldScale3D(Size/100.);
        Wall->RegisterComponent();
    };
    const FVector Mouth(Bounds.GetCenter().X,Impact.Y,Bounds.Max.Z);
    const double Width=Bounds.GetSize().X;
    Lining(Mouth-FVector(0,0,920),FVector(Width+120,1000,60));
    for (double Side : {-1.,1.})
    {
        Lining(Mouth+FVector(Side*(Width*.5+20),0,-470),FVector(48,980,900));
        Lining(Mouth+FVector(0,Side*450,-470),FVector(Width+60,50,900));
    }
    FRandomStream Random(628);
    constexpr int NX=7, NY=9;
    FVector Grid[NX+1][NY+1];
    for (int X=0; X<=NX; ++X)
    for (int Y=0; Y<=NY; ++Y)
    {
        const double U=X+(X && X<NX ? Random.FRandRange(-.31f,.31f) : 0.);
        const double V=Y+(Y && Y<NY ? Random.FRandRange(-.34f,.34f) : 0.);
        Grid[X][Y]=FVector(Bounds.Min.X+U*Bounds.GetSize().X/NX,Impact.Y+(V-NY*.5)*96,Bounds.Max.Z);
    }
    auto Piece=[&](FVector A,FVector B,FVector C)
    {
        const FVector Center=(A+B+C)/3.;
        const FVector Offset=Center-Impact;
        const FVector Out=Offset.GetSafeNormal2D();
        const double Distance=Offset.Size2D();
        const FVector Depth=FVector(0,0,-Random.FRandRange(34,75));
        TArray<FVector> Points,Normals;
        TArray<FVector2D> UV;
        TArray<int32> Indices;
        auto Face=[&](FVector P,FVector Q,FVector R)
        {
            const FVector N=FVector::CrossProduct(Q-P,R-P).GetSafeNormal();
            const int32 I=Points.Num();
            for (const FVector& V : {P,Q,R})
            {
                Points.Add(V-Center);
                Normals.Add(N);
                UV.Add(FMath::Abs(N.Z)>.9 ? FVector2D((V.X-Bounds.Min.X)/Bounds.GetSize().X,(V.Y-Bounds.Min.Y)/Bounds.GetSize().Y)
                    : FVector2D((V.X+V.Y)/180,V.Z/180));
            }
            Indices.Append({I,I+2,I+1});
        };
        Face(A,B,C);
        Face(C+Depth,B+Depth,A+Depth);
        auto Edge=[&](FVector P,FVector Q)
        {
            Face(P,P+Depth,Q);
            Face(Q,P+Depth,Q+Depth);
        };
        Edge(A,B); Edge(B,C); Edge(C,A);
        auto* Mesh=NewObject<UProceduralMeshComponent>(&Floor);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetWorldLocation(Center);
        Mesh->CreateMeshSection_LinearColor(0,Points,Indices,Normals,UV,{}, {},false);
        Mesh->SetMaterial(0,Surface->GetMaterial(0));
        Mesh->ComponentTags.Add(TEXT("VillageFracture"));
        Mesh->RegisterComponent();
        Shards.Add({Mesh,Center,Out*Random.FRandRange(28,92),
            FRotator(Random.FRandRange(-112,112),Random.FRandRange(-32,32),Random.FRandRange(-95,95)),
            .18+Distance*.00115+Random.FRandRange(0,.14)});
    };
    for (int X=0; X<NX; ++X)
    for (int Y=0; Y<NY; ++Y)
    {
        const FVector A=Grid[X][Y], B=Grid[X+1][Y], C=Grid[X+1][Y+1], D=Grid[X][Y+1];
        if (Random.RandRange(0,1)) { Piece(A,B,C); Piece(A,C,D); }
        else { Piece(A,B,D); Piece(B,C,D); }
    }
    Surface->SetVisibility(false,false);
}

void FVillageCollapse::Tick(float Time)
{
    for (const FShard& S : Shards)
    {
        const double Age=Time-S.Delay;
        if (Age<=0 || !S.Mesh.IsValid()) continue;
        const double Drop=FMath::Max(0.,Age-.15);
        S.Mesh->SetWorldLocationAndRotation(S.Origin+S.Drift*Age-FVector(0,0,22*Age+490*Drop*Drop),S.Spin*Age);
    }
}
