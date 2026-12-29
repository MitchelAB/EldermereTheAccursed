#include "DemoJourney.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "Animation/SkeletalMeshActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Misc/Base64.h"

namespace
{
using Stage=EJourney;
int CellId(const UDemoJourney& J,int X,int Y)
{
    if(X< -128 || X>=128 || Y< -80 || Y>=80)
    {
        if(!J.Escaped() || X< -840 || X>=840 || Y< -840 || Y>=840)return -1;
        return UDemoJourney::MapBytes*8+(X+840)*1680+Y+840;
    }
    const int Sheet=J.Escaped()?2:J.R->bVale?0:1;
    return Sheet*256*160+(X+128)*160+Y+80;
}
}

void UDemoJourney::ResetGuide()
{
    Atlas=Dragging=false;InkRuns.Reset();
    Journal=HasGuide=AtCorner=AwaitFriend=false;
    SurveyDelay=PathDelay=0;
    Terrain.Reset();GuidePath.Reset();
    Guided=Stage::Create;
    if(State.Explored.IsEmpty() || !FBase64::Decode(State.Explored,Survey) ||
        (Survey.Num()!=MapBytes && Survey.Num()!=WideBytes))Survey.Init(0,MapBytes);
    if(Escaped() && Survey.Num()==MapBytes)Survey.SetNumZeroed(WideBytes);
    UpdateGuide(0);
}
bool UDemoJourney::Known(int X,int Y) const
{
    const int Id=CellId(*this,X,Y);
    return Id>=0 && Survey.IsValidIndex(Id/8) && (Survey[Id/8] & (1<<(Id%8)));
}
bool UDemoJourney::CanChart(FVector Spot) const
{
    if(R->bVale)return true;
    const FVector Here=W->GetActorLocation();
    if(!Won() && Spot.X>3550)return false;
    if(State.Stage<=Stage::Seal && Spot.X> -1620)return false;
    // Do not draw a side room from the central aisle, even if within sight radius.
    if(Spot.X> -3200 && Spot.Y< -1340 && Here.Y> -1150)return false;
    if(Spot.X> -5450 && Spot.Y>1370 && Here.Y<1150)return false;
    return true;
}
void UDemoJourney::Chart()
{
    auto* Nav=UNavigationSystemV1::GetCurrent(W->GetWorld());
    if(!Nav || Survey.Num()!=(Escaped()?WideBytes:MapBytes))return;
    if(Terrain.Num()>6000)Terrain.Reset();
    const auto Here=W->GetCharacterMovement()->GetActorFeetLocation();
    const int North=FMath::RoundToInt(Here.X/Cell), East=FMath::RoundToInt(Here.Y/Cell);
    // Flood only connected walkable cells. Each static navigation sample is cached per map.
    constexpr int Radius=12,Side=Radius*2+1;
    bool Seen[Side*Side]={};
    TArray<FIntPoint,TInlineAllocator<Side*Side>> Queue;
    Queue.Emplace(0,0);
    for(int I=0;I<Queue.Num();++I)
    {
        const FIntPoint Offset=Queue[I];
        const int X=North+Offset.X,Y=East+Offset.Y, Id=CellId(*this,X,Y);
        FVector Site(X*Cell,Y*Cell,Here.Z);
        if(Id<0 || !CanChart(Site))continue;
        if(!Known(X,Y))
        {
            if(!Terrain.Contains(Id))
            {
                FNavLocation FloorPoint;
                Terrain.Add(Id,Nav->ProjectPointToNavigation(Site,FloorPoint,FVector(24,24,900))
                    && FVector::DistSquared2D(Site,FloorPoint.Location)<26*26);
            }
            if(!Terrain[Id] && I>0){if(Escaped())Terrain.Remove(Id);continue;}
            if(Terrain[Id])Survey[Id/8]|=1<<(Id%8);
        }
        for(auto Step:{FIntPoint(0,1),FIntPoint(1,0),FIntPoint(0,-1),FIntPoint(-1,0)})
        {
            auto N=Offset+Step;
            if(N.X*N.X+N.Y*N.Y>Radius*Radius)continue;
            int Index=(Radius+N.X)*Side+Radius+N.Y;
            if(!Seen[Index]){Seen[Index]=true;Queue.Add(N);}
        }
    }
}

FString UDemoJourney::Area() const
{
    const auto P=W->GetActorLocation();
    if(Escaped())
    {
        if(FMath::Abs(P.X)>3900 || FMath::Abs(P.Y)>2400)return TEXT("Valemere");
        return P.X>1450?TEXT("Valemere road"):TEXT("Ashford Crossing");
    }
    if(R->bVale)return P.Y>950?TEXT("Mill path"):TEXT("Briarhaven");
    if(P.X< -5550)return P.Y< -900?TEXT("The breach"):TEXT("Whisper chamber");
    if(P.X< -3430)return P.Y>1150?TEXT("Ossuary"):TEXT("Catacombs");
    if(P.X< -1370)return P.Y< -1150?TEXT("Hidden vault"):TEXT("Ritual hall");
    if(P.X<800)return TEXT("Funeral gallery");
    if(P.X<3550)return TEXT("The Vigil");
    return P.X<4440?TEXT("Ascent"):TEXT("Daylight");
}
FString UDemoJourney::Quest() const
{
    const auto S=State.Stage;
    if(S<=Stage::Escort)return TEXT("A Sack of Rye");
    if(S==Stage::Ambush)return TEXT("An Unexpected Threat");
    if(S<=Stage::Fall)return TEXT("Into the Unknown");
    if(S==Stage::Arrival)return TEXT("A Voice in the Dark");
    if(S<=Stage::Victory)return TEXT("Escape the Crypt");
    if(S==Stage::Settlement)return RoadTitle();
    return TEXT("A Light in the Distance");
}
FString UDemoJourney::Accomplished(EJourney S) const
{
    switch(S)
    {
    case Stage::Farm:return TEXT("Collected the rye");
    case Stage::Request:return TEXT("Met your neighbour");
    case Stage::Escort:return TEXT("Reached the mill path together");
    case Stage::Ambush:return TEXT("Survived the ambush");
    case Stage::Flight:return TEXT("Reached the old arch");
    case Stage::Fall:return TEXT("Survived the fall");
    case Stage::Arrival:return Crimson()?TEXT("Learned Sanguine Drain"):TEXT("Learned Void Bolt");
    case Stage::First:return TEXT("Defeated the first creature");
    case Stage::Seal:return Crimson()?TEXT("Drained the living seal"):TEXT("Broke the violet seal");
    case Stage::Gallery:return TEXT("Cleared the funeral gallery");
    case Stage::Threshold:return TEXT("Challenged the stag");
    case Stage::Stag:return FString::Printf(TEXT("Stag defeated   •   %s awakened"),PassiveName());
    case Stage::Victory:return TEXT("Escaped the crypt");
    case Stage::Surface:return TEXT("Spoke to the resident");
    default:return TEXT("");
    }
}
void UDemoJourney::ConfirmObjective(EJourney Previous,EJourney Next)
{
    if(Next<=Previous || Previous<Stage::Farm)return;
    Feedback=Accomplished(Previous);
    FeedbackTime=3.25f;
}
FString UDemoJourney::ActionText() const
{
    const double Distance=FVector::Dist2D(W->GetActorLocation(),Objective());
    switch(State.Stage)
    {
    case Stage::Farm:return TEXT("Collect the grain at the byre");
    case Stage::Request:return TEXT("Speak to your neighbour at the well");
    case Stage::Escort:return AwaitFriend?TEXT("Wait here for your neighbour"):TEXT("Lead your neighbour along the mill path");
    case Stage::Flight:return TEXT("Flee to the old stone arch");
    case Stage::Arrival:return Distance>145?TEXT("Follow the whisper into the next chamber"):Crimson()?TEXT("Listen to learn Sanguine Drain"):TEXT("Listen to the whisper to learn Void Bolt");
    case Stage::First:return Crimson()?TEXT("Drain the creature until it falls"):TEXT("Defeat the creature with Void Bolt");
    case Stage::Seal:
        if(Crimson())return Distance>775?TEXT("Find the beating growth in the ritual hall"):TEXT("Hold Sanguine Drain on the living seal");
        return Distance>775?TEXT("Reach the violet seal in the ritual hall"):TEXT("Aim Void Bolt at the violet seal");
    case Stage::Gallery:return TEXT("Defeat both funeral gallery guardians");
    case Stage::Threshold:return Distance>145?TEXT("Enter the Vigil beyond the gallery"):TEXT("Challenge the stag at the Vigil");
    case Stage::Stag:return Crimson()?TEXT("Dodge, then drain the recovering stag"):TEXT("Dodge the stag and strike as it recovers");
    case Stage::Victory:return WaitingRobe()?TEXT("Find the hooded robes by the ascent"):TEXT("Climb the stone steps to daylight");
    case Stage::Surface:return Distance>450?TEXT("Follow the road to the lit houses"):TEXT("Speak to the resident by the well");
    case Stage::Settlement:return RoadHint();
    default:return TEXT("");
    }
}
FString UDemoJourney::InteractText() const
{
    if(State.Stage==Stage::Settlement)return RoadPrompt();
    if(Won() && !State.Claimed)return TEXT("Claim the conduit");
    if(WaitingRobe() && !Escaped() && FVector::Dist2D(W->GetActorLocation(),Objective())<190)return TEXT("Take and wear the Accursed robes");
    const auto Here=W->GetActorLocation();
    if(!Combat() && !Escaped() && Learned())
    {
        if(!State.Cache && FVector::Dist2D(Here,FVector(-4500,2290,0))<252)return TEXT("Optional   •   Take the offering");
        if(!State.Vault && FVector::Dist2D(Here,FVector(-2400,-2100,0))<245)return TEXT("Optional   •   Examine the lid");
    }
    if(FVector::Dist2D(Here,Objective())>145)return {};
    switch(State.Stage)
    {
        case Stage::Farm:return TEXT("Lift the grain");
        case Stage::Request:case Stage::Surface:return TEXT("Speak");
        case Stage::Settlement:return TEXT("Speak again");
        case Stage::Arrival:return TEXT("Listen to the whisper");
        case Stage::Threshold:return TEXT("Face the stag");
        default:return {};
    }
}

void UDemoJourney::UpdateGuide(float Dt)
{
    const Stage S=State.Stage;
    if(StoryLocked() || Dead || FailedSave)
    {
        HasGuide=Journal=false;GuidePath.Reset();return;
    }
    const FVector Feet=W->GetCharacterMovement()->GetActorFeetLocation();
    if((SurveyDelay-=Dt)<=0){Chart();SurveyDelay=.24f;}
    FeedbackTime=FMath::Max(0.f,FeedbackTime-Dt);
    AwaitFriend=S==Stage::Escort && FVector::Dist2D(Feet,Objective())<125 && FriendNPC.IsValid() &&
        (Trail.Num()>3 || FVector::Dist2D(Feet,FriendNPC->GetActorLocation())>=160);
    if((S==Stage::Settlement && !RoadGuide()) || S==Stage::Stag || AwaitFriend)
    {
        HasGuide=false;GuidePath.Reset();Guided=S;return;
    }
    if(S==Guided && (PathDelay-=Dt)>0)return;
    PathDelay=.21f;
    auto* Nav=UNavigationSystemV1::GetCurrent(W->GetWorld());
    if(!Nav)return;
    FVector Goal=Objective();
    const bool Hunt=S==Stage::First || S==Stage::Gallery;
    if(Hunt)
    {
        // Use the chamber entrance until a live foe has a clear sight line.
        double Best=1150;
        for(auto& Unit:R->Units)if(Unit->Life>0)
        {
            const auto P=Unit->GetActorLocation();
            const double Range=FVector::Dist2D(P,Feet);
            FHitResult Hit;
            if(Range<Best && (!W->GetWorld()->LineTraceSingleByChannel(Hit,Feet+FVector(0,0,90),P,ECC_Visibility,
                FCollisionQueryParams(SCENE_QUERY_STAT(QuestSight),false,W)) || Hit.GetActor()==Unit.Get()))
            {Best=Range;Goal=P;}
        }
    }
    if(HasGuide && S==Guided && Feet.Equals(LastOrigin,32) && Goal.Equals(LastGoal,32))return;
    Guided=S;LastOrigin=Feet;LastGoal=Goal;
    GuidePath.Reset();HasGuide=false;AtCorner=false;
    FNavLocation End;
    if((S==Stage::Surface || S==Stage::Settlement) && FVector::Dist2D(Feet,Goal)>3200)
    {
        GoalPoint=NextPoint=Goal;DistanceLeft=FVector::Dist2D(Feet,Goal);
        // The goal may be beyond streamed navigation. Offer one locally reachable leg.
        for(float Reach:{2100.f,1050.f,525.f})
        {
            const auto Toward=Feet+(Goal-Feet).GetSafeNormal2D()*Reach;
            if(!Nav->ProjectPointToNavigation(Toward,End,FVector(245,245,1300)))continue;
            auto* Leg=UNavigationSystemV1::FindPathToLocationSynchronously(W,Feet,End.Location,W);
            if(Leg && !Leg->IsPartial() && Leg->PathPoints.Num()>1){GuidePath=Leg->PathPoints;break;}
        }
        HasGuide=true;PathDelay=.65f;return;
    }
    if(!Nav->ProjectPointToNavigation(Goal,End,FVector(105,105,1300)))return;
    if(FVector::Dist2D(Feet,End.Location)>80)
    {
        auto* Path=UNavigationSystemV1::FindPathToLocationSynchronously(W,Feet,End.Location,W);
        if(!Path || Path->IsPartial() || Path->PathPoints.Num()<2)return;
        GuidePath=Path->PathPoints;
    }
    else GuidePath={Feet,End.Location};
    int Corner=1;
    while(Corner<GuidePath.Num()-1 && FVector::Dist2D(Feet,GuidePath[Corner])<67)++Corner;
    DistanceLeft=0;
    for(int I=1;I<GuidePath.Num();++I)DistanceLeft+=FVector::Dist2D(GuidePath[I-1],GuidePath[I]);
    GoalPoint=End.Location;
    if(S==Stage::Seal && Sigil.IsValid())GoalPoint=Sigil->GetActorLocation();
    if((S==Stage::Request || S==Stage::Surface) && FriendNPC.IsValid())GoalPoint=FriendNPC->GetActorLocation();
    AtCorner=Corner<GuidePath.Num()-1;
    NextPoint=AtCorner?GuidePath[Corner]:GoalPoint;
    HasGuide=true;
}
