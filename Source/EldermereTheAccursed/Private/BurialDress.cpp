#include "BurialDress.h"
#include "Motion02.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void BurialDress::Fit(USkeletalMeshComponent* Driver,const TCHAR* Role,UDemoJourney* Journey,UMaterialInstanceDynamic* Dye)
{
    const auto& Skeleton=Driver->GetSkeletalMeshAsset()->GetRefSkeleton();
    Driver->SetRenderInMainPass(false);
    Driver->SetRenderInDepthPass(false);
    Driver->SetCastShadow(false);
    Driver->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    auto* Motion=NewObject<UMotion02>(Driver->GetOwner());
    Motion->SetUp(Driver,Journey,FName(Role));
    static const FName Pieces[]={"pelvis","spine_03","head","upperarm_l","lowerarm_l","hand_l","thigh_l","calf_l","foot_l",
        "upperarm_r","lowerarm_r","hand_r","thigh_r","calf_r","foot_r"};
    for(FName Bone:Pieces)
    {
        auto Path=FString::Printf(TEXT("/Game/People02/SM_%s_%s"),Role,*Bone.ToString());
        UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
        const int Index=Skeleton.FindBoneIndex(Bone);
        if(!ensure(Mesh && Index!=INDEX_NONE))continue;
        FTransform Ref=FTransform::Identity;
        for(int I=Index;I!=INDEX_NONE;I=Skeleton.GetParentIndex(I))Ref*=Skeleton.GetRefBonePose()[I];
        auto* Part=NewObject<UStaticMeshComponent>(Driver->GetOwner());
        Part->SetStaticMesh(Mesh);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetupAttachment(Motion->Rig,Bone);
        Part->SetRelativeTransform(Ref.Inverse());
        Part->ComponentTags.Add(TEXT("Costume"));
        if(Dye)Part->SetMaterial(0,Dye);
        Part->RegisterComponent();
    }
}

void BurialDress::Transfer(USkinnedMeshComponent* From,USkinnedMeshComponent* To)
{
    // The wardrobe stays attached to its output skeleton during spell transitions.
    if(auto* Motion=From->GetOwner()->FindComponentByClass<UMotion02>())
    {
        Motion->Gesture=Cast<UPoseableMeshComponent>(To);
        return;
    }
    TArray<USceneComponent*> Parts;
    From->GetChildrenComponents(false,Parts);
    for(auto* Part:Parts)
        if(Part->ComponentHasTag(TEXT("Costume")))
            Part->AttachToComponent(To,FAttachmentTransformRules::KeepRelativeTransform,Part->GetAttachSocketName());
}
