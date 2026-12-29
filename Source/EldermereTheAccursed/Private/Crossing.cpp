#include "Crossing.h"
#include "DemoJourney.h"
#include "TrialRange.h"
#include "Grounds.h"
#include "ValeMarch.h"
#include "BurialDress.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/SkeletalMeshActor.h"
#include "Animation/AnimSequence.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

using namespace CrossingData;
FVector CrossingData::Point(int Index)
{
    const auto& Place=Places[Index];
    double X=Place.North,Y=Place.East;
    if(X==999)X=March::Spur(Y);
    if(Y==999)Y=March::Lane(X);
    return {X*100,Y*100,March::Height(X,Y)*100};
}

int UDemoJourney::NativeSpell() const {return Crimson()?Starter::Lance:Starter::Pulse;}
void UDemoJourney::Pulse()
{
    const auto P=W->GetActorLocation();
    const auto& Art=C->Library[Starter::Pulse];
    R->Burst(Starter::Bolt,P);
    for(int Wave=1;Wave<=3;++Wave)
    {
        FTimerHandle Handle;
        W->GetWorld()->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(R,
            [Range=R,P,Wave,Radius=Art.Range](){
                for(int I=0;I<4;++I)
                {
                    FVector V=FRotator(0,I*90+Wave*30,0).Vector();
                    Range->Burst(Starter::Bolt,P+V*(Radius*Wave*.30f),V,false);
                }
            }),.052f*Wave,false);
    }
    for(auto& U:R->Units)if(U->Life>0 && C->Validate(EAim::Enemy,Art.Range,{U->GetActorLocation(),U.Get()}))
        R->Strike(Starter::Pulse,*U,Art.Power);
}
bool UDemoJourney::RoadGuide() const
{
    return State.Road.Cart>=1 && State.Road.Cart<=5;
}
FVector UDemoJourney::RoadGoal() const
{
    switch(State.Road.Cart)
    {
        case 1:return Point(Fork);
        case 2:return Point(Sacks);
        case 3:return Point(Wreck);
        case 4:return Point(Wreck)+FVector(515,0,0);
        default:return {800,416,0};
    }
}
FString UDemoJourney::RoadTitle() const
{
    if(Fighting>=Camp && !RoadGuide())return TEXT("Ashford Crossing");
    return RoadGuide()?TEXT("The Missing Cart"):TEXT("Ashford Crossing");
}
FString UDemoJourney::RoadHint() const
{
    if(Fighting>=Camp && !RoadGuide())return TEXT("Optional hunt   /   Stay near the site");
    const TCHAR* Steps[]={TEXT("Talk to Elin or explore freely"),TEXT("North road   /   inspect the fork"),TEXT("Follow the trail of spilled rye"),TEXT("Search the cart by the fallen tree"),TEXT("Defeat the beasts past the cart"),TEXT("Report your findings to Elin"),TEXT("Explore the roads of Valemere")};
    return Steps[State.Road.Cart];
}
int UDemoJourney::Nearby() const
{
    if(Combat())return -1;
    int Best=-1;
    double Range=214;
    for(int I=0;I<Study;++I)
    {
        if(I>=Fork && I<=Wreck && State.Road.Cart!=1+I-Fork)continue;
        if((I==Cache && (State.Road.Finds&1)) || (I==Ruins && (State.Road.Finds&2)))continue;
        if(I>=Camp && I!=Camp+State.Road.Offered)continue;
        double Dist=FVector::Dist2D(W->GetActorLocation(),Point(I));
        if(Dist<Range){Range=Dist;Best=I;}
    }
    return Best;
}
FString UDemoJourney::RoadPrompt() const
{
    int I=Nearby();
    return I<0?FString():FString(Places[I].Verb);
}

void UDemoJourney::StartPack(int Index)
{
    if(Fighting!=-1 || Combat() || State.Stage!=EJourney::Settlement || Dead || FailedSave)return;
    if(Index==Wreck ? State.Road.Cart!=4 : (Index<Camp || Index>=Study || State.Road.Offered!=Index-Camp))return;
    const auto P=Point(Index);
    if(FVector::Dist2D(P,W->GetActorLocation())>875)return;
    // Stay on the route. Always approach from the other side of the site.
    FVector Axis=Index==Camp?FVector::RightVector:FVector::ForwardVector;
    if((W->GetActorLocation()-P).Dot(Axis)>50)Axis*=-1;
    Fighting=Index;
    for(int I=0;I<(Index==Shrine?1:2);++I)
    {
        FVector At=P+Axis*(480+I*199);
        if(Index==Camp)At.X=100*March::Spur(At.Y*.01);
        else At.Y=100*March::Lane(At.X*.01);
        if(FVector::Dist2D(W->GetActorLocation(),At)<340)At=P+Axis*(720+I*150);
        auto* Foe=R->Unit(Floor(At));
        Foe->Life=Foe->MaxLife=R->BeastLife*(.75f+.25f*State.Difficulty)*(Index==Shrine?1.28f:.8f);
        Foe->Power=R->BeastPower*(.48f+.16f*State.Difficulty);
        Foe->Recovery=.86f+I*.52f;
    }
    Notify(TEXT("Watch for the lunge. Step aside, then cast."));
}
void UDemoJourney::StopHunt()
{
    C->Interrupt();
    for(auto& U:R->Units)if(IsValid(U))U->Destroy();
    R->Units.Reset();
    Fighting=-1;
}
// Low filtered wind and close water. One world-owned voice, no authored sample dependency.
void UDemoJourney::RoadSound(const FVector& P)
{
    if(!W->GetWorld()->GetAudioDeviceRaw())return;
    constexpr int Rate=24000;
    auto* Wave=ValeWind.Get();
    if(!Wave || !ValeVoice.IsValid())
    {
        Wave=NewObject<USoundWaveProcedural>(this);
        Wave->SetSampleRate(Rate);Wave->NumChannels=1;Wave->Duration=INDEFINITELY_LOOPING_DURATION;
        ValeWind=Wave;ValeVoice=UGameplayStatics::CreateSound2D(W,Wave,.24f);
        if(!ValeVoice.IsValid())return;
        ValeVoice->bIsUISound=false;
    }
    if(Wave->GetAvailableAudioByteCount()>Rate*.64f)return;
    const float Target=FMath::Clamp(1.-FMath::Abs(P.X*.01-March::River(P.Y*.01))/21.,0.,1.);
    const float Wind=.62f+.23f*FMath::Sin(Age*.58f)+.12f*FMath::Sin(Age*1.6f);
    TArray<int16> Audio;
    Audio.SetNumUninitialized(Rate/3);
    for(auto& Sample:Audio)
    {
        float N=2.f*Gust.FRand()-1.f;
        WindLow+=.047f*(N-WindLow);WindDeep+=.012f*(WindLow-WindDeep);WindFoam+=.39f*(N-WindFoam);
        WaterLevel+=.00024f*(Target-WaterLevel);
        Sample=int16(Wind*8000.f*(WindLow-WindDeep)+WaterLevel*3200.f*(WindFoam-WindLow));
    }
    Wave->QueueAudio(reinterpret_cast<uint8*>(Audio.GetData()),Audio.Num()*sizeof(int16));
    if(!ValeVoice->IsPlaying())ValeVoice->Play();
}
void UDemoJourney::Crossing(float Dt)
{
    auto& T=State.Road;
    T.Remaining=FMath::Max(0.f,T.Remaining-Dt);
    if((SocialDelay-=Dt)>0 || Dead || C->Life<=0 || Travelling || FailedSave)return;
    SocialDelay=.22f;
    const auto P=W->GetActorLocation();
    RoadSound(P);
    if(Vendors.IsEmpty())
    {
        for(int I:{Inn,Shop,Smith,Shelter,Porter})
        {
            auto* A=W->GetWorld()->SpawnActor<ASkeletalMeshActor>(Floor(Point(I)),FRotator(0,90,0));
            auto* Mesh=A->GetSkeletalMeshComponent();
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetSkeletalMesh(W->GetMesh()->GetSkeletalMeshAsset());
            BurialDress::Fit(Mesh,I%2?TEXT("Traveller"):TEXT("Resident"),this);
            Mesh->PlayAnimation(W->Idle,true);Mesh->SetPlayRate(.78f+.072f*I);
            Vendors.Add(A);
        }
    }
    for(auto& Ref:Vendors)if(auto* A=Ref.Get())
    {
        const FVector V=P-A->GetActorLocation();
        if(V.Size2D()<425 && V.Size2D()>52)A->SetActorRotation(FRotator(0,V.Rotation().Yaw-90,0));
    }
    if(Talk>=0 || Pack || Journal || Atlas)return;
    if(Fighting>=0)
    {
        const bool QuestFight=Fighting==Wreck;
        if(!Combat())
        {
            StopHunt();
            if(QuestFight)
            {
                auto Before=State;
                T.Cart=5;State.XP+=25;
                CommitRoad(Before,TEXT("Road cleared   /   +25 XP   •   Return to Elin"));
            }
            else
            {
                auto Before=State;
                ++T.Wins;T.LastSite=T.Offered;T.Offered=-1;T.Remaining=Recurrence;
                State.XP+=HuntXP;State.Gold+=HuntPay;
                CommitRoad(Before,FString::Printf(TEXT("Road secured    +%d XP    +%d gold"),HuntXP,HuntPay));
            }
        }
        else if(FVector::Dist2D(P,Point(Fighting))>2700 || P.Size2D()<2300)
        {
            StopHunt();
            Notify(TEXT("You left the fight. Return to retry."));
        }
        return;
    }
    if(T.Cart==4 && FVector::Dist2D(P,Point(Wreck))<810){StartPack(Wreck);return;}
    if(T.Offered>=0 && FVector::Dist2D(P,Point(Camp+T.Offered))>3700)
    {
        T.LastSite=T.Offered;T.Offered=-1;
    }
    if(T.Offered<0 && T.Remaining<=0 && P.Size2D()>3800 && !W->IsRolling())
    {
        for(int I=0;I<3;++I)
        {
            auto Place=Point(Camp+I);
            double D=FVector::Dist2D(P,Place);
            if(D>1600 || D<315 || I==T.LastSite || (I==2 && T.Cart>=3 && T.Cart<=4))continue;
            // Stable for a character and rotation. Skipping a site never rerolls it.
            FRandomStream Roll(FCrc::StrCrc32(*State.Identity)+31*T.Serial+I);
            if(!IsCheck() && Roll.FRand()<.23f && I!=T.Serial%3)continue;
            auto Before=State;
            T.Offered=I;++T.Serial;
            CommitRoad(Before,FString::Printf(TEXT("Optional   /   %s nearby"),Places[Camp+I].Title));
            break;
        }
    }
}
