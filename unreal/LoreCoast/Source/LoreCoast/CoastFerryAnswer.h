#pragma once

// Seconds from the physical landing of the second occupied pad.
struct FCoastFerryAnswer
{
    enum class EShot { Play, One, Ferry };
    static constexpr float OneCut = 0.55f;
    static constexpr float FerryCut = 2.20f;
    static constexpr float HornCue = 2.54f;
    static constexpr float End = 4.40f;
    struct FLens
    {
        float X, Y, Z, AimX, AimY, AimZ, FOV;
    };
    // Origins are One's soles and the real catamaran's waterline pivot.
    static FLens Lens(EShot Shot)
    {
        return Shot == EShot::One ? FLens{-300,-265,264,-24,-119,156,56}
                                 : FLens{-1220,-1290,112,-80,88,125,52};
    }

    float Seconds = 0.0f;
    bool Active = false;
    bool Played = false;

    bool Start()
    {
        if (Played) return false;
        Played = Active = true;
        Seconds = 0.0f;
        return true;
    }
    void Advance(float Delta, float Limit = End)
    {
        if (!Active || Delta <= 0.0f) return;
        const float Next = Seconds + Delta;
        if (Limit > Seconds) Seconds = Next < Limit ? Next : Limit;
        if (Seconds >= End) Active = false;
    }
    void Skip() { Active = false; }
    EShot Shot() const
    {
        if (!Active || Seconds < OneCut) return EShot::Play;
        return Seconds < FerryCut ? EShot::One : EShot::Ferry;
    }
    float Turn() const
    {
        if (Shot() != EShot::One) return 0.0f;
        return Smooth((Seconds - OneCut - 0.10f) / 0.70f);
    }
    float Lamp() const
    {
        return Smooth((Seconds - FerryCut - 0.14f) / 0.28f);
    }

private:
    static float Smooth(float T)
    {
        if (T <= 0) return 0;
        if (T >= 1) return 1;
        return T*T*(3 - 2*T);
    }
};
