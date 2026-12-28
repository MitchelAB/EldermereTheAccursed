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
    if(Breath.IsValid())Breath->FadeOut(.095f,0);
    SoundIndex=0;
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
        if(Breath.IsValid())Breath->SetVolumeMultiplier(FlowReversed?.29f:.44f);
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
    if(Breath.IsValid())Breath->SetVolumeMultiplier(.33f+.11f*FMath::Clamp(DrainPulse,0.f,1.f));
    const bool Record=IsCheck() && State.Stage==EJourney::Stag && FParse::Param(FCommandLine::Get(),TEXT("Cine023"));
    if(Record?SoundIndex>Rate*(DrainElapsed+.08f):Wave->GetAvailableAudioByteCount()>Rate/7)return;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(Rate/10);
    // Continuous, overlapping low-pass streams. Retain filter history across queued buffers.
    if(!SoundIndex)Rush=Eddy=LiquidPool=Throat=0;
    FRandomStream Noise(71+SoundIndex);
    const double Period=FMath::Max(.12f,C->Library[Starter::Drain].Duration);
    for(int16& Sample:Samples)
    {
        const double T=double(SoundIndex++)/Rate;
        const double Phase=FMath::Fmod(T/Period,1.);
        double Beat=FMath::Exp(-64*FMath::Square(Phase-.79));
        float Source=Noise.FRandRange(-1.f,1.f);
        Rush+=(.098f+.035f*sin(7.3*T))*(Source-Rush);
        Eddy+=.054f*(Rush-Eddy);
        LiquidPool+=.016f*(Eddy-LiquidPool);
        Throat+=.018f*(LiquidPool-Throat);
        const double Gulp=sin(2*PI*52*T+2.8*sin(4.2*T)+.7*sin(17*T));
        // Two differently sized pockets of air breaking in the flow.
        auto Bubble=[T](double Every,double Pitch)
        {
            double A=FMath::Fmod(T,Every);
            return sin(2*PI*Pitch*(A+2.7*A*A))*FMath::Min(1.,A*160)*exp(-35*A);
        };
        double Water=.067*Bubble(.217,123)+.036*Bubble(.137,191);
        const double Waveform=Water+(Eddy-LiquidPool)*(.64+.51*Beat+.14*sin(5*T))+
            Throat*(1.3+.31*sin(9*T))+.053*Gulp*(.38+Beat)+.17*(Rush-Eddy);
        Sample=int16(29800*FMath::Clamp(Waveform,-.98,.98)*FMath::Min(1.,T*16));
    }
    Wave->QueueAudio(reinterpret_cast<uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    if(Record)
    {
        FString Dir;
        if(FParse::Value(FCommandLine::Get(),TEXT("ReviewDir="),Dir))
        {
            const FString File=Dir/TEXT("DrainSource.pcm");
            FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*2),
                *File,&IFileManager::Get(),FILEWRITE_Append);
        }
    }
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
