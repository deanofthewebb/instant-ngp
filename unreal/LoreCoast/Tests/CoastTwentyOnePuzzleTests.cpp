#include "../Source/LoreCoast/CoastTwentyOnePuzzle.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <utility>
#include <vector>

int main()
{
    using P = FCoastTwentyOnePuzzle;
    using A = P::EAction;
    using W = P::EWay;

    // Twenty-One's cells: the first twenty are Twenty's in order, the last is One.
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 21);
        assert(P::GroupForCell(Id, true) == (Id < 20 ? 20 : 1) && P::IndexInGroup(Id) == (Id < 20 ? Id : 0));
    }
    assert(P::GroupForCell(21, true) == -1 && P::Old + 1 == P::Cells && P::Lengths * P::MarksPerLength == P::Old);

    for (int Order = 0; Order < 2; ++Order)
    {
        P T;
        assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true));
        assert(!T.Can(A::Stretch, true) && !T.Can(A::Walk, true) && T.Use(A::Regroup, true) && T.Split);
        // The ribbon needs Twenty to hold it, and goes down five marks at a time.
        assert(!T.Can(A::Stretch, true) && !T.Can(A::OneToEnd, true) && T.Use(A::TwentyToRibbon, true));
        assert(T.Use(A::Stretch, true) && T.Marks() == 5 && T.Use(A::Stretch, true) && T.Use(A::Rewind, true) && T.Marks() == 5);
        assert(!T.Can(A::OneToEnd, true) && T.Use(A::Stretch, true) && T.Use(A::Stretch, true) && T.Use(A::Stretch, true));
        assert(T.Marks() == 20 && T.Laid() && !T.Can(A::Stretch, true));
        // One walks the whole ribbon, then looks for the step beyond it.
        assert(!T.Can(A::StepSouth, true) && T.Use(A::OneToEnd, true) && !T.Can(A::Rewind, true));
        if (Order)
        {
            assert(T.Use(A::StepEast, true) && !T.Flagged && !T.Can(A::StepEast, true) && T.Use(A::StepNorth, true) && !T.Flagged);
            assert(!T.Can(A::TraceSouth, true));
        }
        assert(T.Use(A::StepSouth, true) && T.Flagged && T.HasTried(W::South) && !T.Can(A::StepNorth, true));
        // The chart takes only the way the ground goes.
        assert(!T.Can(A::Walk, true) && T.Use(A::TraceEast, true) && !T.Traced && T.MissedTrace());
        assert(T.Use(A::TraceNorth, true) && !T.Traced && T.Use(A::TraceSouth, true) && T.Traced && !T.MissedTrace());
        assert(!T.Can(A::TraceSouth, true) && !T.Can(A::Rewind, true) && !T.Can(A::Walk, true));
        // Rejoined, Twenty-One walks all twenty-one marks.
        assert(T.Use(A::Regroup, true) && !T.Split && !T.AtRibbon && !T.OneAtEnd && !T.Complete());
        assert(T.Use(A::Walk, true) && T.Walked && T.Complete() && T.Can(A::Walk, true));

        P Read;
        assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Complete() && Read.Marks() == 20);
        auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 5; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 3; assert(!P::Decode(Bad, Read));    // a tried way without the whole ribbon
        Bad = T.Encode(); Bad[5] = 8; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[5] &= ~4; assert(!P::Decode(Bad, Read));  // a flag without the south step
        Bad = T.Encode(); Bad[3] &= ~16; assert(!P::Decode(Bad, Read)); // traced without a flag
        Bad = T.Encode(); Bad[3] &= ~32; assert(!P::Decode(Bad, Read)); // walked without a trace
        Bad = T.Encode(); Bad[3] |= 8; assert(!P::Decode(Bad, Read));   // One at the end without a split
        Bad = T.Encode(); Bad[7] = 1; assert(!P::Decode(Bad, Read));
    }

    // Every reachable state survives the save record. A missed trace is part of the state but not of the save.
    std::set<std::pair<P::FRecord, bool>> Reached;
    std::vector<P> Frontier{P{}};
    while (!Frontier.empty())
    {
        const P State = Frontier.back();
        Frontier.pop_back();
        if (!Reached.insert({State.Encode(), State.MissedTrace()}).second) continue;
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode());
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == State.Encode()); continue; }
            if (Next.Flagged && !State.Flagged) assert(A(Act) == A::StepSouth && State.OneAtEnd && State.Laid());
            if (Next.Traced && !State.Traced) assert(A(Act) == A::TraceSouth && State.Flagged);
            if (A(Act) == A::Walk) assert(State.Traced && !State.Split);
            Frontier.push_back(Next);
        }
    }
    assert(Reached.size() > 100);
    P Fresh, Read;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.Flagged && !Read.Split);
    std::printf("Twenty-One overlook: ribbon in four fives, One finds the bend, chart takes only the ground's way, walk of twenty-one, %zu save states passed.\n",
        Reached.size());
    return 0;
}
