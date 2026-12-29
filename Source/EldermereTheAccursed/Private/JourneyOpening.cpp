#include "DemoJourney.h"
#include "ValeMarch.h"
#include "BurialDress.h"
#include "Motion02.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/PoseableMeshComponent.h"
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
namespace
{
    // Stage the contact across the normal camera, with the companion offset
    // from the second attack. All points are relative to the actual trigger.
    const FVector AttackLine(-.8,.6,0);
    const FVector Aside(-.6,-.8,0);
    FRotator MeshHeading(FVector To){return FRotator(0,To.Rotation().Yaw-90,0);}
    void Gait(ASkeletalMeshActor* Person,AWalker* Hero,double Speed)
    {
        auto* Mesh=Person->GetSkeletalMeshComponent();
        auto* Clip=Speed>12?Hero->Jog.Get():Hero->Idle.Get();
        auto* Instance=Mesh->GetSingleNodeInstance();
        if(!Instance || Instance->GetAnimationAsset()!=Clip)Mesh->PlayAnimation(Clip,true);
        Mesh->SetPlayRate(Speed>12?FMath::Clamp(float(Speed/415.),.08f,1.35f):1.f);
    }
}
FVector UDemoJourney::Floor(FVector P) const
{
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(DemoFloor),false,W);
    if(W->GetWorld()->LineTraceSingleByObjectType(Hit,{P.X,P.Y,Escaped()?4400.:2100.},{P.X,P.Y,Escaped()?-2900.:-1450.},FCollisionObjectQueryParams(ECC_WorldStatic),Q))
        return Hit.ImpactPoint;
    return P;
}
void UDemoJourney::Enter(ATrialRange& Range)
{
    Vendors.Reset();Talk=Fighting=-1;SocialDelay=NextPulse=0;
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
    RiseOnArrival=RiseOnArrival && State.Stage==EJ::Arrival && Travelling;
    Travelling=Dead=Pack=FailedSave=false;
    Bundle.Reset(); FriendNPC.Reset(); Robber.Reset(); Breach.Reset();Stand.Reset();Sequence.Reset();
    SeenWhisper=SeenHall=SeenRoad=false;ExitDoor.Reset();
    Gate.Reset();Sigil.Reset();Boss.Reset();
    Windup=Heat=Rest=0;
    Age=SceneEnd=SceneTime=Busy=CastLock=Clock=0;
    Line.Empty();Gains.Reset();Trail.Reset();
    C->Slots.Init(-1,4);C->Available.Reset();C->Profile=BondName();
    C->Affinity=[this](int Id){return CanUse(Id);};
    if(C->Library.Num()==Starter::Drain)
        C->Library.Add(FArt{TEXT("Sanguine Drain"),EAim::Vitality,ERhythm::Sustained,
            FMath::Clamp(DrainCost,.1f,C->MaxMana),0,FMath::Clamp(DrainRange,300.f,2200.f),
            FMath::Clamp(DrainInterval,.1f,1.f),FMath::Max(1.f,DrainDamage),{1,.02f,.04f}});
    if(C->Library.Num()==Starter::Pulse)
        C->Library.Add(FArt{TEXT("Void Pulse"),EAim::Self,ERhythm::Instant,20,1,470,0,41,{.48f,.12f,.74f}});
    C->Restore();C->Regen=0;
    Heart.Reset();DrainTarget.Reset();DrainPulse=DrainElapsed=FeedbackUntil=0;
    C->Life=State.HP;C->Mana=State.MP;C->Corruption=State.Taint;
    R->Cloth=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/People02/M_Costume")),R);
    BurialDress::Fit(W->GetMesh(),TEXT("Farmer"),this,R->Cloth);
    BurialDress::Mantle(W->GetMesh(),Crimson(),State.Robed);
    FString Preferred;
    GConfig->GetString(TEXT("TrialInput"),TEXT("Atlas"),Preferred,GGameUserSettingsIni);
    const TArray<FKey> Choices{EKeys::G,EKeys::V,EKeys::N,EKeys::U,EKeys::P,EKeys::L,EKeys::Y};
    for(FKey Key:Choices)if(!C->Keys.Contains(Key)){AtlasKey=Key;break;}
    for(FKey Key:Choices)if(!C->Keys.Contains(Key) && Key.ToString()==Preferred)AtlasKey=Key;
    RefreshAccess();
    Marches.Reset();
    if(Escaped()){Marches=MakeShared<FValeMarch>();Marches->Open(*this);}
    Place();
    RoadDressing();
    if(State.Stage==EJ::Request || State.Stage==EJ::Escort)Sack();
    if(State.Stage==EJ::Dawn)Scene(EJ::Dawn,21);
    Actors();
    Encounter();
    ResetGuide();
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
        BurialDress::Fit(Mesh,Role,this);
        A->SetActorRotation(MeshHeading(W->GetActorLocation()-P));
        Mesh->PlayAnimation(W->Idle,true);
        return A;
    };
    if(State.Stage==EJ::Farm || State.Stage==EJ::Request || State.Stage==EJ::Escort || Escaped())
    {
        FVector P=Escaped()?FVector(865,367,0):FVector(39,-286,0);
        if(State.Stage==EJ::Escort)P=W->GetActorLocation()+FVector(-75,0,0);
        FriendNPC=Person(P,Escaped()?TEXT("Resident"):TEXT("Traveller"));
    }
    if(State.Stage==EJ::Ambush)Robber=Person(Anchor+AttackLine*373+Aside*83,TEXT("Robber"));
}
bool UDemoJourney::StoryLocked() const
{
    return Travelling || (State.Stage==EJ::Arrival && RiseOnArrival && Age<1.45f) || State.Stage==EJ::Create || State.Stage==EJ::Dawn || State.Stage==EJ::Ambush || State.Stage==EJ::Fall;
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
    if(Stage==EJ::Ambush)
    {
        EscortStart=FriendNPC->GetActorLocation();
        Actors();
    }
    if(Stage==EJ::Fall)
    {
        W->GetCharacterMovement()->DisableMovement();
        Fracture(0);
    }
}
void UDemoJourney::Opening(float Dt)
{
    if(FailedSave)return;
    if((State.Stage==EJ::Farm || State.Stage==EJ::Request) && FriendNPC.IsValid())
    {
        const FVector Look=W->GetActorLocation()-FriendNPC->GetActorLocation();
        if(Look.Size2D()<420)FriendNPC->SetActorRotation(FMath::RInterpConstantTo(FriendNPC->GetActorRotation(),MeshHeading(Look),Dt,200));
    }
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

        const bool Moving=CatchUp || D.Size2D()>108;
        if(D.Size2D()>1)
        {
            Friend->SetActorRotation(FMath::RInterpConstantTo(Friend->GetActorRotation(),MeshHeading(D),Dt,620));
            // The actor root is the mesh, unlike Walker whose mesh has yaw -90.
            const double Facing=FVector::DotProduct(Friend->GetActorRightVector(),D.GetSafeNormal2D());
            if(Moving && Facing>.86)
            {
                const double Gap=FMath::Max(0.,D.Size2D()-(CatchUp?0.:100.));
                Friend->SetActorLocation(Floor(P+D.GetSafeNormal2D()*FMath::Min(Gap,Dt*535.)));
            }
        }
        Gait(Friend,W,FVector::Dist2D(P,Friend->GetActorLocation())/FMath::Max(.001f,Dt));
        if(FVector::Dist2D(W->GetActorLocation(),Objective())<125 && !CatchUp && D.Size2D()<160 && !W->IsRolling())Scene(EJ::Ambush,11.5f);
        return;
    }
    if(State.Stage==EJ::Flight && FVector::Dist2D(W->GetActorLocation(),Objective())<158 && !W->IsRolling())Scene(EJ::Fall,2.53f);
    if(SceneEnd<=0)return;
    float Last=SceneTime;
    SceneTime=Sequence.IsValid() && Sequence->IsPlaying()?float(Sequence->GetCurrentTime().AsSeconds()):SceneTime+Dt;
    const float T=SceneTime;
    if(State.Stage==EJ::Dawn)
    {
        Line=DawnCaption(T);
        if(T>=SceneEnd && Save(EJ::Farm)){Actors();W->DesiredArm=1500;}
    }
    else if(State.Stage==EJ::Ambush && Robber.IsValid() && FriendNPC.IsValid())
    {

        Line=T<1.57f?TEXT("Stranger    /    The sack. Put it down."):T<2.61f?TEXT("Neighbour    /    Behind me. Now!"):
            T<3.89f?TEXT(""):T<5.21f?TEXT("Stranger    /    Don't run."):T<5.83f?TEXT("Farmer    /    Wait!"):
            T<7.43f?TEXT(""):T<9.72f?TEXT("Farmer    /    Can you hear me?"):TEXT("Farmer    /    What have I done?");
        if(T>=2.59f && Last<2.59f)Foley(1);
        if(T>=5.8f && Last<5.8f)Foley(Crimson()?4:3);
        auto* A=Robber.Get();
        auto* B=FriendNPC.Get();
        auto Cue=[T](float Start,float End){return FMath::SmoothStep(Start,End,T);};
        const auto Guard=Anchor+AttackLine*84+Aside*81;
        const auto First=Guard+AttackLine*62;
        const auto Ready=Anchor+AttackLine*158;
        const auto End=Anchor+AttackLine*50-Aside*34;
        auto Move=[&](ASkeletalMeshActor* Person,FVector Target,FVector Look,bool Hold)
        {
            auto* Mesh=Person->GetSkeletalMeshComponent();
            if(Hold){Mesh->SetPlayRate(0);return;}
            const FVector From=Person->GetActorLocation();
            const FVector To=Floor(Target);
            const double Distance=FVector::Dist2D(From,To);
            const FRotator Face=MeshHeading(Distance>.01?To-From:Look);
            Person->SetActorRotation(FMath::RInterpConstantTo(Person->GetActorRotation(),Face,Dt,680));
            if(Distance>.01 && FVector::DotProduct(Person->GetActorRightVector(),(To-From).GetSafeNormal2D())>.82)
                Person->SetActorLocation(Distance<=Dt*510.?To:Floor(From+(To-From).GetSafeNormal2D()*Dt*510.));
            Gait(Person,W,FVector::Dist2D(From,Person->GetActorLocation())/FMath::Max(.001f,Dt));
        };
        // Intercept via a flank to keep the defender clear of the Farmer.
        const auto Flank=Anchor+Aside*108;
        const auto Meet=FMath::Lerp(FMath::Lerp(EscortStart,Flank,Cue(.16f,.95f)),Guard,Cue(.95f,1.62f));
        Move(B,Meet,AttackLine,T>2.59f);
        auto Advance=FMath::Lerp(Anchor+AttackLine*373+Aside*83,First,Cue(.1f,1.77f));
        Advance=FMath::Lerp(Advance,Ready,Cue(3.47f,4.49f));
        Advance=FMath::Lerp(Advance,End,Cue(5.23f,5.74f));
        Move(A,Advance,-AttackLine,T>5.8f);
        const FVector Retreat=-AttackLine*(23*Cue(2.61f,3.12f)+19*Cue(5.24f,5.77f))-Aside*12*Cue(5.25f,5.76f);
        const FVector Reach=FMath::Lerp(Retreat,AttackLine*10+Aside*68,Cue(7.08f,7.87f));
        FVector Foot=Floor(Anchor+Reach);
        W->SetActorLocation(Foot+FVector(0,0,90),true);
        const FVector Watch=FMath::Lerp((A->GetActorLocation()-Foot).GetSafeNormal2D(),(Guard-Foot).GetSafeNormal2D(),Cue(6.65f,7.18f));
        W->SetActorRotation(FMath::RInterpConstantTo(W->GetActorRotation(),Watch.Rotation(),Dt,330));
        if(T>=1.81f && Bundle.IsValid())
        {
            auto* Bag=Bundle.Get();
            if(Last<1.81f)Bag->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
            const auto Land=Floor(Anchor-AttackLine*67-Aside*31);
            const float Drop=FMath::Clamp((T-1.81f)/.46f,0.f,1.f);
            const float Bounce=Cue(2.27f,2.37f)*(1-Cue(2.37f,2.49f));
            Bag->SetActorLocationAndRotation(FMath::Lerp(Anchor-AttackLine*31,Land,Drop*Drop)+FVector(0,0,8*Bounce),FRotator(0,53+20*Drop,10-10*Drop));
        }
        if(!Crimson() && T>=5.8f && Last<5.8f)R->Burst(Starter::Bolt,A->GetActorLocation()+FVector(0,0,116));
        if(T>=SceneEnd && Save(EJ::Flight))W->DesiredArm=1690;
    }
    else if(State.Stage==EJ::Fall)
    {
        Line=TEXT("Farmer    /    The stones! They're giving way!");
        Fracture(T);
        if(Last<.34f && T>=.34f)Foley(1);
        if(Last<.94f && T>=.94f)Foley(2);
        if(T>=SceneEnd && Save(EJ::Arrival)){RiseOnArrival=true;Travel();}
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
    auto* Motion=W->FindComponentByClass<UMotion02>();
    Bag->AttachToComponent(Motion->Rig,FAttachmentTransformRules::SnapToTargetNotIncludingScale,TEXT("spine_05"));
    // Author the sack in character space, then let the spine carry it.
    Bag->SetActorTransform(FTransform(FRotator(0,0,10),FVector(0,-31,100),FVector(.84))*W->GetMesh()->GetComponentTransform());
    Bundle=Bag;
}
