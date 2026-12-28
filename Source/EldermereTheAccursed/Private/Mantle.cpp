#include "BurialDress.h"
#include "Motion02.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// Rest-space tailoring in centimetres. Keep the existing animated hands, boots and face.
void BurialDress::Mantle(USkeletalMeshComponent* Driver,bool Crimson,bool Wear)
{
    if(!Driver)return;
    auto* Owner=Driver->GetOwner();
    auto* Motion=Owner->FindComponentByClass<UMotion02>();
    if(!Motion || !Motion->Rig)return;
    TInlineComponentArray<UProceduralMeshComponent*> Parts(Owner);
    bool Found=false;
    for(auto* Part:Parts)if(Part->ComponentHasTag(TEXT("Accursed")))
    {Part->SetVisibility(Wear);Found=true;}
    if(Found || !Wear)return;
    auto* Wool=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/People02/M_Costume"));
    if(!Wool)return;
    const auto& Skeleton=Driver->GetSkeletalMeshAsset()->GetRefSkeleton();
    auto Rest=[&](FName Socket){
        FTransform Ref=FTransform::Identity;
        for(int I=Skeleton.FindBoneIndex(Socket);I!=INDEX_NONE;I=Skeleton.GetParentIndex(I))Ref*=Skeleton.GetRefBonePose()[I];
        return Ref;
    };
    auto Base=Rest(TEXT("pelvis")).GetLocation();
    const FLinearColor Dye=Crimson?FLinearColor(.116f,.028f,.033f):FLinearColor(.052f,.041f,.089f);
    const FLinearColor Dark(.034f,.037f,.045f),Leather(.108f,.059f,.028f),Braid(.36f,.209f,.073f);
    // Profiles along Z are height, lateral and sagittal radii, forward offset and opening angle.
    struct Row{double Z,X,Y,Shift=0,Split=0;};
    auto Cut=[&](FName Socket,FLinearColor Color,double Pleat,TArray<Row> Rows,bool Hood=false)
    {
        const auto Bone=Rest(Socket);
        const FVector Root=Hood?Bone.GetLocation():Base;
        auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Mesh->ComponentTags.Add(TEXT("Accursed"));
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetupAttachment(Motion->Rig,Socket);
        Mesh->SetRelativeTransform(Bone.Inverse());
        TArray<FVector> V,N;
        TArray<int32> Faces;
        TArray<FVector2D> UV,Weave;
        constexpr int Steps=56;
        for(int K=0;K<Rows.Num();++K)
        {
            auto R=Rows[K];
            for(int I=0;I<=Steps;++I)
            {
                double T=R.Split+2*(PI-R.Split)*I/Steps;
                const double Fold=sin(11*T+R.Z*.023)+.41*sin(17*T+.1*R.Z);
                double F=Fold*Pleat;
                double Edge=(K<2 && !Hood)?(sin(T*6)+.57*cos(13*T))*Pleat:0;
                V.Add(Root+FVector((R.X+F)*sin(T),(R.Y+F)*cos(T)+R.Shift,R.Z+Edge));
                N.Add(FVector(sin(T),cos(T),K==Rows.Num()-1?.6:.08).GetSafeNormal());
                UV.Emplace(.3,.55-.063*Fold);
                Weave.Emplace(2.*I/Steps,R.Z/65.);
                int A=V.Num()-1;
                if(K && I)
                {
                    int B=A-Steps-1;
                    Faces.Append({B-1,B,A,A,A-1,B-1,A,B,B-1,B-1,A-1,A});
                }
            }
        }
        Mesh->CreateMeshSection_LinearColor(0,V,Faces,N,UV,Weave,{},{},{},{},false);
        auto* Cloth=UMaterialInstanceDynamic::Create(Wool,Mesh);
        Cloth->SetVectorParameterValue(TEXT("Tint"),Color);
        Mesh->SetMaterial(0,Cloth);
        Mesh->RegisterComponent();
    };
    Cut("pelvis",Dark,1.34,{{-81,32,43,-5,.37},{-78,32,43,-5,.37},{-57,29,40,-4,.29},{-25,24,29,-3,.19},{-10,23,23,-2},{13,20,16}});
    Cut("pelvis",Dye,1.24,{{-70,35,45,-7,.97},{-65,34,44,-7,.9},{-30,28,34,-4,.6},{-9,24,26,-3,.42},{12,21,18}});
    Cut("spine_03",Dark,.56,{{2,21,17},{17,20,17},{32,25,20},{42,24,20},{51,14,13}});
    Cut("pelvis",Leather,.18,{{6,22,19},{13,22,18}});
    Cut("pelvis",Braid,.18,{{10,22.5,19.7},{11,22.5,19.7}});
    Cut("spine_03",Dye,1.02,{{33,31,23,-1,.24},{40,30,22},{47,26,21},{54,19,17},{60,14,14}});
    Cut("spine_03",Braid,.88,{{34,31.5,23.6,-1,.24},{35,31.5,23.6,-1,.24}});
    Cut("head",Dark,.47,{{-13,18,17,-1,.28},{-6,17,20,0,.59},{4,16,21,1,.66},{12,15,22,2,.5},{17,13,21,4,.18},{21,9,14,2},{24,2,3,-1},{24,0,0}},true);
    Cut("head",Dye,.38,{{-13,18.6,18,-1,.37},{-6,17.8,21,0,.68},{4,16.9,22,1,.75},{12,15.8,23,2,.59},{17,13.8,22,4,.27},{22,9.8,15,2},{25,0,0}},true);
}
