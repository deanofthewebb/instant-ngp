#include "CoastCabCase.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
float Tap(float Age, float Hertz, float Decay)
{
    if (Age < 0.f) return 0.f;
    const float Ring = FMath::Sin(UE_TWO_PI * Hertz * Age)
        + .24f * FMath::Sin(UE_TWO_PI * 2.68f * Hertz * Age);
    return FMath::Min(1.f, Age / .002f) * FMath::Exp(-Age * Decay) * Ring;
}

float Rub(float T, float Start, float End)
{
    return FMath::SmoothStep(Start, Start + .045f, T)
        * (1.f - FMath::SmoothStep(End - .055f, End, T));
}
}

void ACoastCabCase::PlayCaseSound(EAction Action)
{
    constexpr int SampleRate = 24000;
    constexpr float Duration = 1.0f;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(SampleRate);
    FRandomStream Texture(683 + int32(Action));
    float Grained = 0.f;

    for (int I = 0; I < Samples.Num(); ++I)
    {
        const float T = float(I) / SampleRate;
        const float Noise = Texture.FRandRange(-1.f, 1.f);
        Grained += .12f * (Noise - Grained);
        float Value = 0.f;
        switch (Action)
        {
        case EAction::InviteC:
        case EAction::InviteA:
        case EAction::InviteB:
        {
            // The three enamel shelter signs have distinct return notes.
            constexpr float Bells[] = {392.f, 493.88f, 587.33f};
            const float Tone = Bells[int32(Action)];
            Value = .28f * Tap(T, Tone, 7.f) + .12f * Tap(T - .19f, Tone * 1.5f, 11.f);
            break;
        }
        case EAction::FormCab:
            Value = .25f * Tap(T, 392, 13) + .24f * Tap(T - .105f, 493.88f, 13)
                + .24f * Tap(T - .215f, 587.33f, 9);
            break;
        case EAction::Join:
        case EAction::Split:
        {
            const bool Joined = Action == EAction::Join;
            // Two audible calls resolve at contact when the cells regroup.
            Value = .27f * Tap(T - .04f, Joined ? 293.66f : 440.f, 11)
                + .21f * Tap(T - .20f, 369.99f, 13)
                + .33f * Tap(T - .61f, Joined ? 440.f : 293.66f, 8);
            break;
        }
        case EAction::Lift:
        case EAction::Lower:
        {
            const bool Up = Action == EAction::Lift;
            const float Sweep = (Up ? 158.f : 275.f) * T + (Up ? 62.f : -58.f) * T * T;
            Value = Rub(T, .03f, .69f) * (.31f * Grained +
                .07f * FMath::Sin(UE_TWO_PI * Sweep) * (.46f + .28f * Noise))
                + .25f * Tap(T - .69f, Up ? 378.f : 140.f, 27);
            break;
        }
        case EAction::Brace:
        case EAction::Release:
        {
            // Separate support contacts follow the roll onto the five pads.
            for (int Pad = 0; Pad < 5; ++Pad)
                Value += .19f * Tap(T - (.16f + .116f * Pad), 184.f + Pad * 28.f, 38);
            Value += .19f * Grained * Rub(T, .15f, .73f);
            break;
        }
        case EAction::Clip:
        case EAction::Unclip:
            Value = .34f * Tap(T - .03f, 702.f, 43) + .36f * Tap(T - .116f, 1290.f, 57)
                + .11f * Tap(T - .16f, 269.f, 19) + .18f * Grained * Rub(T, .04f, .23f);
            break;
        }
        Samples[I] = int16(FMath::Clamp(Value, -.95f, .95f) * 32767.f);
    }

    auto* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(SampleRate);
    Wave->NumChannels = 1;
    Wave->Duration = Duration;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
    CaseSound->Stop();
    CaseSound->SetSound(Wave);
    CaseSound->Play();
}
