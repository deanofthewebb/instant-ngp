// Native timing and presentation holds, independent of game or display frame rate.
#include "../Source/LoreCoast/CoastFerryAnswer.h"
#include <cassert>
#include <cmath>
#include <initializer_list>

using Answer = FCoastFerryAnswer;
using Shot = Answer::EShot;

void VerifyRate(float Frame)
{
    Answer State;
    assert(State.Start() && !State.Start() && State.Shot() == Shot::Play);
    int Cuts = 0, Cues = 0;
    double Elapsed = 0;
    while (State.Active)
    {
        const auto Before = State.Shot();
        const float OldTime = State.Seconds;
        State.Advance(Frame);
        Elapsed += Frame;
        if (Before != State.Shot()) ++Cuts;
        if (OldTime < Answer::HornCue && State.Seconds >= Answer::HornCue) ++Cues;
        if (State.Shot() == Shot::One) assert(State.Turn() >= 0 && State.Turn() <= 1);
        if (State.Shot() == Shot::Ferry) assert(State.Turn() == 0);
    }
    assert(Cuts == 3 && Cues == 1 && State.Shot() == Shot::Play && !State.Start());
    assert(std::abs(Elapsed - Answer::End) < Frame + .001);
}

int main()
{
    VerifyRate(1.f/120); VerifyRate(1.f/60); VerifyRate(1.f/30); VerifyRate(.19f);
    for (float Stop : {.15f, 1.5f, 3.f})
    {
        Answer State;
        assert(State.Start());
        State.Advance(Stop);
        State.Skip();
        State.Advance(1);
        assert(State.Seconds == Stop && !State.Active && !State.Start());
    }
    Answer Capture;
    Capture.Start();
    for (float Pose : {.26f, 1.62f, 2.98f, Answer::End})
    {
        for (int Frame = 0; Frame < 240; ++Frame) Capture.Advance(.17f, Pose);
        assert(Capture.Seconds == Pose);
        if (Pose == 1.62f) assert(Capture.Shot() == Shot::One && Capture.Turn() == 1);
        if (Pose == 2.98f) assert(Capture.Shot() == Shot::Ferry && Capture.Lamp() == 1);
    }
    assert(!Capture.Active);
}
