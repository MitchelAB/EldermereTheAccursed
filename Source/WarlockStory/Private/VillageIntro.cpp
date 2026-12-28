#include "WarlockStoryCampaignSetup.h"
#include "VillageRoute.h"
#include "VillageCollapse.h"
#include "VillagePerformance.h"
#include "WarlockStoryPlayerState.h"
#include "WarlockStoryAncientEntity.h"
#include "WarlockStoryAudioOptions.h"
#include "WarlockStoryInputBindings.h"
#include "WarlockStoryNiagaraFx.h"
#include "TarnHands.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "LevelSequence.h"
#include "LevelSequencePlayer.h"
#include "LevelSequenceActor.h"

namespace VillageIntro
{
    const FName Accepted(TEXT("Intro.HelpAccepted"));
    const FName Manifested(TEXT("Intro.Manifested"));
    AActor* Tagged(UObject* Context,FName Tag)
    {
        TArray<AActor*> Found;
        UGameplayStatics::GetAllActorsWithTag(Context,Tag,Found);
        return Found.Num()==1 ? Found[0] : nullptr;
    }
}

bool AWarlockStoryCampaignController::IntroCheckpoint(FName Gate)
{
    auto* State=GetPlayerState<AWarlockStoryPlayerState>();
    if (!State || !CanManageCampaign()) return false;
    if (State->HasStoryGate(Gate)) return true;
    State->SetStoryGate(Gate,true);
    if (SaveCampaign()) return true;
    State->SetStoryGate(Gate,false);
    UE_LOG(LogTemp,Error,TEXT("Could not checkpoint %s"),*Gate.ToString());
    return false;
}

void AWarlockStoryCampaignController::AcceptHelp()
{
    if (VillageStage==EIntro::Work && Worktable.IsValid() && GetPawn() && GetPawn()->GetDistanceTo(Worktable.Get())<265.f)
    {
        if (IntroCheckpoint(TEXT("Intro.DayWork")))
        {
            TarnHands::CastGesture(*GetPawn());
            VillageStage=EIntro::Meet;
        }
        return;
    }
    if (VillageStage!=EIntro::Meet || !Companion.IsValid() || !GetPawn()
        || GetPawn()->GetDistanceTo(Companion.Get())>265.f) return;
    if (IntroCheckpoint(VillageIntro::Accepted)) VillageStage=EIntro::Escort;
}

FString AWarlockStoryCampaignController::VillagePrompt() const
{
    if (!GetPawn() || !Companion.IsValid()) return {};
    const int32 Metres=FMath::RoundToInt(GetPawn()->GetDistanceTo(Companion.Get())/100.f);
    if (VillageStage==EIntro::Work)
    {
        const auto Key=UWarlockStoryInputBindings::GetBoundKey(this,UWarlockStoryInputBindings::InteractMapping);
        return FString::Printf(TEXT("%s  /  %s    [%s] Pack up at the workbench on the left"),
            *VillageName().ToString(),*ProfessionName().ToString(),Key.IsValid()?*Key.GetDisplayName().ToString():TEXT("E"));
    }
    if (VillageStage==EIntro::Meet)
    {
        if (GetPawn()->GetDistanceTo(Companion.Get())>265.f)
            return FString::Printf(TEXT("%s   /   %s   -   Someone needs help ahead   %d m"),*VillageName().ToString(),*ProfessionName().ToString(),Metres);
        const auto Key=UWarlockStoryInputBindings::GetBoundKey(this,UWarlockStoryInputBindings::InteractMapping);
        return FString::Printf(TEXT("A villager asks for help beyond the settlement.   [%s] Accompany"),Key.IsValid()?*Key.GetDisplayName().ToString():TEXT("E"));
    }
    if (VillageStage==EIntro::Escort) return FString::Printf(TEXT("Follow the villager along the trail   /   %d m"),Metres);
    if (VillageStage==EIntro::Flee) return {};
    return {};
}

void AWarlockStoryCampaignController::VillageTick(float Dt)
{
    using namespace VillageIntro;
    auto* Hero=GetCharacter();
    auto* State=GetPlayerState<AWarlockStoryPlayerState>();
    if (!Hero || !State || !State->GetAncientEntity() || !CanManageCampaign()) return;
    const FVector Here=Hero->GetActorLocation();
    if (VillageStage==EIntro::Init)
    {
        if (GetWorld()->GetMapName()!=TEXT("L_Intro_")+VillageName().ToString()) return;
        Worktable=Tagged(this,TEXT("Worktable"));
        Companion=Tagged(this,TEXT("Companion"));
        Robber=Tagged(this,TEXT("Attacker"));
        Pit=Tagged(this,TEXT("FallFloor"));
        BurstLamp=Tagged(this,TEXT("BurstLamp"));
        IntroCamera=Tagged(this,TEXT("SceneCamera"));
        auto* Trigger=Tagged(this,TEXT("Ambush"));
        auto* Drop=Tagged(this,TEXT("Collapse"));
        if (!Companion.IsValid() || !Robber.IsValid() || !Pit.IsValid() || !BurstLamp.IsValid()
            || !IntroCamera.IsValid() || !Trigger || !Drop)
        {
            UE_LOG(LogTemp,Error,TEXT("Intro level is missing its actors"));
            VillageStage=EIntro::Travel;
            return;
        }
        AmbushTrigger=Trigger;
        CollapseTrigger=Drop;
        Ambush=Trigger->GetActorLocation();
        Sink=Drop->GetActorLocation();
        for (int32 I=0;I<4;++I)
        {
            auto* Node=Tagged(this,FName(*FString::Printf(TEXT("Trail%d"),I)));
            if (!Node) { VillageStage=EIntro::Travel; return; }
            Trail.Add(Node->GetActorLocation());
        }
        GuideRig=MakeShared<FVillagePerformance>();
        AttackerRig=MakeShared<FVillagePerformance>();
        GuideRig->Bind(*Companion.Get(),false);
        AttackerRig->Bind(*Robber.Get(),true);
        Robber->SetActorHiddenInGame(true);
        VillageStage=State->HasStoryGate(Accepted) ? EIntro::Escort : EIntro::Meet;
        if (VillageStage==EIntro::Meet && Worktable.IsValid() && !State->HasStoryGate(TEXT("Intro.DayWork")))
            VillageStage=EIntro::Work;
        if (State->HasStoryGate(Manifested))
        {
            Companion->SetActorHiddenInGame(true);
            Hero->TeleportTo(Ambush,FRotator::ZeroRotator);
            VillageStage=EIntro::Flee;
        }
#if !UE_BUILD_SHIPPING
        FString Stage;
        if (FParse::Param(FCommandLine::Get(),TEXT("VillageDebug")) && FParse::Value(FCommandLine::Get(),TEXT("IntroStart="),Stage))
        {
            if (Stage==TEXT("Escort")) VillageStage=EIntro::Escort;
            if (Stage==TEXT("Scene") && !State->HasStoryGate(Manifested))
            {
                Hero->TeleportTo(Ambush,FRotator::ZeroRotator);
                Companion->SetActorLocation(Trail.Last());
                TrailIndex=Trail.Num();
                VillageStage=EIntro::Escort;
            }
            if (Stage==TEXT("Flee") || Stage==TEXT("Fall"))
            {
                Hero->TeleportTo(Stage==TEXT("Fall") ? Sink : Ambush,FRotator::ZeroRotator);
                Companion->SetActorHiddenInGame(true);
                VillageStage=EIntro::Flee;
            }
        }
#endif
        return;
    }
    if (VillageStage==EIntro::Travel || !Companion.IsValid() || !Robber.IsValid()) return;
    if (GuideRig && VillageStage!=EIntro::Scene && VillageStage!=EIntro::Flee && VillageStage!=EIntro::Fall)
        GuideRig->Pose(*Companion.Get(),Dt);
    if (((VillageStage==EIntro::Work || VillageStage==EIntro::Meet) && Here.X>940.) || (VillageStage==EIntro::Escort && Here.X>Ambush.X+80.))
    {
        Hero->SetActorLocation(FVector(VillageStage!=EIntro::Escort ? 935. : Ambush.X+75.,Here.Y,Here.Z),true);
    }
    if (VillageStage==EIntro::Escort)
    {
        if (Trail.IsValidIndex(TrailIndex))
        {
            const FVector Pos=Companion->GetActorLocation();
            if (FVector::Dist2D(Pos,Here)<680 || Here.X>Pos.X)
            {
                auto Aim=Trail[TrailIndex]; Aim.Z=Pos.Z;
                const auto Step=FMath::VInterpConstantTo(Pos,Aim,Dt,290.f);
                Companion->SetActorLocationAndRotation(Step,(Aim-Pos).Rotation());
                if (FVector::Dist2D(Step,Aim)<3) ++TrailIndex;
            }
        }
        if (TrailIndex<Trail.Num() || !AmbushTrigger.IsValid() || !AmbushTrigger->GetComponentsBoundingBox(true).IsInsideOrOn(Here)) return;
        const FString Name=TEXT("LS_Robbery_")+VillageName().ToString();
        auto* Seq=LoadObject<ULevelSequence>(nullptr,*(TEXT("/Game/WarlockStory/Dev/Villages/")+Name+TEXT(".")+Name));
        ALevelSequenceActor* Actor=nullptr;
        FMovieSceneSequencePlaybackSettings Settings;
        Settings.bPauseAtEnd=true;
        RobberyPlayer=Seq ? ULevelSequencePlayer::CreateLevelSequencePlayer(GetWorld(),Seq,Settings,Actor) : nullptr;
        if (!RobberyPlayer) { UE_LOG(LogTemp,Error,TEXT("Missing robbery sequence")); return; }
        VillageStage=EIntro::Scene;
        Robber->SetActorHiddenInGame(false);
        Hero->GetCharacterMovement()->StopMovementImmediately();
        Hero->DisableInput(this);
        SetIgnoreLookInput(true);
        SetViewTargetWithBlend(IntroCamera.Get(),.35f);
        RobberyPlayer->Play();
        UE_LOG(LogTemp,Display,TEXT("Village Sequencer started %s"),*Name);
        return;
    }
    if (VillageStage==EIntro::Scene)
    {
        const double Seconds=RobberyPlayer->GetCurrentTime().AsSeconds();
        if (GuideRig) GuideRig->Pose(*Companion.Get(),Dt,Seconds);
        if (AttackerRig) AttackerRig->Pose(*Robber.Get(),Dt,Seconds);
        auto* Light=BurstLamp->FindComponentByClass<UPointLightComponent>();
        if (Seconds>=5.15 && !bBurst)
        {
            bBurst=true;
            using School=EWarlockStoryMagicSchool;
            const FName Bond=State->GetAncientEntity()->EntityId;
            const bool Void=Bond==TEXT("UnboundVoid"), King=Bond==TEXT("WitheredKing");
            const auto Power=Void?School::Void:King?School::Necromancy:School::Blood;
            const FVector Point=Robber->GetActorLocation()+FVector(0,0,123);
            WarlockStoryNiagaraFx::PlaySpellImpact(*this,Void?School::Void:School::Blood,Point,FVector::ForwardVector,185);
            if (King) WarlockStoryNiagaraFx::PlaySpellImpact(*this,School::Shadow,Point,FVector::UpVector,165);
            if (Light) Light->SetLightColor(Void?FLinearColor(.33f,.024f,1):King?FLinearColor(.65f,.003f,.016f):FLinearColor(1,.053f,.009f));
            UWarlockStoryAudioOptions::PlayCue(this,FName(*StaticEnum<School>()->GetNameStringByValue(static_cast<int64>(Power))));
            UE_LOG(LogTemp,Display,TEXT("Uncontrolled manifestation %s"),*Bond.ToString());
        }
        if (Light && bBurst)
        {
            const double Age=Seconds-5.15;
            if (State->GetAncientEntity()->EntityId==TEXT("CrimsonSovereign") && Age>.42)
                Light->SetLightColor(FLinearColor(1,.39f,.035f));
            Light->SetIntensity(float(430*FMath::Exp(-2.3*Age)*(.82+.18*FMath::Cos(Age*30))));
        }
        if (Seconds<9.88 || !bBurst) return;
        if (Light) Light->SetIntensity(0);
        RobberyPlayer->Pause();
        SetControlRotation(FRotator::ZeroRotator);
        SetViewTargetWithBlend(Hero,.36f);
        // The uncontrolled burst leads directly into the flight.
        IntroElapsed=0.f;
        IntroCheckpoint(Manifested);
        VillageStage=EIntro::Flee;
        return;
    }
    if (VillageStage==EIntro::Flee)
    {
        if (!IsLookInputIgnored()) { Hero->DisableInput(this); SetIgnoreLookInput(true); }
        IntroElapsed+=Dt;
        const FVector Goal(Sink.X,Sink.Y,Here.Z);
        Hero->GetCharacterMovement()->MaxWalkSpeed=570.f;
        Hero->AddMovementInput((Goal-Here).GetSafeNormal2D(),1.f,true);
        SetControlRotation(FRotator(-4.-10.*FMath::SmoothStep(5500.,6300.,Here.X),
            (Goal-Here).Rotation().Yaw+1.5*FMath::Sin(IntroElapsed*3.4),0));
    }
    if (VillageStage==EIntro::Flee && Here.X>=Sink.X-35 && CollapseTrigger.IsValid() && CollapseTrigger->GetComponentsBoundingBox(true).IsInsideOrOn(Here))
    {
        VillageStage=EIntro::Fall;
        IntroElapsed=0;
        Hero->GetCharacterMovement()->StopMovementImmediately();
        Collapse=MakeShared<FVillageCollapse>(*Pit.Get(),Here);
        Hero->DisableInput(this);
    }
    if (VillageStage==EIntro::Fall)
    {
        const float Before=IntroElapsed;
        IntroElapsed+=Dt;
        Collapse->Tick(IntroElapsed);
        SetControlRotation(FRotator(-14.-59.*FMath::SmoothStep(0.,.63,double(IntroElapsed)),0,0));
        if (Before<.68f && IntroElapsed>=.68f)
        {
            Pit->SetActorEnableCollision(false);
            Hero->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
        }
        if (Before<1.02f && IntroElapsed>=1.02f)
            PlayerCameraManager->StartCameraFade(0,1,.67f,FLinearColor::Black,false,true);
    }
    if (VillageStage==EIntro::Fall && IntroElapsed>1.82f)
    {
        VillageStage=EIntro::Travel;
        OpenRehearsalMap(false);
    }
}
