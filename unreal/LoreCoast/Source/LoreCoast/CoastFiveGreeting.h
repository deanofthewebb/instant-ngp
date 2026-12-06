#pragma once

// Seconds after Five's fifth cell settles. The sculpted open hand is the rest pose.
struct FCoastFiveGreeting
{
    float Roll = 0.f;
    float Turn = 0.f;
    static constexpr float End = 1.22f;

    static FCoastFiveGreeting At(float Seconds)
    {
        struct FKey { float Time, Roll, Turn; };
        constexpr FKey Keys[] = {
            {0.f, 0.f, 0.f}, {.16f, 5.5f, -4.f},   // gather at the cuff
            {.42f, -12.f, 8.f}, {.61f, -12.f, 8.f}, // present the open star
            {.90f, 3.f, -2.f}, {End, 0.f, 0.f},
        };
        if (Seconds <= 0.f || Seconds >= End) return {};
        for (unsigned I=1; I<sizeof(Keys)/sizeof(Keys[0]); ++I)
        {
            const auto& A = Keys[I-1];
            const auto& B = Keys[I];
            if (Seconds <= B.Time)
            {
                float T = (Seconds-A.Time)/(B.Time-A.Time);
                T = T*T*(3.f-2.f*T);
                return {A.Roll+(B.Roll-A.Roll)*T, A.Turn+(B.Turn-A.Turn)*T};
            }
        }
        return {};
    }
};
