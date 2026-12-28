#include "PassageDressing.h"
#include "PassageArchitecture.h"
#include "VillageRoute.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace PassageDressing
{
using namespace PassageArchitecture;

// In Surface order. Reuse the same 2.4 m material projection as the masonry
// kit. Soft paths here are for the existing development map and its fixtures.
static const TCHAR* const Paths[]={
    TEXT("/Game/WarlockStory/Dev/VisualBenchmark/M_VigilCross.M_VigilCross"),
    TEXT("/Game/WarlockStory/Dev/VisualBenchmark/M_VigilSide.M_VigilSide"),
    TEXT("/Game/WarlockStory/Dev/VisualBenchmark/M_VigilFloor.M_VigilFloor"),
    TEXT("/Game/WarlockStory/Dev/VisualBenchmark/M_BenchmarkOak.M_BenchmarkOak"),
    TEXT("/Game/WarlockStory/Dev/Dungeon/Studies/M_GraveIron.M_GraveIron"),
    TEXT("/Game/WarlockStory/Dev/Dungeon/Studies/M_GraveBrass.M_GraveBrass"),
    TEXT("/Game/WarlockStory/Dev/Dungeon/Studies/M_GraveShadow.M_GraveShadow"),
    TEXT("/Game/WarlockStory/Dev/Highland/M_HighlandSlate.M_HighlandSlate"),
    TEXT("/Game/WarlockStory/Dev/Highland/M_HighlandTarn.M_HighlandTarn")
};
static_assert(UE_ARRAY_COUNT(Paths)==int32(Surface::Count));

struct FSection
{
    TArray<FVector> Points,Normals;
    TArray<FVector2D> UVs;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Indices;

    void Add(const Triangle& Tri)
    {
        const auto Normal=(Tri.B-Tri.A).Cross(Tri.C-Tri.A).Unit();
        const FVector N(Normal.x,Normal.y,Normal.z);
        const FVector U=FMath::Abs(N.X)>.8 ? FVector::RightVector : FVector::ForwardVector;
        const FVector Tangent=(U-N*(U|N)).GetSafeNormal();
        const FVector V=N^Tangent;
        const int32 Base=Points.Num();
        for (const auto P:{Tri.A,Tri.B,Tri.C})
        {
            const FVector Pos(P.x,P.y,P.z);
            Points.Add(Pos);
            Normals.Add(N);
            Tangents.Emplace(Tangent,false);
            UVs.Emplace((Pos|Tangent)/240.,(Pos|V)/240.);
        }
        Indices.Append({Base,Base+2,Base+1});
    }
};

AActor* Install(UWorld& World,const FVillageRoute& Route)
{
    if (World.GetNetMode()!=NM_Standalone || World.GetMapName()!=TEXT("L_FirstPassage")) return nullptr;
    Style Look;
    if (Route.Dungeon==TEXT("Crypt")) Look=Style::Crypt;
    else if (Route.Dungeon==TEXT("Fortress")) Look=Style::Fortress;
    else if (Route.Dungeon==TEXT("BuriedSettlement")) Look=Style::BuriedSettlement;
    else return nullptr;

    const FName Marker(TEXT("VillagePassageArchitecture"));
    for (auto* Existing:TActorRange<AActor>(&World))
        if (Existing->ActorHasTag(Marker)) return Existing;
    FActorSpawnParameters Params;
    Params.ObjectFlags|=RF_Transient;
    auto* Set=World.SpawnActor<AActor>(FVector::ZeroVector,FRotator::ZeroRotator,Params);
    if (!Set) return nullptr;
    Set->Tags.Add(Marker);
    Set->Tags.Add(Route.Dungeon);
    Set->SetActorEnableCollision(false);
    Set->SetActorTickEnabled(false);

    UMaterialInterface* Materials[int32(Surface::Count)]={};
    Builder Geometry;
    static const FName Rooms[]={TEXT("LessonHall"),TEXT("GuardGallery"),TEXT("BeastHall"),TEXT("EscapeHall")};
    static_assert(UE_ARRAY_COUNT(Rooms)==int32(Zone::Count));
    for (int32 Room=0;Room<int32(Zone::Count);++Room)
    {
        Geometry.Build(Look,static_cast<Zone>(Room));
        FSection Parts[int32(Surface::Count)];
        for (const auto& Tri:Geometry.Faces) Parts[int32(Tri.Finish)].Add(Tri);

        auto* Mesh=NewObject<UProceduralMeshComponent>(Set,Rooms[Room],RF_Transient);
        if (Set->GetRootComponent()) Mesh->SetupAttachment(Set->GetRootComponent());
        else Set->SetRootComponent(Mesh);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetComponentTickEnabled(false);
        int32 Section=0;
        for (int32 I=0;I<int32(Surface::Count);++I)
        {
            const auto& Data=Parts[I];
            if (Data.Points.IsEmpty()) continue;
            if (!Materials[I]) Materials[I]=LoadObject<UMaterialInterface>(nullptr,Paths[I]);
            if (!Materials[I])
            {
                UE_LOG(LogTemp,Warning,TEXT("Missing First Passage finish %s"),Paths[I]);
                Set->Destroy();
                return nullptr;
            }
            Mesh->CreateMeshSection_LinearColor(Section,Data.Points,Data.Indices,Data.Normals,
                Data.UVs,{},Data.Tangents,false);
            Mesh->SetMaterial(Section++,Materials[I]);
        }
        Mesh->RegisterComponent();
    }
    return Set;
}
}
