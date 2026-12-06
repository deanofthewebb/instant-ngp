#include "../Source/LoreCoast/CoastEighteenPuzzle.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>

int main()
{
    using P = FCoastEighteenPuzzle;
    using A = P::EAction;

    // Eighteen's eighteen cells: the lower and upper halves each leave as one Nine, every cell accounted for.
    unsigned Seen[2]{};
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 18);
        const int G = P::GroupForCell(Id, true), K = P::IndexInGroup(Id);
        assert((G == 0 || G == 1) && K >= 0 && K < 9 && !(Seen[G] & (1u << K)));
        Seen[G] |= 1u << K;
    }
    assert(Seen[0] == 511 && Seen[1] == 511 && P::GroupForCell(18, true) == -1 && P::Marks == 9);

    for (int Order = 0; Order < 2; ++Order)
    {
        // Either bank can be opened first; the walker starts on the market bank.
        P T;
        assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true) && T.Side == 0);
        assert(!T.Can(A::Lower, true) && !T.Can(A::Cross, true) && T.Can(A::Walk, true));
        assert(T.Use(A::Regroup, true) && T.Split && !T.Can(A::Lower, true));
        if (Order) assert(T.Use(A::Walk, true) && T.Side == 1);
        const A Near = Order ? A::GardenWinch : A::MarketWinch, Far = Order ? A::MarketWinch : A::GardenWinch;
        // A Nine on the far winch does not move the leaf on this bank.
        assert(T.Use(Far, true) && !T.Can(A::Lower, true) && T.Use(Near, true));
        // Three turns of three marks lay the leaf level.
        assert(T.Use(A::Lower, true) && T.MarksOut() == 3 && T.Use(A::Lower, true) && T.Use(A::Raise, true) && T.MarksOut() == 3);
        assert(T.Use(A::Lower, true) && T.Use(A::Lower, true) && T.MarksOut(T.Side) == 9 && !T.Can(A::Lower, true));
        assert(!T.Can(A::Cross, true) && !T.Opened && !T.Level());
        // The bank path leads around the lock head while the other leaf is still up.
        assert(T.Use(A::Walk, true) && T.Side == (Order ? 0 : 1));
        for (int Turn = 0; Turn < 3; ++Turn) assert(!T.Opened && T.Use(A::Lower, true));
        assert(T.Level() && T.Opened && T.MarksOut() == 18 && T.Use(A::Cross, true) && T.Crossed && T.Side == Order);

        // Eighteen is needed for the whole bridge; the Nines move one leaf at a time.
        assert(!T.Can(A::RaiseAll, true) && T.Use(A::Regroup, true) && !T.Hold[0] && !T.Hold[1]);
        assert(!T.Can(A::LowerAll, true) && T.Use(A::RaiseAll, true) && T.MarksOut() == 0 && !T.Can(A::Cross, true));
        // With the bridge up the path still connects both banks: nobody is stranded.
        assert(T.Can(A::Walk, true) && T.Use(A::Walk, true) && T.Use(A::Walk, true) && !T.Complete());
        assert(T.Use(A::LowerAll, true) && T.Level() && T.Cycled && T.Complete() && T.Use(A::Cross, true));

        P Read;
        assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Complete() && Read.Side == T.Side);
        auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 4; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[6] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[7] = 1; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] |= 64; assert(!P::Decode(Bad, Read));   // a held winch without a split
        Bad = T.Encode(); Bad[3] &= ~4; assert(!P::Decode(Bad, Read));   // crossed without an opened bridge
        Bad = T.Encode(); Bad[3] &= ~16; assert(!P::Decode(Bad, Read));  // cycled without a whole raise
    }

    // Every reachable state survives the save record, and the walker can always change banks.
    std::set<P::FRecord> Reached;
    std::vector<P> Frontier{P{}};
    while (!Frontier.empty())
    {
        const P State = Frontier.back();
        Frontier.pop_back();
        if (!Reached.insert(State.Encode()).second) continue;
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode());
        if (State.Active) assert(State.Can(A::Walk, true));
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == State.Encode()); continue; }
            if (A(Act) == A::Cross) assert(State.Level());
            if (A(Act) == A::Lower || A(Act) == A::Raise) assert(State.Hold[State.Side] && Next.Leaf[1 - State.Side] == State.Leaf[1 - State.Side]);
            Frontier.push_back(Next);
        }
    }
    assert(Reached.size() > 300);
    P Fresh, Read;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.Opened && !Read.Split);
    std::printf("Eighteen lock bridge: either bank first, three turns of three, bank path always open, whole-bridge cycle, %zu save states passed.\n",
        Reached.size());
    return 0;
}
