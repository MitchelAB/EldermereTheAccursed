#include "Motion02.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimationAsset.h"
#include "DemoJourney.h"
#include "Grounds.h"
#include "TrialRange.h"

UMotion02::UMotion02()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

void UMotion02::SetUp(USkeletalMeshComponent* Source,UDemoJourney* Journey,FName Design)
{
    Driver=Source;
    Story=Journey;
    Role=Design;
    Rig=NewObject<UPoseableMeshComponent>(GetOwner());
    Rig->SetupAttachment(Source);
    Rig->SetSkinnedAssetAndUpdate(Source->GetSkeletalMeshAsset());
    Rig->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Rig->SetCanEverAffectNavigation(false);
    Rig->SetRenderInMainPass(false);
    Rig->SetRenderInDepthPass(false);
    Rig->SetCastShadow(false);
    Rig->RegisterComponent();
    Rig->SetComponentTickEnabled(false);
    RegisterComponent();
    AddTickPrerequisiteComponent(Source);
}

namespace
{
double Ease(double T,double A,double B){return FMath::SmoothStep(A,B,T);}
double Accent(double T,double A,double B,double C,double D){return Ease(T,A,B)*(1-Ease(T,C,D));}

// Component axes in Manny space: +Y forward, +X anatomical left, Z up.
// Point rotates a parent, preserving bone lengths and the wrist/ankle hierarchy.
struct FPerformance
{
    UPoseableMeshComponent& Mesh;
    FTransform Joint(FName Bone) const {return Mesh.GetBoneTransformByName(Bone,EBoneSpaces::ComponentSpace);}
    FVector At(FName Bone) const {return Joint(Bone).GetLocation();}
    void Set(FName Bone,const FTransform& Value){Mesh.SetBoneTransformByName(Bone,Value,EBoneSpaces::ComponentSpace);}
    void Turn(FName Bone,FQuat Delta)
    {
        FTransform Value=Joint(Bone);
        Value.SetRotation((Delta*Value.GetRotation()).GetNormalized());
        Set(Bone,Value);
    }
    void Aim(FName Start,FName End,FVector Direction,double Weight=1)
    {
        FVector Axis=(At(End)-At(Start)).GetSafeNormal();
        if(Axis.IsNearlyZero() || Direction.IsNearlyZero())return;
        Turn(Start,FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(Axis,Direction.GetSafeNormal()),Weight));
    }
    void Arm(bool Right,FVector Upper,FVector Lower,double Weight)
    {
        if(Weight<=0)return;
        const FName Elbow=Right?TEXT("lowerarm_r"):TEXT("lowerarm_l");
        Aim(Right?TEXT("upperarm_r"):TEXT("upperarm_l"),Elbow,Upper,Weight);
        Aim(Elbow,Right?TEXT("hand_r"):TEXT("hand_l"),Lower,Weight);
    }
    void Chest(double Lean,double Twist,double Tilt,double Look)
    {
        const auto Delta=FRotator(Tilt/3,Twist/3,Lean/3).Quaternion();
        for(auto Bone:{TEXT("spine_01"),TEXT("spine_03"),TEXT("spine_05")})Turn(Bone,Delta);
        Turn(TEXT("neck_01"),FRotator(-Tilt*.45,-Twist*.6,Look-Lean*.4).Quaternion());
    }
    // Solve hip -> knee -> ankle analytically. Counter-rotate the feet to preserve
    // the original sole orientation while the weight drops or the legs split.
    void Lower(double Drop,double Stance,double Weight,double Drift=0,double Lift=0)
    {
        if(Weight<=0)return;
        FTransform Pelvis=Joint(TEXT("pelvis"));
        Pelvis.AddToTranslation(FVector(0,Drift,-Drop)*Weight);
        Set(TEXT("pelvis"),Pelvis);
        for(bool Right:{true,false})
        {
            const double S=Right?-1.:1.;
            const FName Hip=Right?TEXT("thigh_r"):TEXT("thigh_l");
            const FName Knee=Right?TEXT("calf_r"):TEXT("calf_l");
            const FName Foot=Right?TEXT("foot_r"):TEXT("foot_l");
            FTransform Ankle=Joint(Foot);
            const FVector H=At(Hip),K=At(Knee),F=Ankle.GetLocation();
            const double A=(K-H).Size(),B=(F-K).Size();
            const FVector Target=FMath::Lerp(F-FVector(0,Drift,-Drop)*Weight,FVector(S*16,S*Stance,9+(Right?Lift:0)),Weight);
            const FVector Ray=(Target-H).GetSafeNormal();
            const double Dist=FMath::Clamp((Target-H).Size(),FMath::Abs(A-B)+.01,A+B-.01);
            const double Along=(A*A-B*B+Dist*Dist)/(2*Dist);
            const auto Pole=FVector::VectorPlaneProject(FVector(S*.25,1,0),Ray).GetSafeNormal();
            Aim(Hip,Knee,Ray*Along+Pole*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along)));
            Aim(Knee,Foot,H+Ray*Dist-At(Knee));
            Ankle.SetLocation(At(Foot));
            Set(Foot,Ankle);
        }
    }
    void Evade(double T)
    {
        // Low lateral shoulder slip. The capsule already owns the entire dash.
        const double Drive=Accent(T,0,.065,.16,.35);
        const double Land=Accent(T,.11,.215,.24,.36);
        Lower(38,38,Drive,-7,22*(1-Land));
        Chest(42*Drive+9*Land,-32*Drive+22*Land,19*Drive,-13*Drive);
        Arm(true,{-1,-1,-.6},{.4,-.6,-1},Drive);
        Arm(false,{.5,1,-.65},{-1,.6,.85},Drive);
    }
    void Drink(double Time,double Pulse)
    {
        // Counter the generic charged wind-up. Draw one wrist into the ribs
        // while the other keeps the line taut, leaving both legs free to run.
        const double Weight=Ease(Time,.025,.19);
        const double Breath=FMath::Sin(Time*4.6);
        const double Draw=Pulse*(1-Pulse)*4;
        Chest((-7-6*Draw+2*Breath)*Weight,(-44+11*Draw)*Weight,4*Weight,4*Weight);
        for(bool Right:{true,false})
        {
            const double S=Right?-1.:1.;
            const double Pull=Right?.24+.23*Draw-.06*Breath:.48+.34*Draw+.09*Breath;
            Arm(Right,{S*(.28+.53*Pull),1-1.5*Pull,-.16-.72*Pull},
                {-S*(.28+.74*Pull),1-.36*Pull,.08+.62*Pull},Weight);
            Turn(Right?TEXT("hand_r"):TEXT("hand_l"),
                FRotator(S*8*Weight,S*12*Weight,Weight*(-14+20*Pull)).Quaternion());
        }
    }
    void Down(double T,bool Attacker)
    {
        const double Hit=Accent(T,0,.105,.18,.49);
        const double Fold=Accent(T,.03,.36,.41,.81);
        const double Fall=Ease(T,.18,.86);
        const double Bounce=Accent(T,.8,.91,.92,1.08);
        const double Settle=Ease(T,.46,1.06);
        const double Side=Attacker?-1.:1.;
        Lower(35,12,Fold);
        FTransform Root=Joint(TEXT("pelvis"));
        FVector P=Root.GetLocation();
        P.Z=FMath::Lerp(P.Z,17.+3*Bounce,Fall);
        P.X+=Side*Fall*24;
        P.Y-=Fall*(Attacker?63.:25.);
        Root.SetLocation(P);
        Root.SetRotation((FRotator(0,Side*28*Fall,-89*Fall).Quaternion()*Root.GetRotation()).GetNormalized());
        Set(TEXT("pelvis"),Root);
        Chest(-14*Hit+33*Fold+5*Settle,Side*(22*Hit-8*Fall),Side*8*Fold,-13*Hit+8*Settle);
        for(bool Right:{true,false})
        {
            const double S=Right?-1.:1.;
            const FName Hip=Right?TEXT("thigh_r"):TEXT("thigh_l");
            const FName Knee=Right?TEXT("calf_r"):TEXT("calf_l");
            Aim(Hip,Knee,{S*.21-Side*.38,1,Right?.14:.04},Fall);
            Aim(Knee,Right?TEXT("foot_r"):TEXT("foot_l"),{S*.18-Side*.4,1,Right?-.3:-.17},Fall);
            Arm(Right,{S,0,1},{S,.15,.6},Hit);
            Arm(Right,{S*.86,.72,-.18},{S*.34,1,.04},Settle);
        }
    }
    void Robbery(double T)
    {
        const double Threat=Accent(T,.16,.68,1.86,2.19);
        const double Wind=Accent(T,1.91,2.32,2.33,2.59);
        const double Strike=Accent(T,2.32,2.59,2.68,3.27);
        const double Ready=Accent(T,3.64,4.34,5.36,5.76);
        const double Lunge=Accent(T,5.24,5.77,5.81,6.08);
        const double Reach=Strike+Lunge;
        Lower(18,29,Reach);
        Chest(19*Reach-8*Wind,34*Wind-29*Reach+17*Ready,-8*Reach,5*Threat);
        Arm(false,{.38,1,-.8},{-.14,1,.51},Threat+Ready);
        Arm(true,{-1,-.57,.3},{.45,.1,1},Wind+Ready);
        Arm(true,{.25,1,-.14},{.16,1,-.25},Reach);
        Arm(false,{.86,-1,-.5},{.1,-.4,-1},Reach);
        if(T>=5.8)Down(T-5.8,true);
    }
    void Defend(double T)
    {
        const double Guard=Accent(T,1.35,1.93,2.56,2.76);
        Lower(12,20,Guard);
        Chest(12*Guard,24*Guard,-5*Guard,-9*Guard);
        Arm(false,{.54,1,-.26},{-.78,.68,.86},Guard);
        Arm(true,{-.9,-.65,-.51},{-.24,-1,-.23},Guard);
        if(T>=2.59)Down(T-2.59,false);
    }
    void Witness(double T)
    {
        const double Fear=Accent(T,.6,1.41,5.53,5.85);
        const double Flinch=Accent(T,2.51,2.78,2.91,3.62);
        const double Shy=Accent(T,5.16,5.69,5.81,6.45);
        const double Shock=Accent(T,5.69,5.82,5.98,6.74);
        const double Grief=Accent(T,7.04,8.15,9.85,11.24);
        Lower(26,19,Shy,-7);
        Lower(49,34,Grief,-16);
        Chest(-8*Fear-19*Flinch-22*Shy+39*Grief,12*Fear+20*Shy-27*Shock,9*Flinch,19*Grief);
        Arm(true,{-.38,.47,-1},{.5,.84,.8},Fear);
        Arm(false,{.47,.52,-1},{-.7,.9,.55},Fear);
        Arm(false,{.46,1,.32},{-.8,.44,1},Shy);
        Arm(true,{-.46,.85,.18},{.42,.56,1},Shy);
        Arm(false,{.8,1,.39},{-.11,1,.68},Shock);
        Arm(true,{-1,.83,-.38},{.41,.94,.12},Shock);
        Arm(true,{-.24,.74,-1},{.1,.96,-.64},Grief);
        Arm(false,{.35,.15,-1},{-.66,.7,-.19},Grief);
    }
    void BreakThrough(double T)
    {
        const double Brace=Accent(T,.09,.49,.95,1.36);
        const double Drop=Ease(T,.98,1.49);
        Lower(31,26,Brace);
        const double Slip=Accent(T,.46,.82,1.11,1.51);
        Aim(TEXT("thigh_l"),TEXT("calf_l"),{.34,.76,-.39},Slip);
        Aim(TEXT("calf_l"),TEXT("foot_l"),{.36,-.53,-.79},Slip);
        Chest(29*Brace-35*Drop-9*Slip,-21*Brace+27*Drop,-16*Drop,14*Brace);
        for(bool Right:{true,false})
        {
            const double S=Right?-1.:1.;
            const double Wave=FMath::Sin(T*8+S);
            Arm(Right,{S,.08,.17+Drop*(.81+.33*Wave)},{S*.48,.63,1},FMath::Max(Brace,Drop));
            Aim(Right?TEXT("thigh_r"):TEXT("thigh_l"),Right?TEXT("calf_r"):TEXT("calf_l"),{S*.26,.54+Wave*.43,-.7},Drop);
            Aim(Right?TEXT("calf_r"):TEXT("calf_l"),Right?TEXT("foot_r"):TEXT("foot_l"),{S*.14,-.72+Wave*.21,-1},Drop);
        }
    }
    void Recover(double T)
    {
        const double Rise=1-Ease(T,.32,1.24);
        const double Ache=1-Ease(T,.83,1.45);
        Lower(56+11*Accent(T,0,.14,.19,.45),29,Rise,-13);
        Chest(44*Rise+9*Ache,16*Ache,-21*Rise,21*Rise);
        Arm(false,{.3,.32,-1},{-.18,.38,-1},Rise);
        Arm(true,{-.28,.7,-1},{1,.25,.48},Ache);
    }
};
}

void UMotion02::TickComponent(float Dt,ELevelTick TickType,FActorComponentTickFunction* ThisTick)
{
    Super::TickComponent(Dt,TickType,ThisTick);
    auto* Journey=Story.Get();
    if(!Journey || !Driver || !Rig || !Rig->RequiredBones.IsValid())return;
    // Freeze completed death poses across the ambush-to-flight state change.
    if(Role!=TEXT("Farmer") && (Journey->State.Stage==EJourney::Flight || Journey->State.Stage==EJourney::Fall))return;
    const bool Casting=Gesture.IsValid();
    auto* Instance=Driver->GetSingleNodeInstance();
    auto* Animation=Instance?Instance->GetAnimationAsset():nullptr;
    if(Clip.Get()!=Animation || WasCasting!=Casting)
    {
        Transition=Previous;
        BlendTime=0;
        Clip=Animation;
        WasCasting=Casting;
    }
    if(Casting)Rig->BoneSpaceTransforms=Gesture->BoneSpaceTransforms;
    else Rig->CopyPoseFromSkeletalComponent(Driver);
    const bool Drinking=Casting && Journey->Crimson() && Journey->C->Active==Starter::Drain && Journey->DrainTarget.IsValid();
    FRotator Facing=Casting?Gesture->GetRelativeRotation():FRotator::ZeroRotator;
    if(Drinking)
    {
        const auto Aim=Journey->DrainTarget->GetActorLocation()-Driver->GetComponentLocation();
        Facing.Yaw=FMath::FindDeltaAngleDegrees(Driver->GetComponentRotation().Yaw+90.,Aim.Rotation().Yaw);
    }
    Rig->SetRelativeRotation(FMath::RInterpConstantTo(Rig->GetRelativeRotation(),Facing,Dt,1350));
    auto& Bones=Rig->BoneSpaceTransforms;
    if(BlendTime<.13f && Transition.Num()==Bones.Num())
    {
        BlendTime+=Dt;
        const float Alpha=FMath::SmoothStep(0.f,.13f,BlendTime);
        for(int I=0;I<Bones.Num();++I)
        {
            const FTransform To=Bones[I];
            Bones[I].Blend(Transition[I],To,Alpha);
        }
    }
    Previous=Bones;
    FPerformance Pose{*Rig};
    const auto Stage=Journey->State.Stage;
    const double T=Journey->SceneTime;
    if(Role==TEXT("Farmer"))
    {
        auto* Hero=Journey->W;
        const double Elapsed=Hero->DodgeCooldown-Hero->DodgeLeft;
        if(Stage==EJourney::Dawn)
        {
            const double Gaze=Accent(T,3,9,15,20);
            Pose.Chest(-5*Gaze,9*Gaze,0,-17*Gaze);
            Pose.Arm(false,{.8,.82,.2},{-.77,.4,.94},Accent(T,10,12,14,16));
        }
        else if(Stage==EJourney::Ambush)Pose.Witness(T);
        else if(Stage==EJourney::Fall)Pose.BreakThrough(T);
        else if(Stage==EJourney::Arrival && Journey->RiseOnArrival && Journey->Age<1.45f)Pose.Recover(Journey->Age);
        else if(Hero->DodgeLeft>0 && Elapsed<.36)Pose.Evade(Elapsed);
        else if(Drinking)
        {
            Pose.Drink(Journey->C->Clock,Journey->DrainPulse);
            Previous=Bones; // Blend out of the actual last pull on interruption.
        }
    }
    else if(Stage==EJourney::Ambush)
    {
        if(Role==TEXT("Traveller"))Pose.Defend(T);
        else if(Role==TEXT("Robber"))Pose.Robbery(T);
    }
    else if(Stage==EJourney::Settlement && Journey->HintTime>0)
    {
        const double Invite=Accent(4-Journey->HintTime,0,.57,1.65,2.51);
        Pose.Chest(5*Invite,18*Invite,0,7*Invite);
        Pose.Arm(false,{1,.45,-.74},{.83,.2,.3},Invite);
    }
    Rig->RefreshBoneTransforms();
}
