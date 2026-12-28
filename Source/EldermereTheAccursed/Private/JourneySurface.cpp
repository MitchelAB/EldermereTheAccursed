#include "DemoJourney.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "Animation/SkeletalMeshActor.h"

void UDemoJourney::Surface(float Dt)
{
    if(!FriendNPC.IsValid() || !R->bVale)return;
    auto* Local=FriendNPC.Get();
    FVector To=W->GetActorLocation()-Local->GetActorLocation();
    if(To.Size2D()<455 && To.Size2D()>1 && !Local->GetActorRotation().Equals(FRotator(0,To.Rotation().Yaw+90,0),.5))
        Local->SetActorRotation(FRotator(0,To.Rotation().Yaw+90,0));
    if(State.Stage==EJourney::Surface && Age<=Dt)
        Notify(TEXT("Four slots open. Corruption now accrues. Your rune spends mana. Tab to assign."));
}
