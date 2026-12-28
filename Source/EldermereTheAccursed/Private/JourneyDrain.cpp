#include "DemoJourney.h"
#include "Grounds.h"
#include "TrialRange.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWaveProcedural.h"

bool UDemoJourney::DrainEligible(AActor* Target) const
{
    if(!Target || !W->HasAuthority() || !Crimson() || !CanUse(Starter::Drain) || C->Life<=0 ||
       StoryLocked() || FailedSave || Dead || Pack || Journal || W->IsRolling() ||
       Target->GetWorld()!=W->GetWorld() || Target->ActorHasTag(TEXT("Protected")))return false;
    if(auto* PC=Cast<AGroundsPC>(W->GetController());PC && (PC->bMenu || PC->bBook || PC->IsPaused()))return false;
    if(Target==Sigil.Get())return State.Stage==EJourney::Seal && Target->ActorHasTag(TEXT("LivingSeal")) &&
        W->GetActorLocation().X< -1600;
    auto* Unit=Cast<APracticeUnit>(Target);
    return Unit && R->Units.Contains(Unit) && Unit->Life>0 && !Unit->Load && !Unit->bDummy &&
        Unit->ActorHasTag(TEXT("Enemy")) && !Unit->ActorHasTag(TEXT("Remains"));
}

void UDemoJourney::BeginDrain(FMark Mark)
{
    DrainTarget=Mark.Object;
    DrainElapsed=DrainSinceTick=DrainPulse=RecoveredHP=RecoveredMP=FeedbackUntil=0;
    FlowReversed=false;
    SoundIndex=0;
    DrainSound();
}
void UDemoJourney::EndDrain()
{
    if(Breath.IsValid())Breath->FadeOut(.14f,0);
    Breath.Reset();Hum.Reset();
    DrainTarget.Reset();
    DrainElapsed=DrainSinceTick=0;
    FlowReversed=false;
}
void UDemoJourney::SustainDrain(FMark Mark,float Dt)
{
    if(Mark.Object!=DrainTarget || !DrainEligible(Mark.Object.Get())){C->Interrupt();return;}
    DrainSound();
    DrainElapsed+=Dt;
    DrainSinceTick+=Dt;
    const FArt& Spell=C->Library[Starter::Drain];
    if(DrainTarget.Get()==Sigil.Get())
    {
        // Puzzle progress exists only for one continuous hold and gives no contact rewards.
        if(DrainSinceTick>=Spell.Duration){DrainPulse=1;DrainSinceTick=0;}
        if(DrainElapsed>=DrainSealSeconds)
        {
            OnSeal(DrainTarget.Get());
            C->Interrupt();
        }
        return;
    }
    auto* Unit=CastChecked<APracticeUnit>(DrainTarget.Get());
    while(DrainSinceTick>=Spell.Duration && Unit->Life>0 && C->Life>0)
    {
        DrainSinceTick-=Spell.Duration;
        const bool High=Escaped() && C->Corruption>=R->High;
        const float Scale=High?FMath::Max(1.f,DrainSurge):1;
        const float BeforeHP=C->Life,BeforeMana=C->Mana;
        FlowReversed=High && FMath::FRand()<FMath::Clamp(ReverseChance,0.f,1.f);
        if(FlowReversed)
        {
            // Reversal is uncontrolled effect damage. The investment itself costs only mana.
            C->Life=FMath::Max(0.f,C->Life-Scale*FMath::Max(0.f,DrainHealing));
        }
        else
        {
            const float Before=Unit->Life;
            R->Strike(Starter::Drain,*Unit,Spell.Power*Scale);
            const float Loss=Before-Unit->Life;
            if(Loss<=0){C->Interrupt();return;}
            // Resolve actual damage, including partial final ticks. Never heal from overkill.
            const float Share=Loss/Spell.Power;
            const float Passive=Won()?Loss*FMath::Clamp(VitalityShare,0.f,1.f):0;
            C->Life=FMath::Min(C->MaxLife,C->Life+Share*FMath::Max(0.f,DrainHealing)+Passive);
            GrantMana(Share*FMath::Max(0.f,DrainMana));
        }
        DrainPulse=1;
        RecoveredHP=C->Life-BeforeHP;RecoveredMP=C->Mana-BeforeMana;
        FeedbackUntil=Clock+.48f;
    }
    if(Unit->Life<=0 || C->Life<=0)C->Interrupt();
}

// Original low breathing tone, wet filtered noise and a paired heartbeat.
// Keep just a short lead in the mixer. No audio allocation for mute/headless checks.
void UDemoJourney::DrainSound()
{
    if(!W->GetWorld()->AllowAudioPlayback())return;
    constexpr int Rate=24000;
    auto* Wave=Hum.Get();
    if(!Wave)
    {
        Wave=NewObject<USoundWaveProcedural>(W);
        Wave->SetSampleRate(Rate);Wave->NumChannels=1;
        Wave->Duration=INDEFINITELY_LOOPING_DURATION;
        Wave->bLooping=false;
        Hum=Wave;
    }
    if(Wave->GetAvailableAudioByteCount()>Rate/3)return;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(Rate/4);
    FRandomStream Noise(71+SoundIndex);
    float Filter=0;
    for(int16& Sample:Samples)
    {
        const double T=double(SoundIndex++)/Rate;
        const double Phase=FMath::Fmod(T/(2*C->Library[Starter::Drain].Duration),1.);
        const double Beat=FMath::Exp(-150*FMath::Square(Phase-.18))+.6*FMath::Exp(-185*FMath::Square(Phase-.49));
        Filter+=.09f*(Noise.FRandRange(-1.f,1.f)-Filter);
        const double Swell=.5+.5*FMath::Cos(2*PI*Phase);
        const double Waveform=(.09+.18*Beat)*FMath::Sin(2*PI*66*T+1.3*Swell)
            +.048*FMath::Sin(2*PI*132.5*T)+(.16+.48*Swell)*Filter+
            .034*Swell*FMath::Sin(2*PI*274*T+4*FMath::Sin(T*13));
        Sample=int16(31000*Waveform*FMath::Min(1.,T*20));
    }
    Wave->QueueAudio(reinterpret_cast<uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    if(!Breath.IsValid())
    {
        Breath=UGameplayStatics::CreateSound2D(W,Wave,.37f);
        if(Breath.IsValid()){Breath->bIsUISound=false;Breath->Play();}
    }
}

void UDemoJourney::GrowHeart(AActor* SealActor)
{
    SealActor->Tags.AddUnique(TEXT("LivingSeal"));
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Prototype/M_Cinder"));
    auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere"));
    auto Pigment=[&](FLinearColor Tint,float Glow)
    {
        auto* M=UMaterialInstanceDynamic::Create(Base,SealActor);
        M->SetVectorParameterValue(TEXT("Tint"),Tint);
        M->SetScalarParameterValue(TEXT("Glow"),Glow);
        return M;
    };
    auto* Root=Pigment({.3f,.008f,.018f},.92f);
    auto* Ruby=Pigment({1.f,.015f,.038f},LessFlash?1.1f:2.4f);
    auto* Gold=Pigment({1,.52f,.17f},1.2f);
    CastChecked<AStaticMeshActor>(SealActor)->GetStaticMeshComponent()->SetMaterial(0,Root);
    auto Shoot=[&](FVector A,FVector B,double Radius,UMaterialInterface* M)
    {
        auto* Part=NewObject<UStaticMeshComponent>(SealActor);
        Part->SetupAttachment(SealActor->GetRootComponent());
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);Part->SetCastShadow(false);
        Part->SetStaticMesh(Sphere);Part->SetMaterial(0,M);
        Part->SetRelativeLocationAndRotation((A+B)*.5,(B-A).Rotation());
        Part->SetRelativeScale3D(FVector((A-B).Size()*.012,Radius*.02,Radius*.02));
        Part->RegisterComponent();
        return Part;
    };
    Heart=Shoot({-30,0,-29},{-30,0,32},19,Ruby);
    for(int I=0;I<9;++I)
    {
        const double T=I*2*PI/9;
        FVector Last(-39,0,0);
        for(int K=1;K<=6;++K)
        {
            const double A=T+.33*FMath::Sin(T+K*.92);
            FVector P(-38+K*4,K*13*FMath::Cos(A),K*15*FMath::Sin(A));
            Shoot(Last,P,7-K*.94,Root);
            if(K<=4)Shoot(Last-FVector(5,0,0),P-FVector(5,0,0),1.25,I%3==0?Gold:Ruby);
            Last=P;
        }
    }
}
void UDemoJourney::PulseHeart()
{
    if(!Heart.IsValid())return;
    const float Beat=LessFlash?0:.08f*FMath::Sin(Clock*8);
    const float Shrink=FMath::Clamp(DrainElapsed/FMath::Max(.1f,DrainSealSeconds),0.f,1.f);
    Heart->SetRelativeScale3D(FVector(.73,.38,.38)*(1+Beat-.76*Shrink));
}
