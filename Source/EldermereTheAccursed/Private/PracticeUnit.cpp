#include "TrialRange.h"
#include "Grounds.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Engine/World.h"

APracticeUnit::APracticeUnit()
{
    Hull=CreateDefaultSubobject<UCapsuleComponent>(TEXT("Pick"));
    SetRootComponent(Hull);
    Hull->InitCapsuleSize(52,90);
    Hull->SetCanEverAffectNavigation(false);
    Hull->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Hull->SetCollisionResponseToAllChannels(ECR_Ignore);
    Hull->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
}
void APracticeUnit::Dress(bool Pet,bool Dummy)
{
    Tags={TEXT("Selectable"),Pet?TEXT("Ally"):TEXT("Enemy")};
    bDummy=Dummy;
    if(!Pet && !Dummy)
    {
        FString Base=TEXT("/Game/WarlockStory/Dev/Highland/Beast/");
        Beast=NewObject<USkeletalMeshComponent>(this);
        Beast->SetupAttachment(Hull);
        Beast->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Beast->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,*(Base+TEXT("SK_TarnBeast"))));
        Beast->SetRelativeLocation({0,0,-90});
        Beast->RegisterComponent();
        for(auto Name:{TEXT("Idle"),TEXT("Run"),TEXT("Attack"),TEXT("Death")})
            Clips.Add(LoadObject<UAnimSequence>(nullptr,*(Base+TEXT("AN_TarnBeast_")+Name)));
        return;
    }
    auto Add=[&](FString Path)
    {
        auto* Part=NewObject<UStaticMeshComponent>(this);
        Part->SetupAttachment(Hull);
        Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetRelativeLocation({0,0,-90});
        Part->RegisterComponent();
        Pieces.Add(Part);
        int Bone=Part->GetMaterialIndex(TEXT("GraveBone"));
        if(Bone>=0)Part->SetMaterial(Bone,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/WarlockStory/Dev/Highland/Servant/M_WornGraveBone")));
    };
    if(Dummy){Add(TEXT("/Game/WarlockStory/Dev/ArcaneKit/SM_ArcaneArmoredTarget"));return;}
    for(auto Part:{TEXT("Torso"),TEXT("ArmA"),TEXT("ThighA"),TEXT("ShinA"),TEXT("FootA"),TEXT("ArmB"),TEXT("ThighB"),TEXT("ShinB"),TEXT("FootB")})
        Add(FString(TEXT("/Game/WarlockStory/Dev/Highland/Ossuary/SM_Walker"))+Part);
    Motion(0,0);
}
void APracticeUnit::Motion(float Dt,float Speed)
{
    if(Beast)
    {
        // The original 33-frame clip makes contact on frame twelve.
        int Next=Life<=0?3:(Tell>0 || Recovery>.545f?2:(Speed>10?1:0));
        if(Next!=Clip)
        {
            Clip=Next;
            Beast->PlayAnimation(Clips[Clip],Clip<2);
            Beast->SetPlayRate(Clip==2 && Clips[2]?Clips[2]->GetPlayLength()/(.42f*33/12):1.f);
        }
    }
    if(!Load || Pieces.Num()!=9)return;
    Phase+=Dt*Speed/32;
    double Amount=FMath::Min(1.f,Speed/190);
    double Sign=Pieces[1]->GetStaticMesh()->GetBounds().Origin.Y<0?-1:1;
    double Bounce=FMath::Abs(FMath::Sin(Phase))*3*Amount;
    Pieces[0]->SetRelativeLocation(FVector(0,0,-91+Bounce));
    for(int I=0;I<2;++I)
    {
        int J=1+4*I;
        double Side=I?-Sign:Sign;
        double A=Phase+I*PI;
        FVector Hip(0,11*Side,1+Bounce);
        FVector Foot(FMath::Sin(A)*24*Amount,13*Side,-80+FMath::Max(0.,FMath::Cos(A))*16*Amount);
        FVector D=(Foot-Hip).GetSafeNormal();
        double L=FMath::Clamp((Foot-Hip).Size(),12.,82.15);
        double Along=(44.8*44.8-37.4*37.4+L*L)/(2*L);
        FVector Knee=Hip+D*Along+FVector::VectorPlaneProject(FVector::ForwardVector,D).GetSafeNormal()*FMath::Sqrt(44.8*44.8-Along*Along);
        auto Bone=[&](int K,FVector From,FVector To,double Len)
        {
            Pieces[K]->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromZY(From-To,FVector::RightVector).ToQuat(),From,FVector(1,1,(From-To).Size()/Len)));
        };
        Bone(J+1,Hip,Knee,44.8);
        Bone(J+2,Knee,Foot,37.4);
        Pieces[J+3]->SetRelativeLocation(Foot);
        const double T=Tell>0?.42-Tell:(Recovery>0?.42+1.28-Recovery:1.2);
        const double Wind=FMath::SmoothStep(0.,.23,T)*(1-FMath::SmoothStep(.23,.42,T));
        const double Swipe=FMath::SmoothStep(.22,.42,T)*(1-FMath::SmoothStep(.46,.9,T));
        const double Twist=Wind*-27+Swipe*25;
        const FRotator Chest(6*Wind-12*Swipe,Twist,0);
        Pieces[0]->SetRelativeRotation(Chest);
        const FVector Shoulder=Pieces[0]->GetRelativeLocation()+Chest.RotateVector({3,21.1*Side,141.5});
        const double Lift=I==0?Wind*120+Swipe*65:Wind*24-Swipe*28;
        Pieces[J]->SetRelativeLocationAndRotation(Shoulder,FRotator(17-28*FMath::Sin(A)*Amount+Lift,Twist+Side*(Wind*42-Swipe*32),-Side*3));
    }
}
void ATrialRange::Think(APracticeUnit& U,float Dt)
{
    U.Age+=Dt;
    if(U.Life<=0)
    {
        if(U.bDummy && U.Age>2)
        {
            U.Life=U.MaxLife;
            U.Tags.AddUnique(TEXT("Enemy"));
            U.SetActorHiddenInGame(false);
            U.SetActorEnableCollision(true);
        }
        U.Motion(Dt,0);
        return;
    }
    if(U.Decay>0)
    {
        U.Decay-=Dt;
        Strike(-2,U,6*Dt);
        if(U.Life<=0)return;
    }
    U.Disrupted=FMath::Max(0.f,U.Disrupted-Dt);
    if(U.bDummy || Freeze){U.Motion(Dt,0);return;}
    FVector P=U.GetActorLocation();
    AActor* Goal=Hero;
    bool Follow=U.Load && !U.bRebel;
    double Best=Follow?820.:FVector::Dist2D(P,Hero->GetActorLocation());
    if(!U.bRebel)
    for(auto& O:Units)
    {
        if(O->Life<=0 || O->bDummy || (!!O->Load==!!U.Load))continue;
        double Dist=FVector::Dist2D(P,O->GetActorLocation());
        if(Dist<Best){Goal=O;Best=Dist;}
    }
    Follow=Follow && Goal==Hero;
    auto Visible=[&](AActor* A)
    {
        FHitResult Barrier;
        return !GetWorld()->LineTraceSingleByObjectType(Barrier,P,A->GetActorLocation(),FCollisionObjectQueryParams(ECC_WorldStatic));
    };
    U.Recovery-=Dt;
    U.Repath-=Dt;
    FVector Delta=Goal->GetActorLocation()-P;
    double Distance=Delta.Size2D();
    float Pace=0;
    if(U.Tell>0)
    {
        U.Tell-=Dt;
        if(U.Tell<=0)
        {
            U.Recovery=1.28f;
            auto* Target=U.Victim.Get();
            if(Target && FVector::Dist(Target->GetActorLocation(),P)<214 && Visible(Target))
            {
                if(auto* Other=Cast<APracticeUnit>(Target))Strike(-1,*Other,U.Power);
                else if(!God && !Hero->IsRolling())C->Life=FMath::Max(0.f,C->Life-U.Power);
            }
        }
    }
    else if(!Follow && Distance<156 && Visible(Goal))
    {
        U.SetActorRotation(Delta.GetSafeNormal2D().Rotation());
        if(U.Recovery<=0 && U.Disrupted<=0){U.Tell=.42f;U.Victim=Goal;}
    }
    else if((Follow && Distance>172) || (!Follow && Distance<1070))
    {
        if(U.Repath<=0 || FVector::Dist2D(P,U.Step)<20)
        {
            U.Repath=.34f;
            auto* Path=UNavigationSystemV1::FindPathToLocationSynchronously(this,P-FVector(0,0,90),Goal->GetActorLocation()-FVector(0,0,90));
            U.Step=Path && !Path->IsPartial() && Path->PathPoints.Num()>1?Path->PathPoints[1]:P;
        }
        FVector Dir=(U.Step-P).GetSafeNormal2D();
        Pace=U.Load?440.f:205.f;
        if(U.Disrupted>0)Pace*=.45f;
        if(!Dir.IsNearlyZero())U.SetActorRotation(Dir.Rotation());
    }
    FVector Move=(U.Step-P).GetSafeNormal2D()*Pace+U.Pull;
    U.Pull*=FMath::Exp(-5.f*Dt);
    // Keep the hero and separate summons legible at the same melee target.
    auto Avoid=[&](FVector Centre,double Radius)
    {
        FVector Offset=P-Centre;
        if(Offset.Size2D()<Radius)
            Move+=(Offset.IsNearlyZero()?U.GetActorRightVector():Offset.GetSafeNormal2D())*((Radius-Offset.Size2D())*9.);
    };
    Avoid(Hero->GetActorLocation(),102);
    for(auto& Other:Units)if(Other.Get()!=&U && Other->Life>0)Avoid(Other->GetActorLocation(),94);
    if(!Move.IsNearlyZero())
    {
        FVector Dest=P+Move*Dt;
        FNavLocation Ground;
        auto* Nav=UNavigationSystemV1::GetCurrent(GetWorld());
        FHitResult Barrier;
        if(Nav && Nav->ProjectPointToNavigation(Dest-FVector(0,0,90),Ground,FVector(25,25,62))
            && !GetWorld()->LineTraceSingleByObjectType(Barrier,P,Dest,FCollisionObjectQueryParams(ECC_WorldStatic)))
        {
            FHitResult Hit;
            if(GetWorld()->LineTraceSingleByObjectType(Hit,Ground.Location+FVector(0,0,46),Ground.Location-FVector(0,0,76),FCollisionObjectQueryParams(ECC_WorldStatic)))
                U.SetActorLocation(Hit.ImpactPoint+FVector(0,0,90));
        }
    }
    U.Motion(Dt,Pace);
}
