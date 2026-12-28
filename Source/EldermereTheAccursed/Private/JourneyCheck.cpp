#include "DemoJourney.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "Engine/World.h"
#include "UnrealClient.h"

bool UDemoJourney::IsCheck() const
{
#if UE_BUILD_SHIPPING
    return false;
#else
    FString CheckRoot;
    return !Done && FParse::Param(FCommandLine::Get(),TEXT("DemoCheck")) &&
        FParse::Value(FCommandLine::Get(),TEXT("UserDir="),CheckRoot) && CheckRoot.Contains(TEXT("Route-"));
#endif
}
void UDemoJourney::Fail(const FString& Why)
{
    Done=true;
    UE_LOG(LogTemp,Error,TEXT("JOURNEY FAIL %s stage %d at %s"),*Why,int(State.Stage),*W->GetActorLocation().ToString());
    FPlatformMisc::RequestExitWithStatus(false,1);
}
void UDemoJourney::Finish(const FString& What)
{
    Done=true;
    UE_LOG(LogTemp,Display,TEXT("JOURNEY PASS %s"),*What);
    FPlatformMisc::RequestExit(false);
}
void UDemoJourney::Check(float Dt)
{
    using EJ=EJourney;
    auto* PC=Cast<AGroundsPC>(W->GetController());
    if(!PC)return;
    if(Age<1.5f)return;
    if(Age>155 || FailedSave || W->GetActorLocation().Z< -1450){Fail(TEXT("timeout, fall or save"));return;}
    if(TestClock>0){TestClock-=Dt;return;}
    TestClock=.12f;
    if(!Learned() && (!C->Available.IsEmpty() || C->Start(0,{Objective(),nullptr}) || C->Equip(0,Starter::Bolt) || C->Mana!=100 || C->Corruption!=0))
    {Fail(TEXT("premature access"));return;}
    if(State.Stage==EJ::Create)
    {
        for(auto K:{EKeys::A,EKeys::S,EKeys::H,EKeys::Tab,EKeys::Right,EKeys::Left,EKeys::Enter})PC->Controls(*W,K);
        if(State.Stage!=EJ::Dawn || State.Name!=TEXT("Ash") || State.Cloth!=1 || State.Difficulty!=1)Fail(TEXT("creation"));
        return;
    }
    if(StoryLocked())return;
    if(State.Stage==EJ::Arrival)
    {
        if(R->bVale || C->Life!=FallHP || !C->Slots.IsValidIndex(0) || W->GetActorLocation().Z<40){Fail(TEXT("arrival"));return;}
        Finish(TEXT("opening and fall"));return;
    }
    if(W->Walking() || W->IsRolling())return;
    if(FVector::Dist2D(W->GetActorLocation(),Objective())>75)W->Route(Floor(Objective()));
    else if(State.Stage==EJ::Farm || State.Stage==EJ::Request)PC->Controls(*W,EKeys::E);
}
