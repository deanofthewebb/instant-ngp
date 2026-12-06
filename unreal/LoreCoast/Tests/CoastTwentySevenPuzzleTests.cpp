#include "../Source/LoreCoast/CoastTwentySevenPuzzle.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>

int main()
{
    using P = FCoastTwentySevenPuzzle;
    using A = P::EAction;
    using C = P::ECell;
    const A Lift[3] = {A::LiftBed, A::LiftShore, A::LiftHill}, Slide[3] = {A::SlideBed, A::SlideShore, A::SlideHill};

    // Twenty-Seven's cells: whole, then Eighteen and Nine, then three Nines, every cell accounted for at each stage.
    unsigned InEighteen = 0, InNine[3]{};
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, 1) == 27 && P::IndexInGroup(Id, 1) == Id);
        const int G = P::GroupForCell(Id, 2), K = P::IndexInGroup(Id, 2), N = P::NineForCell(Id), J = P::IndexInGroup(Id, 3);
        assert(G == (Id < 18 ? 18 : 9) && K == (Id < 18 ? Id : Id - 18) && P::GroupForCell(Id, 3) == 9);
        if (G == 18) { assert(!(InEighteen >> K & 1u)); InEighteen |= 1u << K; }
        // The Nine that leaves first is the upper third, and keeps its cells when Eighteen parts.
        else assert(N == 2 && J == K);
        assert(N >= 0 && N < 3 && J >= 0 && J < 9 && !(InNine[N] >> J & 1u));
        InNine[N] |= 1u << J;
    }
    assert(InEighteen == (1u << 18) - 1 && InNine[0] == 511 && InNine[1] == 511 && InNine[2] == 511);
    assert(P::GroupForCell(27, 3) == -1 && P::GroupForCell(0, 4) == -1 && P::IndexInGroup(-1, 1) == -1 && P::NineForCell(27) == -1);

    // The three plates: twenty-seven cells of land, water and path, and the only path is the seabed's route.
    int Land = 0, Water = 0, Path = 0;
    for (int Layer = 0; Layer < P::Layers; ++Layer)
    {
        Land += P::Count(Layer, C::Land); Water += P::Count(Layer, C::Water); Path += P::Count(Layer, C::Path);
        assert(P::Count(Layer, C::Land) + P::Count(Layer, C::Water) + P::Count(Layer, C::Path) == 9);
        assert((P::Count(Layer, C::Path) > 0) == (Layer == P::Route));
        // Each plate reads the same from either side, so the model has no left and right to confuse.
        for (int K = 0; K < 9; ++K) assert(P::CellAt(Layer, K) == P::CellAt(Layer, K / 3 * 3 + 2 - K % 3));
    }
    assert(Land == 10 && Water == 14 && Path == 3 && Land + Water + Path == P::Cells);
    // The route runs from bank to bank along the middle row.
    for (int K = 3; K < 6; ++K) assert(P::CellAt(P::Route, K) == C::Path);

    // The inlet as it stands: seabed, shore, hilltops. The route lies beneath until Twenty-Seven reverses the stack.
    {
        P T;
        assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true) && T.Parts == 1);
        assert(!T.Can(A::Divide, true) && !T.Can(A::LiftBed, true) && !T.Can(A::SlideBed, true) && !T.Can(A::Reverse, true));
        // Eighteen and Nine are two friends for three layers: nothing is lifted until Eighteen parts as well.
        assert(T.Use(A::Regroup, true) && T.Parts == 2 && !T.Can(A::LiftHill, true) && !T.Can(A::SlideHill, true));
        assert(T.Use(A::Divide, true) && T.Parts == 3 && !T.Can(A::Regroup, true));
        // A layer is looked at before it goes on the model.
        assert(!T.Can(A::SlideBed, true) && T.Use(A::LiftBed, true) && T.Lifted == P::Bed && T.HasSeen(P::Bed));
        assert(T.Use(A::LiftBed, true) && T.Lifted == -1 && T.Use(A::LiftBed, true) && T.Use(A::LiftShore, true) && T.Lifted == P::Shore);
        assert(T.Use(A::SlideBed, true) && T.Height == 1 && T.CellsOn() == 9 && T.Beneath() == 0 && T.Lifted == P::Shore);
        assert(!T.Can(A::LiftBed, true) && !T.Can(A::SlideHill, true));
        assert(T.Use(A::SlideShore, true) && T.Lifted == -1 && T.CellsOn() == 18 && T.Beneath() == 9 && T.Top() == P::Shore);
        // Only the top layer pulls off; it can go straight back.
        assert(!T.Can(A::SlideBed, true) && T.Use(A::SlideShore, true) && T.Height == 1 && T.Stack[1] == -1 && !T.OnModel(P::Shore));
        assert(T.Can(A::SlideBed, true) && T.Use(A::SlideShore, true) && T.Height == 2);
        assert(!T.Assembled && T.Use(A::LiftHill, true) && T.Use(A::SlideHill, true) && T.Cube() && T.Assembled);
        assert(T.CellsOn() == 27 && T.Beneath() == 18 && T.Top() == P::Hill && !T.RouteShows() && !T.Complete());
        for (int K = 0; K < 9; ++K) assert(T.TopView(K) == int(P::CellAt(P::Hill, K)) && T.TopView(K) != int(C::Path));
        // Reversing the whole cube takes Twenty-Seven: not three Nines, and not Eighteen and Nine.
        assert(!T.Can(A::Reverse, true) && T.Use(A::Divide, true) && T.Parts == 2 && !T.Can(A::Reverse, true));
        assert(!T.Can(A::SlideHill, true) && T.Use(A::Regroup, true) && T.Parts == 1 && !T.Revealed);
        assert(T.Use(A::Reverse, true) && T.Stack == (std::array<int, 3>{P::Hill, P::Shore, P::Bed}) && T.RouteShows() && T.Revealed && T.Complete());
        int Shown = 0;
        for (int K = 0; K < 9; ++K) Shown += T.TopView(K) == int(C::Path);
        assert(Shown == 3 && T.Beneath() == 18);
        // Reversed again the hilltops are back on top; the find is kept.
        assert(T.Use(A::Reverse, true) && T.Top() == P::Hill && !T.RouteShows() && T.Complete());

        P Read;
        assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Complete() && Read.Stack == T.Stack);
        auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] |= 8; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 0; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 4; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[5] = 1; assert(!P::Decode(Bad, Read));       // a lifted layer without three Nines
        Bad = T.Encode(); Bad[6] = 3; assert(!P::Decode(Bad, Read));       // a layer on the model that was never looked at
        Bad = T.Encode(); Bad[7] = 0x15; assert(!P::Decode(Bad, Read));    // the same layer three times
        Bad = T.Encode(); Bad[7] = 0x34; assert(!P::Decode(Bad, Read));    // a gap under the stack
        Bad = T.Encode(); Bad[7] = 0x40; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] &= ~2; assert(!P::Decode(Bad, Read));     // a cube that was never assembled
        Bad = T.Encode(); Bad[3] &= ~2; Bad[7] = 0; assert(!P::Decode(Bad, Read));   // a revealed route without a cube
        // Every layer comes apart again, and the find stays.
        assert(T.Use(A::Regroup, true) && T.Use(A::Divide, true) && !T.Can(A::SlideBed, true) && T.Use(A::SlideHill, true));
        assert(T.Use(A::SlideShore, true) && T.Use(A::SlideBed, true) && T.Height == 0 && T.TopView(4) == -1 && T.Complete());
        Bad = T.Encode(); Bad[4] = 3; Bad[5] = 1; assert(P::Decode(Bad, Read) && Read.Lifted == P::Bed);
        Bad[7] = 1; assert(!P::Decode(Bad, Read));                           // lifted and on the model at once
    }

    // Any order can be stacked. Reversing shows the route only if the seabed went on first or last.
    const int Orders[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}};
    for (const auto& Order : Orders)
    {
        P T;
        assert(T.Use(A::Begin, true) && T.Use(A::Regroup, true) && T.Use(A::Divide, true));
        for (int Layer : Order) assert(T.Use(Lift[Layer], true) && T.Use(Slide[Layer], true));
        assert(T.Cube() && T.Assembled && T.Stack == (std::array<int, 3>{Order[0], Order[1], Order[2]}));
        assert(T.RouteShows() == (Order[2] == P::Route) && !T.Revealed);
        assert(T.Use(A::Divide, true) && T.Use(A::Regroup, true));
        assert(T.Use(A::Reverse, true) && T.Revealed == (Order[0] == P::Route));
        assert(T.Use(A::Reverse, true) && T.Revealed == (Order[1] != P::Route));
        for (int Turn = 0; Turn < 4; ++Turn) assert(T.Use(A::Reverse, true) && T.Stack[1] == Order[1]);
        assert(T.Complete() == (Order[1] != P::Route) && T.Stack == (std::array<int, 3>{Order[0], Order[1], Order[2]}));
    }

    // Every reachable state survives the save record; the model never holds a layer twice or unseen;
    // three Nines can always pull the top layer off; and the friends can always part and rejoin.
    std::set<P::FRecord> Reached;
    std::vector<P> Frontier{P{}};
    int Finished = 0;
    while (!Frontier.empty())
    {
        const P State = Frontier.back();
        Frontier.pop_back();
        if (!Reached.insert(State.Encode()).second) continue;
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode());
        Finished += State.Complete();
        unsigned On = 0;
        for (int I = 0; I < P::Layers; ++I)
        {
            assert((I < State.Height) == (State.Stack[I] >= 0));
            if (I < State.Height) { assert(!(On >> State.Stack[I] & 1u) && State.HasSeen(State.Stack[I])); On |= 1u << State.Stack[I]; }
        }
        assert(State.CellsOn() + 9 * (3 - State.Height) == P::Cells && State.Beneath() == (State.Height ? State.CellsOn() - 9 : 0));
        for (int K = 0; K < 9; ++K) assert((State.TopView(K) >= 0) == (State.Height > 0));
        if (State.Active)
        {
            assert(State.Can(A::Regroup, true) || State.Can(A::Divide, true));
            assert(State.Can(A::Regroup, true) == (State.Parts <= 2) && State.Can(A::Divide, true) == (State.Parts >= 2));
            if (State.Parts == 3 && State.Height > 0) assert(State.Can(Slide[State.Top()], true));
        }
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == State.Encode()); continue; }
            const bool Slid = A(Act) == A::SlideBed || A(Act) == A::SlideShore || A(Act) == A::SlideHill;
            if (Slid && Next.Height > State.Height) assert(State.Parts == 3 && State.HasSeen(P::LayerFor(A(Act))) && Next.Top() == P::LayerFor(A(Act)));
            if (Slid && Next.Height < State.Height) assert(State.Parts == 3 && State.Top() == P::LayerFor(A(Act)));
            if (Next.Assembled && !State.Assembled) assert(Slid && State.Height == 2 && State.Seen == 7u);
            if (Next.Revealed && !State.Revealed) assert(A(Act) == A::Reverse && State.Parts == 1 && State.Cube() && State.Stack[0] == P::Route);
            if (A(Act) == A::Reverse) assert(Next.Stack[0] == State.Stack[2] && Next.Stack[1] == State.Stack[1] && Next.Stack[2] == State.Stack[0]);
            if (Next.Lifted >= 0) assert(Next.Parts == 3 && !Next.OnModel(Next.Lifted));
            Frontier.push_back(Next);
        }
    }
    assert(Reached.size() > 400 && Finished > 100);

    // The scripted review's thirteen beats, with what it checks on the wall chart before each one,
    // and the save the game seeds to start a later chapter's review.
    {
        const A Beats[] = {A::Regroup, A::Divide, A::LiftBed, A::SlideBed, A::LiftShore, A::SlideShore, A::SlideShore, A::SlideShore,
            A::LiftHill, A::SlideHill, A::Divide, A::Regroup, A::Reverse};
        const int PathsBefore[] = {0, 0, 0, 0, 3, 3, 0, 3, 0, 0, 0, 0, 0, 3};
        P Film;
        assert(Film.Use(A::Begin, true));
        for (int Step = 0; Step <= 13; ++Step)
        {
            int Paths = 0;
            for (int K = 0; K < 9; ++K) Paths += Film.TopView(K) == int(C::Path);
            assert(Paths == PathsBefore[Step]);
            if (Step == 2) assert(!Film.Can(A::SlideBed, true) && !Film.Can(A::Reverse, true));
            if (Step == 6) assert(!Film.Can(A::SlideBed, true) && !Film.Can(A::LiftBed, true));
            if (Step == 9) assert(!Film.Assembled);
            if (Step == 10 || Step == 11) assert(!Film.Can(A::Reverse, true));
            if (Step == 12) assert(!Film.Revealed && Film.Assembled);
            if (Step < 13) assert(Film.Use(Beats[Step], true));
        }
        assert(Film.Complete() && Film.RouteShows() && Film.Parts == 1 && Film.CellsOn() == 27 && Film.LevelOf(P::Bed) == 2);
        P Seeded, Loaded;
        for (A Step : {A::Begin, A::Regroup, A::Divide, A::LiftBed, A::SlideBed, A::LiftShore, A::SlideShore, A::LiftHill, A::SlideHill,
                 A::Divide, A::Regroup, A::Reverse})
            assert(Seeded.Use(Step, true));
        assert(Seeded.Complete() && P::Decode(Seeded.Encode(), Loaded) && Loaded.Complete() && Loaded.Encode() == Film.Encode());
    }
    P Fresh, Read;
    assert(P::Decode(Fresh.Encode(), Read) && Read.Parts == 1 && Read.Height == 0 && !Read.Assembled);
    std::printf("Twenty-Seven inlet model: three Nines, a layer looked at before it goes on, a cube of 27 with nine on top, the route under any order, %zu save states passed.\n",
        Reached.size());
    return 0;
}
