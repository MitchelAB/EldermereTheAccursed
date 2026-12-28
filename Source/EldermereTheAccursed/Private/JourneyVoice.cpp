#include "DemoJourney.h"
#include "Grounds.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"

void UDemoJourney::StopVoice()
{
    if(Narrator.IsValid())Narrator->Stop();
    Narrator.Reset();
    VoiceIndex=-1;
}

void UDemoJourney::PauseVoice(bool Pause)
{
    if(Narrator.IsValid())Narrator->SetPaused(Pause);
}

FString UDemoJourney::DawnCaption(float T)
{
    const int Index=FMath::Clamp(int(T/7.f),0,2);
    if(Index!=VoiceIndex)
    {
        StopVoice();
        VoiceIndex=Index;
        auto* Wave=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/WarlockStory/Campaign/Opening/A_DawnVoice%d"),Index));
        if(!Wave){UE_LOG(LogTemp,Error,TEXT("Missing Hearth voice %d"),Index);}
        else if(W->GetWorld()->AllowAudioPlayback())
        {
            auto* Audio=UGameplayStatics::CreateSound2D(W,Wave,.72f);
            if(Audio)
            {
                Audio->bIsUISound=false;
                Audio->Play(FMath::Max(0.f,T-7*Index));
                Narrator=Audio;
                UE_LOG(LogTemp,Display,TEXT("JOURNEY Hearth cue %d duration %.2f active %d"),Index,Wave->Duration,Audio->IsPlaying());
            }
        }
    }
    if(Index==0)return T<3.6f?TEXT("Fifteen years ago, in Everlight, the Black Dawn began."):TEXT("In a single night, the first Accursed appeared.");
    if(Index==1)return T<9.f?TEXT("Morning came."):TEXT("Above the rooftops rose a black sun.");
    return T<16.4f?TEXT("Then sunlight returned."):TEXT("In its light lay the ruins of Caelrath.");
}
