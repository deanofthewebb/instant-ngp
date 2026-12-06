#pragma once

#include "CoreMinimal.h"
#include "CoastNinePuzzle.h"
#include "Math/RandomStream.h"
#include "UObject/UObjectGlobals.h"
#include "Sound/SoundWaveProcedural.h"

// The bench's sounds, synthesized at 24 kHz into one mono buffer.
struct FCoastBenchSynth
{
    static constexpr int Rate=24000;
    TArray<float> Mix,Low;
    explicit FCoastBenchSynth(float Seconds)
    {
        const int Total=FMath::CeilToInt(Rate*Seconds);
        Mix.SetNumZeroed(Total);Low.SetNumUninitialized(Total);
        FRandomStream Noise(91);float Filtered=0.f;
        for (int I=0;I<Total;++I) {Filtered+=.18f*(Noise.FRandRange(-1.f,1.f)-Filtered);Low[I]=Filtered;}
    }
    template<class F> void Add(float Start,float Length,F&& Synth)
    {
        const int First=FMath::RoundToInt(Start*Rate),Count=FMath::RoundToInt(Length*Rate);
        for (int I=0;I<Count && First+I<Mix.Num();++I) Mix[First+I]+=Synth(float(I)/Rate,First+I);
    }
    // A wooden pawl clicks over a spoke.
    void Tick(float Start,float Gain=1.f)
    {
        Add(Start,.09f,[&](float T,int At)
        {
            return Gain*(.5f*FMath::Exp(-T*85.f)*(.55f*FMath::Sin(2*PI*1750*T)+.3f*FMath::Sin(2*PI*2630*T))+
                1.2f*Low[At]*FMath::Exp(-T*260.f));
        });
    }
    // A felt pad settles: the sound of choosing a rest, or a friend taking a station.
    void Clasp(float Start,float Pitch)
    {
        Add(Start,.18f,[&](float T,int At)
        {
            return FMath::Exp(-T*34.f)*(.26f*FMath::Sin(2*PI*Pitch*T)+.8f*Low[At]*FMath::Exp(-T*60.f));
        });
    }
    void Note(float Start,FCoastNinePuzzle::ESound Kind)
    {
        switch (Kind)
        {
        case FCoastNinePuzzle::ESound::Knock:
            Add(Start,.32f,[&](float T,int At)
            {
                // Rope-wrapped timber struck once against a bollard.
                return FMath::Exp(-T*24.f)*(.62f*FMath::Sin(2*PI*142*T)+.22f*FMath::Sin(2*PI*356*T))+
                    1.4f*Low[At]*FMath::Exp(-T*75.f);
            });
            break;
        case FCoastNinePuzzle::ESound::Slap:
            Add(Start,.42f,[&](float T,int At)
            {
                // A small wave meets the quay wall: a short burst of water and a low thump.
                const float Env=FMath::Min(1.f,T/.004f)*FMath::Exp(-T*13.f);
                return 2.4f*Env*Low[At]*(.6f+.4f*FMath::Sin(2*PI*9.f*T))+.28f*FMath::Sin(2*PI*78*T)*FMath::Exp(-T*20.f);
            });
            break;
        case FCoastNinePuzzle::ESound::Reply:
        {
            float Phase[2]={0.f,0.f};
            Add(Start,.44f,[&](float T,int At)
            {
                // The ferry's twin reeds, shortened to one beat.
                const float Breath=(1.f-FMath::Exp(-T/.04f))*FMath::Exp(-FMath::Max(0.f,T-.28f)/.055f);
                float Sum=0.f;
                const float Hz[2]={191.f,240.4f};
                for (int V=0;V<2;++V)
                {
                    Phase[V]+=2*PI*Hz[V]*(.985f+.015f*Breath)/Rate;
                    const float P=Phase[V];
                    Sum+=(V?.61f:1.f)*(FMath::Sin(P)+.48f*FMath::Sin(2*P+.14f)+.26f*FMath::Sin(3*P)+.12f*FMath::Sin(5*P));
                }
                return .42f*FMath::Tanh(.75f*Sum+.12f*Low[At])*Breath;
            });
            break;
        }
        default: Clasp(Start,96.f); break;
        }
    }
    // Nine closes the phrase with a soft two-note chime.
    void Chime(float Start)
    {
        Add(Start,1.3f,[&](float T,int)
        {
            return .16f*FMath::Exp(-T*3.2f)*(FMath::Sin(2*PI*523.25f*T)+.7f*FMath::Sin(2*PI*783.99f*T));
        });
    }
    USoundWaveProcedural* Wave(UObject* Outer) const
    {
        TArray<int16> PCM;PCM.SetNumUninitialized(Mix.Num());
        for (int I=0;I<Mix.Num();++I) PCM[I]=int16(FMath::Clamp(Mix[I],-.95f,.95f)*30000.f);
        auto* Sound=NewObject<USoundWaveProcedural>(Outer);
        Sound->SetSampleRate(Rate);Sound->NumChannels=1;Sound->Duration=float(Mix.Num())/Rate;
        Sound->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
        return Sound;
    }
};
