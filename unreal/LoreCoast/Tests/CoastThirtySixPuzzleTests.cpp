#include "../Source/LoreCoast/CoastThirtySixPuzzle.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>

int main()
{
    using P = FCoastThirtySixPuzzle;
    using A = P::EAction;
    using E = P::EPiece;

    // Thirty-Six's thirty-six cells: the left and right halves each leave as one Eighteen, every cell accounted for.
    unsigned Seen[2]{};
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 36);
        const int G = P::GroupForCell(Id, true), K = P::IndexInGroup(Id);
        assert(G == (Id % 6 < 3 ? 0 : 1) && K >= 0 && K < 18 && !(Seen[G] & (1u << K)));
        // A cell keeps its row and its place within its own three columns.
        assert(K / 3 == Id / 6 && K % 3 == Id % 3);
        Seen[G] |= 1u << K;
    }
    assert(Seen[0] == (1u << 18) - 1 && Seen[1] == (1u << 18) - 1 && P::GroupForCell(36, true) == -1 && P::IndexInGroup(-1) == -1);
    assert(2 * P::Group == P::Cells && P::Side * P::Side == P::Cells);

    // The plan: thirteen positions under three pieces, none shared, all on the six-by-six floor.
    bool Used[6][6]{};
    int Count = 0;
    auto Place = [&](P::FSpot S) { assert(S.X >= 0 && S.X < 6 && S.Y >= 0 && S.Y < 6 && !Used[S.X][S.Y]); Used[S.X][S.Y] = true; ++Count; };
    for (P::FSpot S : P::Screen) Place(S);
    for (P::FSpot S : P::Aisle) Place(S);
    for (P::FSpot S : P::Bench) Place(S);
    assert(Count == P::Taken && P::Taken == 13 && P::Cells - P::Taken == 23);
    // The aisle is one unbroken route, a step at a time, and its bench end stops beside the bench.
    for (std::size_t I = 1; I < P::Aisle.size(); ++I)
    {
        const int Dx = P::Aisle[I].X - P::Aisle[I - 1].X, Dy = P::Aisle[I].Y - P::Aisle[I - 1].Y;
        assert(Dx * Dx + Dy * Dy == 1);
    }
    assert(P::Aisle.back().X == P::Bench[0].X && P::Aisle.back().Y == P::Bench[0].Y + 1);
    // Four quarter turns bring every position and every direction back, and a turn keeps positions apart.
    for (int X = 0; X < 6; ++X) for (int Y = 0; Y < 6; ++Y)
    {
        assert(P::Same(P::Turned({X, Y}, 4), {X, Y}) && P::Same(P::Turned({X, Y}, -1), P::Turned({X, Y}, 3)));
        assert(P::Same(P::Turned(P::Turned({X, Y}, 1), 3), {X, Y}));
    }
    // Clockwise from above: the back-left corner goes to the back-right, and a look to the left becomes a look to the back.
    assert(P::Same(P::Turned({0, 5}, 1), {5, 5}) && P::Same(P::Turned({5, 5}, 1), {5, 0}) && P::Same(P::Facing({-1, 0}, 1), {0, 1}));

    // Exactly one of the four turns fits, it is not the way the plan was found, and each other turn names a different piece.
    int Fitting = -1, Fits = 0;
    unsigned Named = 0;
    for (int Q = 0; Q < P::Quarters; ++Q)
    {
        assert(P::Fits(Q) == (P::Wrong(Q) == E::None));
        if (P::Fits(Q)) { Fitting = Q; ++Fits; }
        else Named |= 1u << int(P::Wrong(Q));
    }
    assert(Fits == 1 && Fitting == 3 && Named == 14u);
    assert(P::Wrong(0) == E::Aisle && !P::AisleMeetsDoor(0) && !P::BenchInDoorway(0) && !P::ScreenInDoorway(0) && !P::ScreenFacesSteps(0));
    assert(P::Wrong(1) == E::Bench && P::BenchInDoorway(1) && !P::AisleMeetsDoor(1));
    assert(P::Wrong(2) == E::Screen && P::ScreenInDoorway(2) && !P::BenchInDoorway(2) && !P::ScreenFacesSteps(2));
    // The fitting plan: the screen along the back wall, the aisle from the door, the bench against the right wall.
    for (P::FSpot S : P::Screen) assert(P::Turned(S, Fitting).Y == 5);
    assert(P::Same(P::Turned(P::Aisle[0], Fitting), P::Door) && P::Turned(P::Bench[0], Fitting).X == 5 && P::Turned(P::Bench[1], Fitting).X == 5);

    for (int Order = 0; Order < 2; ++Order)
    {
        // Either latch can be held first; the plan comes free only while both are held.
        P T;
        assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true) && T.Turn == 0);
        assert(!T.Can(A::LeftLatch, true) && !T.Can(A::Turn, true) && !T.Can(A::Walk, true) && !T.Can(A::Lock, true));
        assert(T.Use(A::Regroup, true) && T.Split && !T.Can(A::Turn, true));
        const A First = Order ? A::RightLatch : A::LeftLatch, Second = Order ? A::LeftLatch : A::RightLatch;
        assert(T.Use(First, true) && T.Held() == 1 && !T.Freed);
        // Stepping off and on again changes nothing: one latch alone never frees the plan.
        assert(T.Use(First, true) && T.Held() == 0 && T.Use(First, true) && !T.Freed);
        // Rejoining lets go of the latch, and Thirty-Six alone cannot turn a held plan.
        assert(T.Use(A::Regroup, true) && !T.Split && T.Held() == 0 && !T.Freed && !T.Can(A::Turn, true));
        assert(T.Use(A::Regroup, true) && T.Use(First, true) && T.Use(Second, true) && T.Held() == 2 && T.Freed);
        // The Eighteens do not turn the plan; Thirty-Six does, on the planning mat.
        assert(!T.Can(A::Turn, true) && !T.Can(A::Walk, true) && T.Use(A::Regroup, true) && T.Freed && T.Held() == 0);
        assert(T.Can(A::Turn, true) && T.Can(A::TurnBack, true) && !T.Can(A::Walk, true) && !T.Can(A::Lock, true));
        assert(T.Wrong() == E::Aisle);
        if (Order)
        {
            // Three quarter turns clockwise: the bench in the doorway, the screen across the door, then the fit.
            assert(T.Use(A::Turn, true) && T.Wrong() == E::Bench && !T.Can(A::Walk, true));
            assert(T.Use(A::Turn, true) && T.Wrong() == E::Screen && !T.Can(A::Walk, true) && !T.Can(A::Lock, true));
            assert(T.Use(A::Turn, true) && T.Turn == 3);
        }
        // Or one quarter turn back, for whoever sees where the screen has to go.
        else assert(T.Use(A::TurnBack, true) && T.Turn == 3);
        assert(T.Fits() && T.Wrong() == E::None && T.Can(A::Walk, true) && !T.Can(A::Lock, true));
        // The route is walked for this plan only: turning away and back asks for the walk again.
        assert(T.Use(A::Walk, true) && T.Walked && T.Can(A::Lock, true));
        assert(T.Use(A::Turn, true) && T.Turn == 0 && !T.Walked && !T.Can(A::Lock, true) && T.Use(A::TurnBack, true) && !T.Walked);
        assert(!T.Can(A::Lock, true) && T.Use(A::Walk, true) && !T.Complete());
        assert(T.Use(A::Lock, true) && T.Locked && T.Complete() && !T.Can(A::Lock, true));
        // A locked plan no longer turns; the route can be walked again, and the friends can still split and rejoin.
        assert(!T.Can(A::Turn, true) && !T.Can(A::TurnBack, true) && T.Can(A::Walk, true) && T.Use(A::Walk, true));
        assert(T.Use(A::Regroup, true) && T.Use(A::LeftLatch, true) && T.Use(A::RightLatch, true) && T.Complete() && T.Use(A::Regroup, true));
        assert(T.Complete() && T.Turn == 3 && T.Walked);

        P Read;
        assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Complete() && Read.Turn == 3);
        auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[0] = 'E'; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 4; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 2; assert(!P::Decode(Bad, Read));    // walked and locked on a plan that does not fit
        Bad = T.Encode(); Bad[7] = 1; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] |= 128; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] |= 4; assert(!P::Decode(Bad, Read));   // a held latch without a split
        Bad = T.Encode(); Bad[3] &= ~16; assert(!P::Decode(Bad, Read)); // turned, walked and locked without freeing the plan
        Bad = T.Encode(); Bad[3] &= ~32; assert(!P::Decode(Bad, Read)); // locked without the walk
        // Both latches held is itself the release.
        P Held; Held.Active = Held.Split = true; Held.Hold = {true, true};
        assert(!P::Decode(Held.Encode(), Read));
        Held.Freed = true; assert(P::Decode(Held.Encode(), Read) && Read.Held() == 2);
    }

    // Every reachable state survives the save record, and the rules hold in each of them.
    std::set<P::FRecord> Reached;
    std::vector<P> Frontier{P{}};
    int Complete = 0;
    while (!Frontier.empty())
    {
        const P State = Frontier.back();
        Frontier.pop_back();
        if (!Reached.insert(State.Encode()).second) continue;
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode());
        Complete += State.Complete();
        // A locked plan is the one that fits, walked; a walked plan fits; a turned plan was freed first.
        if (State.Locked) assert(State.Walked && State.Fits() && State.Turn == 3);
        if (State.Walked) assert(State.Fits() && State.Freed);
        if (State.Turn != 0) assert(State.Freed);
        if (!State.Split) assert(State.Held() == 0);
        // Nobody is ever stuck: an open mission can always split or rejoin and go back to the map room.
        if (State.Active) assert(State.Can(A::Regroup, true) && State.Can(A::Back, true));
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == State.Encode()); continue; }
            if (A(Act) == A::Turn || A(Act) == A::TurnBack) assert(!State.Split && State.Freed && !State.Locked && !Next.Walked);
            if (A(Act) == A::Walk || A(Act) == A::Lock) assert(State.Fits() && !State.Split && Next.Turn == State.Turn);
            if (A(Act) == A::Lock) assert(State.Walked);
            if (Next.Freed && !State.Freed) assert((A(Act) == A::LeftLatch || A(Act) == A::RightLatch) && Next.Held() == 2 && State.Held() == 1);
            // Nothing that has been earned is lost again.
            assert((!State.Freed || Next.Freed) && (!State.Locked || Next.Locked));
            Frontier.push_back(Next);
        }
    }
    // Five ways to stand (whole, or split with either, both or neither latch held), open or back at the map room.
    assert(Reached.size() == 68 && Complete == 10);
    P Fresh, Read;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.Freed && !Read.Split && Read.Turn == 0);
    std::printf("Thirty-Six pavilion floor: two Eighteens free the plan together, one quarter turn in four fits, each wrong turn names its piece, walk before lock, %zu save states passed.\n",
        Reached.size());
    return 0;
}
