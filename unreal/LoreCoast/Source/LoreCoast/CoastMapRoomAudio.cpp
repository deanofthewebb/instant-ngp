#include "CoastMapRoom.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"

void ACoastMapRoom::SoundInstrument(ESound Cue)
{
    constexpr int Rate=24000;
    const bool Fan=Cue==ESound::Projector;
    const float Duration=Fan ? 2.45f : Cue==ESound::Beacon ? .85f : .42f;
    const float Frequency=Cue==ESound::Clasp ? 318.f : Cue==ESound::Beacon ? 659.25f : 1140.f;
    TArray<int16> PCM;
    PCM.SetNumUninitialized(FMath::CeilToInt(Rate*Duration));
    FRandomStream Noise(51+int(Cue));
    float LowNoise=0.f;
    for (int I=0;I<PCM.Num();++I)
    {
        const float T=float(I)/Rate;
        const float White=Noise.FRandRange(-1.f,1.f);
        LowNoise+=.12f*(White-LowNoise);
        float Value;
        if (Fan)
        {
            const float Speed=T-.24f*(1.f-FMath::Exp(-T/.24f));
            const float Envelope=FMath::SmoothStep(0.f,.32f,T)*(1.f-FMath::SmoothStep(1.55f,Duration,T));
            Value=Envelope*(.10f*FMath::Sin(UE_TWO_PI*87.f*Speed)+.052f*FMath::Sin(UE_TWO_PI*174.f*Speed)+.24f*LowNoise);
        }
        else
        {
            auto Strike=[&](float Age)
            {
                if (Age<0.f) return 0.f;
                const float Tone=FMath::Exp(-Age*(Cue==ESound::Beacon?6.5f:24.f));
                const float Ring=FMath::Sin(UE_TWO_PI*Frequency*Age)+.24f*FMath::Sin(UE_TWO_PI*Frequency*2.71f*Age);
                return FMath::Min(1.f,Age/.0015f)*(.32f*Tone*Ring+.14f*White*FMath::Exp(-Age*105.f));
            };
            Value=Strike(T);
            if (Cue==ESound::Matched) Value+=.76f*Strike(T-.095f);
        }
        PCM[I]=int16(FMath::Clamp(Value,-.92f,.92f)*32767.f);
    }
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate);Wave->NumChannels=1;Wave->Duration=Duration;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
    Instrument->Stop();Instrument->SetSound(Wave);Instrument->Play();
}
