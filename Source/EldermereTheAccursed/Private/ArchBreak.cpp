#include "DemoJourney.h"
#include "Grounds.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Components/LocalFogVolumeComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "KismetProceduralMeshLibrary.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWaveProcedural.h"

struct FArchBreak
{
    struct FPiece
    {
        TWeakObjectPtr<USceneComponent> Part;
        FVector Pivot,Dir;
        float Time;
        int Group;
    };
    TArray<FPiece> Pieces;
    TWeakObjectPtr<ULocalFogVolumeComponent> Dust;
    int Opened=0;
    void Split(UStaticMeshComponent& Surface,FVector Centre)
    {
        UStaticMesh* Asset=Surface.GetStaticMesh();
        if(!Asset || !Asset->bAllowCPUAccess)return;
        for(int Slot=0;Slot<Asset->GetNumSections(0);++Slot)
        {
        TArray<FVector> V,N;
        TArray<int32> Index;
        TArray<FVector2D> UV;
        TArray<FProcMeshTangent> Tangents;
        UKismetProceduralMeshLibrary::GetSectionFromStaticMesh(Asset,0,Slot,V,Index,N,UV,Tangents);
        if(Index.IsEmpty())continue;
        const FTransform World=Surface.GetComponentTransform();
        struct FChunk
        {
            TMap<int,int> Remap;
            TArray<FVector> P,Norm;
            TArray<FVector2D> Tex;
            TArray<FProcMeshTangent> Tan;
            TArray<int32> Faces;
        };
        FChunk Chunks[13];
        FVector Local=World.InverseTransformPosition(Centre);
        for(int I=0;I+2<Index.Num();I+=3)
        {
            FVector P=World.TransformPosition((V[Index[I]]+V[Index[I+1]]+V[Index[I+2]])/3.)-Centre;
            double Angle=atan2(P.Y,P.X)+PI;
            int Section=P.SizeSquared2D()>FMath::Square(178.+17*sin(5*Angle)+13*cos(7*Angle))?12:
                P.SizeSquared2D()<5900?int(Angle*4/(2*PI))%4:4+int(Angle*8/(2*PI))%8;
            auto& C=Chunks[Section];
            for(int J=0;J<3;J++)
            {
                int K=Index[I+J];
                if(auto* Id=C.Remap.Find(K)){C.Faces.Add(*Id);continue;}
                int Vertex=C.P.Add(V[K]-(Section==12?FVector::ZeroVector:Local));
                C.Remap.Add(K,Vertex);C.Faces.Add(Vertex);
                C.Norm.Add(N[K]);C.Tex.Add(UV[K]);C.Tan.Add(Tangents[K]);
            }
        }
        // Lower the exact stationary rim into the shaft. A level ring can pierce
        // the sloping verge or expose the sky between the irregular triangles.
        if(Surface.GetOwner()->ActorHasTag(TEXT("Fold")) && Slot==0)
        {
            auto& Land=Chunks[12];
            TMap<FIntPoint,TPair<FVector,FVector>> Rim;
            auto Key=[Centre](FVector P){return FMath::RoundToInt(P.X-Centre.X)*2048+FMath::RoundToInt(P.Y-Centre.Y);};
            for(int I=0;I+2<Land.Faces.Num();I+=3)for(int J=0;J<3;++J)
            {
                FVector A=World.TransformPosition(Land.P[Land.Faces[I+J]]);
                if(FVector::DistSquared2D(A,Centre)>265*265)continue;
                FVector B=World.TransformPosition(Land.P[Land.Faces[I+(J+1)%3]]);
                if(FVector::DistSquared2D(B,Centre)>265*265)continue;
                FIntPoint Pair(FMath::Min(Key(A),Key(B)),FMath::Max(Key(A),Key(B)));
                if(!Rim.Remove(Pair))Rim.Emplace(Pair,TPair<FVector,FVector>(A,B));
            }
            TArray<FVector> Wall;
            TArray<int> Sides;
            for(auto& Edge:Rim)
            {
                int At=Wall.Num();
                FVector A=Edge.Value.Key,B=Edge.Value.Value,Depth(0,0,1060);
                Wall.Append({A,B,B-Depth,A-Depth});
                Sides.Append({At,At+1,At+2,At,At+2,At+3,At+2,At+1,At,At+3,At+2,At});
            }
            auto* Back=NewObject<UProceduralMeshComponent>(Surface.GetOwner());
            Back->SetCollisionEnabled(ECollisionEnabled::NoCollision);Back->SetCanEverAffectNavigation(false);
            auto* Dark=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/People02/M_Costume")),Back);
            Dark->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.042f,.027f,.017f));
            Back->SetMaterial(0,Dark);
            Back->CreateMeshSection(0,Wall,Sides,{},{},{},{},false);
            Back->RegisterComponent();
        }
        for(int K=0;K<13;++K)
        {
            auto& C=Chunks[K];
            if(C.P.IsEmpty())continue;
            auto* Skin=NewObject<UProceduralMeshComponent>(Surface.GetOwner());
            Skin->SetMobility(EComponentMobility::Movable);
            Skin->SetCanEverAffectNavigation(false);Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Skin->SetWorldTransform(World);
            if(K<12)Skin->SetWorldLocation(Centre);
            Skin->SetMaterial(0,Surface.GetMaterial(Asset->GetRenderData()->LODResources[0].Sections[Slot].MaterialIndex));
            Skin->CreateMeshSection(0,C.P,C.Faces,C.Norm,C.Tex,{},C.Tan,false);
            Skin->RegisterComponent();
            if(K==12)continue;
            double Theta=K<4?(K+.5)*PI*.5-PI:(K-3.5)*PI*.25-PI;
            FVector D(cos(Theta),sin(Theta),0);
            Pieces.Add({Skin,Centre,D,float(K<4?.81+K*.052:1.02+((K*3)%8)*.052),K});
            ++Opened;
        }
        }
        Surface.SetVisibility(false);
        Surface.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
};
void UDemoJourney::Fracture(float T)
{
    if(!FApp::CanEverRender())return;
    if(!Breach)
    {
        Breach=MakeShared<FArchBreak>();
        const FVector Centre=Anchor-FVector(0,0,90);
        for(TActorIterator<AStaticMeshActor> It(W->GetWorld());It;++It)
            if(It->ActorHasTag(TEXT("Fold")) || It->ActorHasTag(TEXT("Cartway")))Breach->Split(*It->GetStaticMeshComponent(),Centre);
        UE_LOG(LogTemp,Display,TEXT("JOURNEY arch fracture pieces %d"),Breach->Opened);
        FRandomStream Rand(310);
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/People02/M_Costume"));
        auto* Shade=UMaterialInstanceDynamic::Create(Base,W);
        Shade->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.019f,.014f,.011f));
        auto* Cloud=NewObject<ULocalFogVolumeComponent>(W);
        Cloud->SetMobility(EComponentMobility::Movable);
        Cloud->RegisterComponent();Cloud->SetFogStartDistance(0);
        Cloud->SetHeightFogExtinction(0);Cloud->SetRadialFogExtinction(0);
        Cloud->SetFogAlbedo({.58f,.42f,.28f});Cloud->SetFogEmissive({.055f,.035f,.022f});
        Breach->Dust=Cloud;
        // Buried shaft lining and a dark floor below the actual cut in both surfaces.
        for(int K=0;K<99;++K)
        {
            const bool Lining=K<=16;
            const double Angle=K*2*PI/16;
            const FVector Dir(cos(Angle),sin(Angle),0);
            auto* M=NewObject<UStaticMeshComponent>(W);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetCanEverAffectNavigation(false);
            M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Road02/SM_RoadStone%d"),K%3)));
            if(!M->GetStaticMesh())continue;
            M->RegisterComponent();
            const double Extent=M->GetStaticMesh()->GetBounds().BoxExtent.GetMax();
            if(Lining)
            {
                M->SetMaterial(0,Shade);
                M->SetWorldLocationAndRotation(Centre+(K==16?FVector(0,0,-935):Dir*207-FVector(0,0,426)),FRotator(0,K*22.5,0));
                M->SetWorldScale3D((K==16?FVector(1300,1300,255):FVector(111,153,319))/Extent);
            }
            else
            {
                const FVector Start=Centre+Dir*Rand.FRandRange(31,165);
                float Radius=K<37?Rand.FRandRange(11,38):Rand.FRandRange(1,5);
                M->SetWorldScale3D(FVector(Radius/Extent));
                M->SetVisibility(false);
                Breach->Pieces.Add({M,Start,Dir,float(Rand.FRandRange(K<37?.88f:.23f,1.49f)),K});
            }
        }
    }
    if(auto* Cloud=Breach->Dust.Get())
    {
        float Strength=FMath::SmoothStep(.48f,1.56f,T);
        Cloud->SetWorldLocation(Anchor+FVector(0,0,-88+Strength*58));
        Cloud->SetWorldScale3D(FVector(.17+Strength*.37));
        Cloud->SetRadialFogExtinction(Strength*.63f);
    }
    for(auto& Piece:Breach->Pieces)if(auto* M=Piece.Part.Get())
    {
        const int K=Piece.Group;
        double Elapsed=FMath::Max(0.,double(T-Piece.Time));
        const double Crack=FMath::SmoothStep(.18+.032*K,.67+.031*K,double(T));
        if(K>=17)M->SetVisibility(Elapsed>0 && Elapsed<(K<37?.92:.54));
        double Spread=K<12?(3.1+K*.32)*Crack+Elapsed*17:Elapsed*(K<37?39:142);
        double Lift=K<12?-Crack*(K%3)*2.4:Elapsed*(K<37?54:166);
        M->SetWorldLocationAndRotation(Piece.Pivot+Piece.Dir*Spread+FVector(0,0,Lift-490*Elapsed*Elapsed),
            FRotator(Elapsed*Piece.Dir.X*(K<12?64:245),Elapsed*9,-Elapsed*Piece.Dir.Y*(K<12?61:169)));
    }
    double Drop=FMath::Max(0.,double(T-1.04f));
    double Slip=FMath::SmoothStep(.43f,1.14f,T);
    W->GetMesh()->SetRelativeLocation({15*Slip,-11*Slip,-90-6*Slip-490*Drop*Drop});
}
void UDemoJourney::Foley(int Kind)
{
    if(!W || !W->GetWorld()->AllowAudioPlayback())return;
    constexpr int Rate=24000;
    int Count=Kind==2?Rate:Rate/2;
    auto* Wave=NewObject<USoundWaveProcedural>(W);
    Wave->SetSampleRate(Rate);Wave->Duration=float(Count)/Rate;Wave->NumChannels=1;
    TArray<int16> Samples;Samples.Reserve(Count);
    FRandomStream Source(379+Kind);
    double Low=0,High=0;
    for(int I=0;I<Count;++I)
    {
        double T=double(I)/Rate;
        High+=.26*(Source.FRandRange(-1,1)-High);
        Low+=.048*(High-Low);
        double Pulse=Kind==2?(.58+.42*cos(38*T+sin(21*T)))*exp(-2.9*T):exp(-10*T);
        double Strike=Kind==1?.48*High:Kind==2?1.86*Low+.18*High:
            Kind==4?Low*1.92:.37*sin(350*T+6*sin(T*35));
        double Soft=FMath::Min(1.,I/140.);
        Samples.Add(int16(29000*FMath::Clamp(Soft*Pulse*(Strike+.39*sin(275*T+15*sin(5*T))),-.96,.96)));
    }
    Wave->QueueAudio(reinterpret_cast<uint8*>(Samples.GetData()),Samples.Num()*2);
    if(IsCheck() && FParse::Param(FCommandLine::Get(),TEXT("Cine023")))
    {
        FString Dir;
        if(FParse::Value(FCommandLine::Get(),TEXT("ReviewDir="),Dir))
            FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*2),
                *(Dir/FString::Printf(TEXT("Cue%d.pcm"),Kind)));
    }
    UGameplayStatics::PlaySound2D(W,Wave,.46f);
}
