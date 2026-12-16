#include "ZeroGameMode.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

void AZeroGameMode::Pulse(float Pitch, FVector Position, float Volume)
{
    if (Muted || Volume <= 0.f) return;
    // A short two-partial contact tone. Stop the procedural stream explicitly.
    constexpr int32 Rate = 24000;
    constexpr int32 Samples = Rate / 4;
    auto* Sound = NewObject<USoundWaveProcedural>();
    Sound->SetSampleRate(Rate);
    Sound->NumChannels = 1;
    TArray<int16> PCM;
    PCM.SetNumUninitialized(Samples);
    for (int32 I=0; I<Samples; ++I)
    {
        const float T = static_cast<float>(I) / Rate;
        const float Envelope = FMath::Min(1.f, T*180.f) * FMath::Exp(-18.f*T);
        const float Angle = 2.f * UE_PI * Pitch * T;
        PCM[I] = static_cast<int16>(19000.f * Envelope * (FMath::Sin(Angle) + .22f*FMath::Sin(Angle*2.07f)));
    }
    Sound->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()), Samples * sizeof(int16));
    if (auto* Audio = UGameplayStatics::SpawnSoundAtLocation(this, Sound, Position, FRotator::ZeroRotator, Volume))
        Audio->FadeOut(.25f, 0.f);
}
