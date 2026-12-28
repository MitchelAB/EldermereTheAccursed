#include "ChapterCreatureMotion.h"
#include "PassageStrike.h"
#include "Engine/World.h"
#include "WarlockStoryTestEnemy.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

bool UChapterCreatureMotion::Install(AWarlockStoryTestEnemy& Owner,UStaticMeshComponent& Proxy)
{
    if (Owner.FindComponentByClass<UChapterCreatureMotion>()) return true;
    if (Owner.GetNetMode()==NM_DedicatedServer) return false;
    if (!Proxy.GetStaticMesh()) return false;
    const FString Kind=Proxy.GetStaticMesh()->GetName().RightChop(3).LeftChop(5);
    if (Kind!=TEXT("Ram") && Kind!=TEXT("Stag") && Kind!=TEXT("Spider")) return false;
    const FString Path=FString::Printf(TEXT("/Game/WarlockStory/Dev/Highland/SK_%s.SK_%s"),*Kind,*Kind);
    USkeletalMesh* Mesh=LoadObject<USkeletalMesh>(nullptr,*Path);
    if (!Mesh) return false;
    auto* Rig=NewObject<UChapterCreatureMotion>(&Owner);
    Rig->SetupAttachment(Proxy.GetAttachParent());
    Rig->SetRelativeTransform(Proxy.GetRelativeTransform());
    Rig->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Rig->SetCanEverAffectNavigation(false);
    Rig->SetSkinnedAssetAndUpdate(Mesh);
    Rig->bSpider=Kind==TEXT("Spider");
    Rig->bRam=Kind==TEXT("Ram");
    // Anchor the forward chest at the combat capsule. A fixed rest offset
    // keeps stance feet planted and avoids moving the body as the camera moves.
    Rig->AddLocalOffset(FVector(Rig->bSpider ? -20. : (Rig->bRam ? -42. : -64.),0,0));
    Rig->PrimaryComponentTick.bCanEverTick=true;
    Rig->PrimaryComponentTick.TickGroup=TG_PostPhysics;
    Rig->RegisterComponent();
    Rig->SetComponentTickEnabled(true);
    Rig->Last=Owner.GetActorLocation();
    TArray<FName> Joints;
    if (Rig->bSpider)
    {
        Joints={TEXT("Spine"),TEXT("Head")};
        for (int32 I=0;I<8;++I)
            for (const TCHAR* Prefix:{TEXT("Base"),TEXT("Knee"),TEXT("Ankle")})
                Joints.Add(FName(*FString::Printf(TEXT("%s%d"),Prefix,I)));
    }
    else Joints={TEXT("Spine"),TEXT("Neck"),TEXT("Head"),TEXT("ForeL"),TEXT("ForeR"),TEXT("KneeL"),TEXT("KneeR"),
        TEXT("HoofL"),TEXT("HoofR"),TEXT("HindL"),TEXT("HindR"),TEXT("HockL"),TEXT("HockR"),TEXT("HeelL"),TEXT("HeelR")};
    for (const FName Key:Joints)
    {
        if (Rig->GetBoneIndex(Key)==INDEX_NONE) { Rig->DestroyComponent(); return false; }
        Rig->Rest.Add(Key,Rig->GetBoneTransformByName(Key,EBoneSpaces::ComponentSpace));
    }
    UE_LOG(LogTemp,Display,TEXT("%s driven joints %d, head %s"),*Kind,Rig->Rest.Num(),*Rig->Rest.FindChecked(TEXT("Head")).GetLocation().ToString());
    return true;
}

// Foot controls are above the sole. Rest meshes already have their soles
// at local Z zero, so only the change in ground height belongs in the IK.
double UChapterCreatureMotion::GroundOffset(int32 Index,const FVector& Foot,double Dt,bool Sample)
{
    if (Sample)
    {
        const FVector Base=GetComponentTransform().TransformPosition(FVector(Foot.X,Foot.Y,0));
        const FVector Span(0,0,18.);
        FHitResult Hit;
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(ChapterFoot),false,GetOwner());
        FloorTarget[Index]=0.;
        if (GetWorld()->LineTraceSingleByObjectType(Hit,Base+Span,Base-Span,
            FCollisionObjectQueryParams(ECC_WorldStatic),Query) && Hit.ImpactNormal.Z>.7 && !Hit.bStartPenetrating)
        {
            FloorTarget[Index]=FMath::Clamp(Hit.ImpactPoint.Z-Base.Z,-12.,14.);
        }
    }
    FloorOffset[Index]=FMath::FInterpTo(FloorOffset[Index],FloorTarget[Index],Dt,22.);
    return FloorOffset[Index];
}

void UChapterCreatureMotion::TickComponent(float Dt,ELevelTick Type,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Dt,Type,Tick);
    const auto* Enemy=Cast<AWarlockStoryTestEnemy>(GetOwner());
    if (!Enemy || Rest.Num()!=(bSpider?26:15) || Dt<=0.) return;
    const bool Dead=Enemy->GetState()==EWarlockStoryTestEnemyState::Defeated;
    const FVector Here=Enemy->GetActorLocation();
    const double Travel=FMath::Min(20.,FVector::Dist2D(Here,Last));
    Last=Here;
    Age+=Dt;
    StrikeAge+=Dt;
    if (Dead) Fall=FMath::Min(1.,Fall+Dt/.84);
    const double Down=FMath::SmoothStep(0.,1.,Fall);
    FloorTimer-=Dt;
    const bool SampleFloor=!Dead && FloorTimer<=0.;
    if (SampleFloor) FloorTimer=Travel>.01 ? 1./30. : 1./12.;
    const double Cycle=bSpider?106.:(bRam?90.:134.);
    Stride=FMath::FInterpTo(Stride,Dead?0.:FMath::Min(1.,Travel/(150.*Dt)),Dt,12.);
    Phase=FMath::Fmod(Phase+Travel/(Cycle*FMath::Max(.25,Stride)),1.);
    const double Beat=FMath::Cos(Phase*UE_TWO_PI*2.)*Stride;
    const double Contact=bWindup ? PassageStrike::Contact : .13;
    const double Settle=bWindup ? PassageStrike::Recovery : .63;
    const double Brace=bWindup && !Dead ? FMath::SmoothStep(0.,.23,StrikeAge)*
        (1.-FMath::SmoothStep(.25,Contact,StrikeAge)) : 0.;
    const double Thrust=Dead ? 0. : FMath::SmoothStep(Contact-.13,Contact,StrikeAge)*
        (1.-FMath::SmoothStep(Contact+.02,Settle,StrikeAge));
    const double Breath=FMath::Sin(Age*2.32)*(1.-Down);
    HitAge+=Dt;
    const double Hit=Dead ? 0. : FMath::SmoothStep(0.,.06,HitAge)*(1.-FMath::SmoothStep(.06,.36,HitAge));
    const FVector Bob=FVector(-4.*Hit-6.*Brace,HitSide*Hit*3.,-2.*Hit-(bSpider?7.:3.)*Brace)+FVector(bSpider?Thrust*10.:0.,bSpider?1.4*Stride*FMath::Sin(Phase*UE_TWO_PI):0.,.9*Breath-(bRam?1.7*Stride:0.)-(bRam?1.3:2.2)*Beat-(bSpider?Down*30.:0.));
    auto At=[&](FName N){return Rest.FindChecked(N).GetLocation();};
    auto Set=[&](FName N,FVector V,FQuat Q)
    {
        FTransform Pose=Rest.FindChecked(N);
        Pose.SetLocation(V);
        Pose.SetRotation(Q*Pose.GetRotation());
        SetBoneTransformByName(N,Pose,EBoneSpaces::ComponentSpace);
    };
    Set(TEXT("Spine"),At(TEXT("Spine"))+Bob,FQuat::Identity);
    if (bSpider)
    {
        Set(TEXT("Head"),At(TEXT("Head"))+Bob+FVector(7.*Thrust,0,2.*Breath),FRotator(11.*Hit+12.*Brace-19.*Thrust,HitSide*Hit*13.+2.*Breath,0).Quaternion());
        // Alternate four supporting legs. Keep the distal link upright in stance.
        for (int32 I=0;I<8;++I)
        {
            const FName RootKey=*FString::Printf(TEXT("Base%d"),I);
            const FName JointKey=*FString::Printf(TEXT("Knee%d"),I);
            const FName EndKey=*FString::Printf(TEXT("Ankle%d"),I);
            const FVector H=At(RootKey),K=At(JointKey),F=At(EndKey);
            const double T=FMath::Fmod(Phase+(((I%2)^(I/4))?.5:0.)+(I%4)/56.,1.);
            constexpr double Stance=30./56.;
            const double Swing=FMath::Max(0.,(T-Stance)/(1.-Stance));
            const double Raise=FMath::Square(FMath::Sin(Swing*UE_DOUBLE_PI))*Stride;
            const double X=Stride*Cycle*(Stance*.5-T+FMath::SmoothStep(0.,1.,Swing));
            const double Rake=I%4==0?Thrust+.65*Brace:0.;
            const FVector Hip=H+Bob;
            FVector Tip=F+FVector(X+Rake*14.,0,17.*Raise+Rake*23.)-(F-H).GetSafeNormal2D()*Down*54.;
            Tip.Z+=GroundOffset(I,Tip,Dt,SampleFloor)*(1.-Down);
            const FVector Axis=(Tip-Hip).GetSafeNormal();
            const double A=(K-H).Size(),B=(F-K).Size();
            const double L=FMath::Clamp((Tip-Hip).Size(),FMath::Abs(A-B)+.1,A+B-.01);
            const double D=(A*A-B*B+L*L)/(2.*L);
            const FVector Pole=FVector::VectorPlaneProject(K-H,Axis).GetSafeNormal();
            const FVector Knee=Hip+Axis*D+Pole*FMath::Sqrt(FMath::Max(0.,A*A-D*D));
            Set(RootKey,Hip,FQuat::FindBetweenVectors(K-H,Knee-Hip));
            Set(JointKey,Knee,FQuat::FindBetweenVectors(F-K,Tip-Knee));
            Set(EndKey,Tip,FRotator(-5.44*Raise*FMath::Cos(Swing*UE_DOUBLE_PI),0,-FMath::Sign(F.Y)*52.*Down).Quaternion());
        }
        if (Fall>=1.) SetComponentTickEnabled(false);
        return;
    }
    const FQuat Neck=FRotator(9.*Hit+(bRam?-16.:12.)*Brace-3.+Breath*1.4+Beat*3.-(bRam?37.:27.)*Thrust-16.*Down,HitSide*Hit*10.+3.*Breath,0).Quaternion();
    const FVector Base=At(TEXT("Neck"));
    Set(TEXT("Neck"),Base+Bob,Neck);
    Set(TEXT("Head"),Base+Bob+Neck.RotateVector(At(TEXT("Head"))-Base),
        Neck*FRotator(-8.*Thrust-2.*Beat,3.*Breath,2.*Breath).Quaternion());
    // Alternating diagonal pairs. During stance the hoof moves back at root speed.
    static const FName Legs[4][3]={{TEXT("ForeL"),TEXT("KneeL"),TEXT("HoofL")},{TEXT("ForeR"),TEXT("KneeR"),TEXT("HoofR")},
        {TEXT("HindL"),TEXT("HockL"),TEXT("HeelL")},{TEXT("HindR"),TEXT("HockR"),TEXT("HeelR")}};
    for (int32 I=0;I<4;++I)
    {
        const auto& L=Legs[I];
        const FVector H=At(L[0]),K=At(L[1]),F=At(L[2]);
        const double T=FMath::Fmod(Phase+((I==1 || I==2)?.5:0.),1.);
        const double Swing=FMath::Max(0.,2.*T-1.);
        const double Lift=FMath::Square(FMath::Sin(UE_DOUBLE_PI*Swing))*Stride;
        const double X=Stride*(Cycle*(.25-T+FMath::SmoothStep(0.,1.,Swing))+(bRam?.77*(H.X-F.X):0.));
        FVector Foot=F+FVector(X,0,(bRam?9.5:16.)*Lift+Down*(bRam?23.:32.));
        Foot.Z+=GroundOffset(I,Foot,Dt,SampleFloor)*(1.-Down);
        FVector Hip=H+Bob;
        const double A=(K-H).Size(),B=(F-K).Size();
        if (bRam)
        {
            Hip.X+=3.5*Stride*FMath::Cos(UE_TWO_PI*T);
            const double Excess=(Foot-Hip).Size()-(A+B-.4);
            Hip.Z-=Stride*.5*(Excess+FMath::Sqrt(Excess*Excess+.64));
        }
        const FVector Axis=(Foot-Hip).GetSafeNormal();
        const double Reach=FMath::Clamp((Foot-Hip).Size(),A-B+.1,A+B-.01);
        const double D=(A*A-B*B+Reach*Reach)/(2.*Reach);
        const FVector Bend=FVector::VectorPlaneProject(FVector::ForwardVector,Axis).GetSafeNormal()*(I<2?1.:-1.);
        const FVector Joint=Hip+Axis*D+Bend*FMath::Sqrt(FMath::Max(0.,A*A-D*D));
        Set(L[0],Hip,FQuat::FindBetweenVectors(K-H,Joint-Hip));
        Set(L[1],Joint,FQuat::FindBetweenVectors(F-K,Foot-Joint));
        Set(L[2],Foot,FRotator((bRam?-17.:-21.)*Lift*FMath::Cos(Swing*UE_DOUBLE_PI),0,0).Quaternion());
    }
    if (Dead)
    {
        SetRelativeRotation(FRotator(0,0,89.*Down));
        SetRelativeLocation(FVector(GetRelativeLocation().X,-At(TEXT("Spine")).Z*Down,-90.+33.*Down));
        if (Fall>=1.) SetComponentTickEnabled(false);
    }
}
