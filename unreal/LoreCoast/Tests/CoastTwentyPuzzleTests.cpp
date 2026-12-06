#include "../Source/LoreCoast/CoastTwentyPuzzle.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <utility>
#include <vector>

int main()
{
    using P = FCoastTwentyPuzzle;
    using A = P::EAction;
    using S = P::ESound;

    // Twenty's twenty cells: the left and right pairs of columns each leave as one Ten in Ten's reading order.
    unsigned Seen[2]{};
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 20);
        const int G = P::GroupForCell(Id, true), K = P::IndexInGroup(Id);
        assert((G == 0 || G == 1) && K >= 0 && K < 10 && !(Seen[G] & (1u << K)));
        Seen[G] |= 1u << K;
    }
    assert(Seen[0] == 1023 && Seen[1] == 1023 && P::GroupForCell(20, true) == -1 && P::Beats == 20);
    assert(P::GroupForCell(0, true) == 0 && P::GroupForCell(1, true) == 0 && P::GroupForCell(2, true) == 1 && P::IndexInGroup(6) == 2);

    // Every pair of slides gives exactly one meeting stone in ten, and every stone is some pair's meeting.
    std::set<int> Meetings;
    for (int W = 0; W < P::WindPeriod; ++W)
        for (int R = 0; R < P::WaterPeriod; ++R)
        {
            int Count = 0;
            for (int Stone = 0; Stone < P::Stones; ++Stone)
                Count += P::Wind(Stone, W) == S::Rustle && P::Water(Stone, R) == S::Splash;
            assert(Count == 1 && P::Meeting(W, R) >= 0);
            Meetings.insert(P::Meeting(W, R));
        }
    assert(Meetings.size() == 10 && P::Meeting(0, 0) == 0 && P::Meeting(P::WindFound, P::WaterFound) == 3);
    // Each strip holds a whole number of repeats: five rustles, and two splashes with four drips.
    int Rustles = 0, Splashes = 0, Drips = 0;
    for (int Stone = 0; Stone < P::Stones; ++Stone)
    {
        Rustles += P::Wind(Stone, 1) == S::Rustle;
        Splashes += P::Water(Stone, 3) == S::Splash;
        Drips += P::Water(Stone, 3) == S::Drip;
    }
    assert(Rustles == 5 && Splashes == 2 && Drips == 4);

    for (int Order = 0; Order < 2; ++Order)
    {
        P T;
        assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true));
        assert(!T.Can(A::RecordWind, true) && !T.Can(A::Walk, true) && T.Use(A::Regroup, true) && T.Split);
        // A voice is recorded only with a Ten at its own end; either end can go first.
        assert(!T.Can(A::RecordWind, true) && !T.Can(A::RecordWater, true));
        if (Order)
        {
            assert(T.Use(A::RillEnd, true) && !T.Can(A::RecordWind, true) && T.Use(A::RecordWater, true));
            assert(T.Meeting() == -1 && T.Use(A::LeavesEnd, true) && T.Use(A::RecordWind, true));
        }
        else
        {
            assert(T.Use(A::LeavesEnd, true) && !T.Can(A::RecordWater, true) && T.Use(A::RecordWind, true));
            assert(!T.Can(A::Listen, true) && T.Use(A::RillEnd, true) && T.Use(A::RecordWater, true));
        }
        assert(!T.Can(A::RecordWind, true) && T.BothRecorded() && T.Meeting() == 3 && !T.Aligned());
        // An unaligned trail can be heard but not kept.
        assert(!T.Can(A::Keep, true) && T.Use(A::Listen, true) && T.HeardTrail() && !T.Can(A::Keep, true));
        // Sliding the wind strip moves the meeting five stones; sliding the rill strip moves it too.
        assert(T.Use(A::SlideWind, true) && T.Meeting() == 8 && !T.HeardTrail());
        assert(T.Use(A::SlideWaterLater, true) && T.Meeting() == 4 && T.Use(A::SlideWaterEarlier, true) && T.Meeting() == 8);
        assert(T.Use(A::SlideWaterLater, true) && T.Use(A::SlideWaterLater, true) && T.Meeting() == 0 && T.Aligned());
        assert(!T.Can(A::Keep, true) && T.Use(A::Listen, true) && T.Use(A::Keep, true) && T.HasKept && !T.Can(A::Keep, true));
        // Sliding after keeping changes the strips, and rejoining restores the kept trail for the walk.
        assert(T.Use(A::SlideWind, true) && !T.Aligned() && !T.Can(A::Walk, true));
        assert(T.Use(A::Regroup, true) && !T.Split && T.Aligned() && !T.Complete());
        assert(T.Use(A::Walk, true) && T.Walked && T.Complete() && T.Can(A::Walk, true));

        P Read;
        assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Complete() && Read.Aligned());
        auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[5] = 5; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[5] = 1; assert(!P::Decode(Bad, Read));   // a kept trail, rejoined, is aligned
        Bad = T.Encode(); Bad[3] |= 4; assert(!P::Decode(Bad, Read));   // a Ten at an end without a split
        Bad = T.Encode(); Bad[3] &= ~16; assert(!P::Decode(Bad, Read)); // kept without the wind recording
        Bad = T.Encode(); Bad[3] &= ~64; assert(!P::Decode(Bad, Read)); // walked without a kept trail
        Bad = T.Encode(); Bad[7] = 1; assert(!P::Decode(Bad, Read));
    }

    // Every reachable state survives the save record. A heard trail is part of the state but not of the save.
    std::set<std::pair<P::FRecord, bool>> Reached;
    std::vector<P> Frontier{P{}};
    while (!Frontier.empty())
    {
        const P State = Frontier.back();
        Frontier.pop_back();
        if (!Reached.insert({State.Encode(), State.HeardTrail()}).second) continue;
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode());
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == State.Encode()); continue; }
            if (Next.HasKept && !State.HasKept) assert(State.Aligned() && State.HeardTrail());
            if (A(Act) == A::Walk) assert(State.HasKept && State.Aligned());
            Frontier.push_back(Next);
        }
    }
    assert(Reached.size() > 200);
    P Fresh, Read;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.HasKept && !Read.Split);
    std::printf("Twenty garden path: either end first, one meeting stone per pair of slides, listen-before-keep, walk-through, %zu save states passed.\n",
        Reached.size());
    return 0;
}
