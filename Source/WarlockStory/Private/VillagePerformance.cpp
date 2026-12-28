#include "VillagePerformance.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Actor.h"

bool FVillagePerformance::Bind(AActor& Actor, bool bAttacker)
{
    auto* Proxy=Cast<UStaticMeshComponent>(Actor.GetRootComponent());
    if (!Proxy) return false;
    const TCHAR* Keys[]={TEXT("TravellerCoatDetail"),TEXT("TravellerCowl"),
        TEXT("TravellerSleeveADetail"),TEXT("TravellerGloveA"),TEXT("Servant/SM_WalkerThighA"),
        TEXT("Servant/SM_WalkerShinA"),TEXT("Servant/SM_WalkerFootA"),
        TEXT("TravellerSleeveBDetail"),TEXT("TravellerGloveB"),TEXT("Servant/SM_WalkerThighB"),
        TEXT("Servant/SM_WalkerShinB"),TEXT("Servant/SM_WalkerFootB"),bAttacker?TEXT("OutlawLids"):TEXT("GuideLids")};
    TArray<UStaticMesh*> Meshes;
    for (const TCHAR* Key:Keys)
    {
        const FString Asset=FString(TEXT("/Game/WarlockStory/Dev/Highland/"))+
            (FCString::Strchr(Key,'/') ? TEXT("") : TEXT("SM_"))+
            (FString(Key)==TEXT("TravellerCowl") ? (bAttacker ? TEXT("OutlawHeadDetail") : TEXT("GuideHeadDetail")) : Key);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Asset);
        if (!Mesh) return false;
        Meshes.Add(Mesh);
    }
    bThreat=bAttacker;
    SideA=Meshes[2]->GetBounds().Origin.Y<0. ? -1. : 1.;
    Previous=Actor.GetActorLocation();
    for (auto* Mesh:Meshes)
    {
        auto* Part=NewObject<UStaticMeshComponent>(&Actor,NAME_None,RF_Transient);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetStaticMesh(Mesh);
        if (!bThreat && Part->GetMaterialIndex(TEXT("GraveSash"))!=INDEX_NONE)
            Part->SetMaterialByName(TEXT("GraveSash"),LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Game/WarlockStory/Dev/Highland/Village/M_TravelHair")));
        Part->RegisterComponent();
        Parts.Add(Part);
    }
    {
        const TCHAR* HeadPath=bThreat ? TEXT("/Game/WarlockStory/Dev/Cast/SM_AssailantFace.SM_AssailantFace")
                                      : TEXT("/Game/WarlockStory/Dev/Cast/SM_EscortFace.SM_EscortFace");
        auto* Face=LoadObject<UStaticMesh>(nullptr,HeadPath);
        auto* Hood=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/WarlockStory/Dev/Highland/SM_VillageRainHood.SM_VillageRainHood"));
        if (Face && Hood)
        {
            auto* Cape=NewObject<UStaticMeshComponent>(&Actor,NAME_None,RF_Transient);
            Cape->SetMobility(EComponentMobility::Movable);
            Cape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Cape->SetCanEverAffectNavigation(false);
            Cape->SetStaticMesh(Hood);
            if (bThreat)
            {
                if (auto* Dark=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/WarlockStory/Dev/Highland/Servant/M_WornGraveShadow")))
                    Cape->SetMaterialByName(TEXT("GraveCloth"),Dark);
            }
            Cape->RegisterComponent();
            RainHood=Cape;
            Parts[1]->EmptyOverrideMaterials();
            Parts[1]->SetStaticMesh(Face);
            UE_LOG(LogTemp,Display,TEXT("Village %s face and rain hood mounted"),bThreat ? TEXT("attacker") : TEXT("escort"));
        }
    }
    if (bAttacker)
    {
        if (auto* Blade=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/WarlockStory/Dev/Highland/SM_OutlawDagger.SM_OutlawDagger")))
        {
            auto* Item=NewObject<UStaticMeshComponent>(&Actor,NAME_None,RF_Transient);
            Item->SetStaticMesh(Blade);
            Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Item->SetCanEverAffectNavigation(false);
            Item->SetupAttachment(Parts[8].Get());
            Item->SetRelativeLocationAndRotation(FVector(2.2,3.1*SideA,-32.2),FRotator(-58,-124*SideA,54*SideA));
            Item->RegisterComponent();
            Dagger=Item;
        }
    }
    Proxy->SetVisibility(false);
    Pose(Actor,0.);
    UE_LOG(LogTemp,Display,TEXT("Village cast rig bound %s (%d parts)"),*Actor.GetName(),Parts.Num());
    return true;
}

void FVillagePerformance::Pose(AActor& Actor,double Dt,double T)
{
    if (Parts.Num()!=13) return;
    for (const auto& P:Parts) if (!P.IsValid()) return;
    const FVector Root=Actor.GetActorLocation();
    const double Travel=FVector::Dist2D(Root,Previous);
    Previous=Root;
    Clock+=Dt;
    const auto Ramp=[T](double A,double B){return FMath::SmoothStep(A,B,T);};
    const double Fall=bThreat ? Ramp(5.23,6.43) : Ramp(2.15,2.93);
    const double Lunge=Ramp(4.35,5.11)*(1.-Ramp(5.15,5.60));
    const double Strike=bThreat ? Ramp(1.22,1.93)*(1.-Ramp(2.04,2.54))+Lunge : 0.;
    const double Guard=bThreat ? Ramp(2.57,3.8)*(1.-Ramp(4.34,4.94)) :
        Ramp(.25,1.41)*(1.-Ramp(2.05,2.68));
    const double Speed=Travel/FMath::Max(.001,Dt);
    Weight=FMath::FInterpTo(Weight,FMath::Clamp(Speed/185.,0.,1.)*(1.-Fall),Dt,14.);
    Phase=FMath::Fmod(Phase+FMath::Min(Travel,14.)/154.,1.);
    const double Breath=FMath::Sin(Clock*2.55)*(1.-Fall);
    const double Yaw=Actor.GetActorRotation().Yaw;
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    // Fold at the hips as the sequence tips the performer onto the ground.
    const double Pitch=Actor.GetActorRotation().Pitch;
    const FQuat Body=FRotator(Pitch-5.*Weight+Breath,Yaw+4.*Weight*FMath::Sin(Phase*UE_TWO_PI)-18.*Strike,0).Quaternion();
    const double Lift=FMath::Max(0.,Root.Z-28.)*Fall;
    const FVector Pelvis(Root.X,Root.Y,90.+1.8*Weight*FMath::Cos(Phase*UE_TWO_PI*2.)-73.*Fall+Lift);
    auto Place=[this](int32 I,FVector At,FQuat Q)
    {
        Parts[I]->SetWorldLocationAndRotation(At,Q);
    };
    Place(0,Pelvis,Body);
    // The escort checks over a shoulder while moving. Stagger the two blink clocks.
    const double Glance=!bThreat && T<0. ? Weight*FMath::SmoothStep(.3,.9,FMath::Sin(1.46*Clock)) : 0.;
    FRotator Look=FRotator::ZeroRotator;
    if (!bThreat && T<0.)
    {
        if (const APawn* Viewer=UGameplayStatics::GetPlayerPawn(&Actor,0))
        {
            const FVector Local=Facing.UnrotateVector(Viewer->GetPawnViewLocation()-Pelvis-FVector(0,0,75));
            const FRotator Aim=Local.Rotation();
            const double Interest=(1.-Weight)*(1.-FMath::SmoothStep(190.,390.,Local.Size()))
                *(1.-FMath::SmoothStep(55.,100.,FMath::Abs(Aim.Yaw)));
            Look=FRotator(FMath::Clamp(Aim.Pitch+5.,-15.,18.),FMath::Clamp(Aim.Yaw,-47.,47.),0)*Interest;
        }
    }
    Gaze=FMath::RInterpTo(Gaze,Look,Dt,6.);
    const FQuat Head=Body*FRotator(Gaze.Pitch-5.+Breath-14.*Fall+4.*Guard,Gaze.Yaw+6.*FMath::Sin(Clock*1.4)*(1.-Weight)*(1.-Fall)-43.*Glance,2.*Glance).Quaternion();
    const FVector Pivot=Pelvis+Body.RotateVector(FVector(0,0,57.5));
    if (RainHood.IsValid())
    {
        RainHood->SetWorldLocationAndRotation(Pelvis+Body.RotateVector(FVector(0,0,56)),Body);
        // Align the neutral face to the neck while the cape stays on the shoulders.
        const FQuat Turn=FQuat::Slerp(Body,Head,.58);
        // The two preview heads have different source stature. Keep both eye lines
        // 16.5 cm above the neck pivot, even during the attack and fall.
        const FVector Origin=bThreat ? FVector(1.78,0,-159.18) : FVector(1.65,0,-151.25);
        Place(1,Pivot+Turn.RotateVector(Origin),Turn*FRotator(0,-90,0).Quaternion());
    }
    else Place(1,Pivot,Head);
    const double Time=FMath::Fmod(Clock+(bThreat?1.24:.02),bThreat?3.79:3.16);
    const double Close=FMath::Max(Fall,FMath::SmoothStep(0.,.064,Time)*(1.-FMath::SmoothStep(.078,.175,Time)));
    if (RainHood.IsValid())
    {
        // Custom primitive channels drive the eyelids, eyes, brows and lower face.
        const double Alarm=bThreat ? Ramp(5.10,5.23) : Ramp(1.22,1.76);
        const double Effort=bThreat ? Strike : Guard;
        const double Alert=1.-Fall;
        const double Brow=(Alarm*.85-Effort*.76+.035*Breath)*Alert;
        const double Jaw=(.035+.028*Breath+.52*Alarm+.29*Effort)*Alert+.12*Fall;
        const double Focus=bThreat ? Ramp(2.3,3.)*(1.-Ramp(4.1,4.68)) : Glance;
        const double EyeX=FMath::Clamp(.006*Gaze.Yaw-.23*Focus+.034*FMath::Sin(Clock*2.1),-.27,.27);
        const double EyeZ=FMath::Clamp(.006*Gaze.Pitch+.05*Alarm-.06*Weight,-.16,.16);
        Parts[1]->SetCustomPrimitiveDataVector4(0,FVector4(Close,EyeX*Alert,EyeZ*Alert,Brow));
        Parts[1]->SetCustomPrimitiveDataFloat(4,float(Jaw));
    }
    Parts[12]->SetVisibility(!RainHood.IsValid() && Close>.025);
    Parts[12]->SetWorldTransform(FTransform(Head,Pivot+Head.RotateVector(FVector(0,0,17.62)),FVector(1,1,.02+.98*Close)));
    for (int32 I=0;I<2;++I)
    {
        const int32 Base=2+I*5;
        const double S=I ? -SideA : SideA;
        const double P=FMath::Fmod(Phase+.5*I,1.);
        const double Swing=FMath::Max(0.,(P-.5)*2.);
        const double Step=Weight*(P<.5 ? 38.5-154.*P : -38.5+77.*FMath::SmoothStep(0.,1.,Swing));
        const double Up=Weight*FMath::Sin(Swing*UE_DOUBLE_PI);
        const FVector Hip=Pelvis+Facing.RotateVector(FVector(0,11.*S,0));
        const FVector Boot=FMath::Lerp(FVector(Root.X,Root.Y,10.55+Up*13.)+
            Facing.RotateVector(FVector(Step,12.*S,0)),Hip+Facing.RotateVector(FVector(76.-5.*I,S*9.,-6.)),Fall);
        const FVector Axis=(Boot-Hip).GetSafeNormal();
        const FVector Right=Facing.GetRightVector();
        const FVector Bend=FVector::CrossProduct(Axis,Right).GetSafeNormal();
        const double D=FMath::Clamp((Boot-Hip).Size(),10.,82.15);
        const double A=(44.8*44.8-37.4*37.4+D*D)/(2.*D);
        const FVector Knee=Hip+Axis*A+Bend*FMath::Sqrt(FMath::Max(0.,44.8*44.8-A*A));
        auto Bone=[&](int32 Index,FVector Start,FVector End,double Length)
        {
            Parts[Index]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZY(Start-End,Right).ToQuat(),
                Start,FVector(1,1,(End-Start).Size()/Length)));
        };
        Bone(Base+2,Hip,Knee,44.8);
        Bone(Base+3,Knee,Boot,37.4);
        Place(Base+4,Boot,FRotator(-12.*Up*FMath::Cos(Swing*UE_DOUBLE_PI)+74.*Fall,Yaw+5.*S,0).Quaternion());
        const FVector Shoulder=Pelvis+Body.RotateVector(FVector(0,19.4*S,49.4));
        const double Reach=I ? Strike*82.+30.*Guard : 12.*Guard-18.*Strike;
        const FQuat Arm=Body*FRotator(-Step*.57-7.+Reach,-S*15.*Strike,S*(3.-Fall*24.-(bThreat && I ? 12.*(1.-Strike)*(1.-Guard)*(1.-Fall) : 0.))).Quaternion();
        Place(Base,Shoulder,Arm);
        const FVector Elbow=Shoulder+Arm.RotateVector(FVector(0,4.9*S,-25.1));
        Place(Base+1,Elbow,Arm*FRotator(18.+Guard*39.+Fall*19.,-S*16.*Guard,0).Quaternion());
    }
}
