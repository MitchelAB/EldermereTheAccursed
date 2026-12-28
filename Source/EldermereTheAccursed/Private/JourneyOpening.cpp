#include "DemoJourney.h"
#include "BurialDress.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "LevelSequence.h"
#include "HAL/IConsoleManager.h"
#include "LevelSequencePlayer.h"
#include "MovieScene.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/CharacterMovementComponent.h"

using EJ=EJourney;
FVector UDemoJourney::Floor(FVector P) const
{
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(DemoFloor),false,W);
    if(W->GetWorld()->LineTraceSingleByObjectType(Hit,{P.X,P.Y,2100},{P.X,P.Y,-1450},FCollisionObjectQueryParams(ECC_WorldStatic),Q))
        return Hit.ImpactPoint;
    return P;
}
void UDemoJourney::Enter(ATrialRange& Range)
{
    R=&Range; W=R->Hero; C=R->C;
    // Limit TSR's history buffer to the display grid, without changing scene or output resolution.
    // Only the standalone story uses this budget. Leave editor sessions and explicit overrides alone.
    if(!GIsEditor && FApp::CanEverRender() && !FParse::Param(FCommandLine::Get(),TEXT("FullHistory")))
    {
        if(auto* History=IConsoleManager::Get().FindConsoleVariable(TEXT("r.TSR.History.ScreenPercentage")))
        {
            if(History->GetFloat()>100.f)History->Set(100.f,ECVF_SetByGameSetting);
            UE_LOG(LogTemp,Display,TEXT("JOURNEY TSR history %.0f%%"),History->GetFloat());
        }
    }
    Travelling=Dead=Pack=FailedSave=false;
    Bundle.Reset(); FriendNPC.Reset(); Robber.Reset(); Rubble.Reset();Sequence.Reset();
    SeenWhisper=SeenHall=SeenRoad=false;ExitDoor.Reset();
    Gate.Reset();Sigil.Reset();Boss.Reset();
    Windup=Heat=Rest=0;
    Age=SceneEnd=SceneTime=Busy=CastLock=Clock=0;
    Line.Empty();Gains.Reset();Trail.Reset();
    C->Slots.Init(-1,4);C->Available.Reset();C->Profile=TEXT("The Unbound Void");
    C->Affinity=[this](int Id){return CanUse(Id);};
    C->Restore();C->Regen=0;
    C->Life=State.HP;C->Mana=State.MP;C->Corruption=State.Taint;
    R->Cloth=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/People02/M_Costume")),R);
    BurialDress::Fit(W->GetMesh(),TEXT("Farmer"),R->Cloth);
    RefreshAccess();
    Place();
    RoadDressing();
    if(State.Stage==EJ::Request || State.Stage==EJ::Escort)Sack();
    if(State.Stage==EJ::Dawn)Scene(EJ::Dawn,14);
    Actors();
    Encounter();
    UE_LOG(LogTemp,Display,TEXT("JOURNEY entered %s stage %d"),*W->GetWorld()->GetMapName(),int(State.Stage));
}
void UDemoJourney::Place()
{
    FVector P=State.Stage==EJ::Create?FVector(-500,-412,0):State.Position;
    W->StopRoute();
    W->SetActorLocation(Floor(P)+FVector(0,0,93),false,nullptr,ETeleportType::TeleportPhysics);
    W->Arm=W->DesiredArm=State.Stage==EJ::Create?860:1540;
    if(State.Stage==EJ::Create)W->GetMesh()->SetRelativeRotation(FRotator(0,W->Angle.Yaw+90,0));
    static const FLinearColor Dyes[]={{.22f,.105f,.045f},{.12f,.21f,.16f},{.24f,.065f,.06f}};
    R->Cloth->SetVectorParameterValue(TEXT("Tint"),Dyes[State.Cloth]);
}
void UDemoJourney::Actors()
{
    auto Person=[&](FVector P,const TCHAR* Role)
    {
        auto* A=W->GetWorld()->SpawnActor<ASkeletalMeshActor>(Floor(P),FRotator::ZeroRotator);
        auto* Mesh=A->GetSkeletalMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetSkeletalMesh(W->GetMesh()->GetSkeletalMeshAsset());
        BurialDress::Fit(Mesh,Role);
        Mesh->PlayAnimation(W->Idle,true);
        return A;
    };
    if(State.Stage==EJ::Farm || State.Stage==EJ::Request || State.Stage==EJ::Escort || Escaped())
    {
        FVector P=Escaped()?FVector(865,367,0):FVector(39,-286,0);
        if(State.Stage==EJ::Escort)P=W->GetActorLocation()+FVector(-75,0,0);
        FriendNPC=Person(P,Escaped()?TEXT("Resident"):TEXT("Traveller"));
    }
    if(State.Stage==EJ::Ambush)Robber=Person(W->GetActorLocation()+FVector(120,85,0),TEXT("Robber"));
}
bool UDemoJourney::StoryLocked() const
{
    return Travelling || State.Stage==EJ::Create || State.Stage==EJ::Dawn || State.Stage==EJ::Ambush || State.Stage==EJ::Fall;
}
void UDemoJourney::Scene(EJourney Stage,float Duration)
{
    W->StopRoute();C->Interrupt();Pack=false;
    if(auto* PC=Cast<AGroundsPC>(W->GetController())){PC->bBook=false;PC->Binding=-1;}
    if(Stage==EJ::Dawn)W->GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
    State.Stage=Stage;SceneTime=0;SceneEnd=Duration;
    W->DesiredArm=Stage==EJ::Dawn?2050:1040;
    Anchor=W->GetActorLocation();
    // A transient Level Sequence supplies the playback clock. No camera cuts.
    auto* Seq=NewObject<ULevelSequence>(W->GetWorld());
    Seq->Initialize();
    auto* Movie=Seq->GetMovieScene();
    Movie->SetPlaybackRange(0,FMath::RoundToInt(Duration*Movie->GetTickResolution().AsDecimal()),false);
    ALevelSequenceActor* Actor=nullptr;
    Sequence=ULevelSequencePlayer::CreateLevelSequencePlayer(W,Seq,FMovieSceneSequencePlaybackSettings{},Actor);
    if(Sequence.IsValid())Sequence->Play();
    else UE_LOG(LogTemp,Warning,TEXT("JOURNEY sequence unavailable, using world clock"));
    if(Stage==EJ::Ambush)Actors();
    if(Stage==EJ::Fall)
    {
        for(int I=0;I<8;++I)
        {
            auto* Rock=W->GetWorld()->SpawnActor<AStaticMeshActor>();
            auto* M=Rock->GetStaticMeshComponent();
            M->SetMobility(EComponentMobility::Movable); M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Road02/SM_RoadStone%d"),I%3)));
            if(M->GetStaticMesh())Rock->SetActorScale3D(FVector(65./M->GetStaticMesh()->GetBounds().BoxExtent.GetMax()));
            Rubble.Add(Rock);
        }
    }
}
void UDemoJourney::Opening(float Dt)
{
    if(FailedSave)return;
    if(State.Stage==EJ::Escort && FriendNPC.IsValid())
    {
        auto* Friend=FriendNPC.Get();
        FVector P=Friend->GetActorLocation();
        // Replay the travelled path rather than cutting across buildings at corners.
        const FVector Hero=W->GetActorLocation();
        if(Trail.IsEmpty() || FVector::DistSquared2D(Trail.Last(),Hero)>40*40)Trail.Add(Hero);
        while(Trail.Num()>1 && FVector::DistSquared2D(Trail[0],P)<24*24)
            Trail.RemoveAt(0,1,EAllowShrinking::No);
        const bool CatchUp=Trail.Num()>3;
        auto D=(CatchUp?Trail[0]:Hero)-P;
        auto* M=Friend->GetSkeletalMeshComponent();
        const bool Moving=CatchUp || D.Size2D()>108;
        auto* Anim=Moving?W->Jog.Get():W->Idle.Get();
        if(M->AnimationData.AnimToPlay!=Anim)M->PlayAnimation(Anim,true);
        if(Moving)
        {
            // Limit catch-up motion to preserve a short gap behind the player.
            Friend->SetActorLocationAndRotation(Floor(P+D.GetSafeNormal2D()*FMath::Min(D.Size2D()-(CatchUp?0.:100.),Dt*535.)),FRotator(0,D.Rotation().Yaw+90,0));
        }
        if(FVector::Dist2D(W->GetActorLocation(),Objective())<125 && !CatchUp && D.Size2D()<160 && !W->IsRolling())Scene(EJ::Ambush,10);
        return;
    }
    if(State.Stage==EJ::Flight && FVector::Dist2D(W->GetActorLocation(),Objective())<158 && !W->IsRolling())Scene(EJ::Fall,3);
    if(SceneEnd<=0)return;
    float Last=SceneTime;
    SceneTime=Sequence.IsValid() && Sequence->IsPlaying()?float(Sequence->GetCurrentTime().AsSeconds()):SceneTime+Dt;
    const float T=SceneTime;
    if(State.Stage==EJ::Dawn)
    {
        Line=T<3.6f?TEXT("Fifteen years ago the Black Dawn began in Everlight."):
            T<7.5f?TEXT("In a single night Caelrath fell. The first Accursed walked among us."):
            T<10.5f?TEXT("At sunrise, for a moment, the sun was black."):
            TEXT("Then ordinary daylight lit every broken wall and empty street.");
        if(T>=SceneEnd && Save(EJ::Farm)){Actors();W->DesiredArm=1500;}
    }
    else if(State.Stage==EJ::Ambush && Robber.IsValid() && FriendNPC.IsValid())
    {
        Line=T<2?TEXT("Stranger    /    Drop the grain."):T<4?TEXT("Neighbour    /    Get behind me!"):
             T<5.8f?TEXT("Stranger    /    Your turn."):T<7.3f?TEXT("Farmer    /    Stay away!"):TEXT("Farmer    /    No... wake up. Please. What did I do?");
        auto* A=Robber.Get();auto* B=FriendNPC.Get();
        const auto Victim=T<3.3f?B->GetActorLocation():Anchor;
        const auto D=(Victim-A->GetActorLocation()).GetSafeNormal2D();
        if(T<5.8f)
        {
            if(FVector::Dist2D(Victim,A->GetActorLocation())>68)A->SetActorLocation(Floor(A->GetActorLocation()+D*Dt*205));
            const float Strike=FMath::Max(0.f,1-FMath::Abs(T-2.f)*3.f);
            const float Lunge=FMath::SmoothStep(5.25f,5.8f,T);
            A->SetActorRotation(FRotator(0,D.Rotation().Yaw+90+Strike*29,-Strike*19-Lunge*18));
        }
        if(T>=2 && Last<2 && Bundle.IsValid())
        {
            Bundle->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
            Bundle->SetActorLocationAndRotation(Floor(Anchor+FVector(-55,65,0)),FRotator(0,73,0));
        }
        if(T>2 && Last<2.65f)B->SetActorRotation(FRotator(0,70,89*FMath::SmoothStep(2.f,2.65f,T)));
        if(T>=5.8f && Last<5.8f)R->Burst(Starter::Bolt,A->GetActorLocation()+FVector(0,0,80));
        if(T>5.8f && Last<6.55f)A->SetActorRotation(FRotator(0,10,-89*FMath::SmoothStep(5.8f,6.55f,T)));
        if(T>=SceneEnd && Save(EJ::Flight))W->DesiredArm=1690;
    }
    else if(State.Stage==EJ::Fall)
    {
        Line=TEXT("Farmer    /    The stones! They're giving way!");
        for(int I=0;I<Rubble.Num();++I)if(auto* Rock=Rubble[I].Get())
        {
            FVector D=FRotator(0,I*45,0).Vector();
            const float Delay=FMath::Max(0.f,T-.11f*((I*3)%8));
            Rock->SetActorLocationAndRotation(Anchor+D*(60+Delay*51)+FVector(0,0,-104+Delay*105-Delay*Delay*77),FRotator(Delay*76,I*45,Delay*35));
        }
        W->GetMesh()->SetRelativeLocation(FVector(0,0,-90-90*FMath::Square(FMath::Max(T-.5f,0.f))));
        if(T>=SceneEnd && Save(EJ::Arrival))Travel();
    }
    if(T>=SceneEnd){SceneEnd=0;Line.Empty();}
}

// Dress the shared exterior differently on either side of escape.
// These pieces have no collision or interaction. The underlying walk surfaces and village routes stay intact.
void UDemoJourney::RoadDressing()
{
    if(!R->bVale)return;
    auto Prop=[this](const TCHAR* Key,double X,double Y,float Yaw,float Scale)
    {
        auto* A=W->GetWorld()->SpawnActor<AStaticMeshActor>(Floor({X,Y,0}),FRotator(0,Yaw,0));
        auto* M=A->GetStaticMeshComponent();
        M->SetMobility(EComponentMobility::Movable);
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetCanEverAffectNavigation(false);
        M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Key));
        A->SetActorScale3D(FVector(Scale));
        A->Tags.Add(TEXT("Sight"));
        return A;
    };
    if(Escaped())
    {
        Prop(TEXT("/Game/Road02/SM_Awning"),636,557,-14,.88f);
        Prop(TEXT("/Game/Road02/SM_Awning"),1100,210,134,.73f);
        Prop(TEXT("/Game/Crypt02/SM_Lantern"),659,435,0,.91f);
        Prop(TEXT("/Game/Crypt02/SM_Lantern"),1151,329,0,.91f);
        Prop(TEXT("/Game/Road02/SM_Harvest"),431,465,110,.65f);
        Prop(TEXT("/Game/Road02/SM_Harvest"),1510,-211,7,.84f);
    }
    else
    {
        Prop(TEXT("/Game/Road02/SM_Harvest"),-849,-805,164,.86f);
        Prop(TEXT("/Game/Road02/SM_Harvest"),-986,-741,23,.63f);
        Prop(TEXT("/Game/Road02/SM_Harvest"),-120,-334,132,.75f);
    }
}

void UDemoJourney::Sack()
{
    if(Bundle.IsValid())return;
    auto* Bag=W->GetWorld()->SpawnActor<AStaticMeshActor>();
    auto* M=Bag->GetStaticMeshComponent();
    M->SetMobility(EComponentMobility::Movable);
    M->SetCanEverAffectNavigation(false);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Road02/SM_Grist")));
    Bag->AttachToComponent(W->GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,TEXT("spine_05"));
    // Author the sack in character space, then let the spine carry it.
    Bag->SetActorTransform(FTransform(FRotator(0,0,10),FVector(0,-31,100),FVector(.84))*W->GetMesh()->GetComponentTransform());
    Bundle=Bag;
}
