#include "../Source/LoreCoast/CoastFortyFivePuzzle.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <set>
#include <utility>
#include <vector>

int main()
{
    using P = FCoastFortyFivePuzzle;
    using A = P::EAction;
    using M = P::EMiss;

    // Forty-Five's cells: four columns of nine are Thirty-Six's and the fifth column is Nine's, each in counting order.
    std::set<int> Big, Little;
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 45);
        const int Group = P::GroupForCell(Id, true), Index = P::IndexInGroup(Id), Column = Id % 5, Row = Id / 5;
        assert(Group == (Column == 4 ? 1 : 0));
        if (Group) { assert(Index == Row && Index < 9); Little.insert(Index); }
        else { assert(Index == Row * 4 + Column && Index < 36); Big.insert(Index); }
    }
    assert(Big.size() == 36 && Little.size() == 9);
    assert(P::GroupForCell(45, true) == -1 && P::GroupForCell(-1, false) == -1 && P::IndexInGroup(45) == -1);
    assert(P::Wide * P::Tall == P::Cells && P::Squares + P::Windows == P::Cells && P::Windows * P::SquaresPerWindow == P::Squares);

    // The route: each place one step from the last, both gates outside the map, five windows on it,
    // and no short cut between two trail windows that are not neighbours on the route.
    assert(P::Last == 6 && P::TrailWindows == 5 && !P::OnMap(P::Route[0]) && !P::OnMap(P::Route[P::Last]));
    for (int K = 0; K < P::Last; ++K)
    {
        const int DX = P::Route[K + 1].X - P::Route[K].X, DY = P::Route[K + 1].Y - P::Route[K].Y;
        assert(DX * DX + DY * DY == 1);
    }
    int OnTrail = 0, PerRow[3] = {0, 0, 0};
    for (int Y = 0; Y < 3; ++Y)
        for (int X = 0; X < 3; ++X)
        {
            const int Index = P::TrailIndex({X, Y});
            if (Index) { ++OnTrail; ++PerRow[Y]; assert(P::Same(P::Route[Index], {X, Y})); }
        }
    assert(OnTrail == 5 && PerRow[0] == 2 && PerRow[1] == 2 && PerRow[2] == 1);
    for (int I = 0; I <= P::Last; ++I)
        for (int J = I + 2; J <= P::Last; ++J)
        {
            const int DX = P::Route[I].X - P::Route[J].X, DY = P::Route[I].Y - P::Route[J].Y;
            assert(DX * DX + DY * DY != 1);
        }
    assert(P::Toward(A::North).Y == 1 && P::Toward(A::East).X == 1 && P::Toward(A::South).Y == -1 && P::Toward(A::West).X == -1);
    assert(P::IsStep(A::North) && P::IsStep(A::West) && !P::IsStep(A::OpenRow) && !P::IsStep(A::Regroup));

    P T;
    assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true));
    // Whole, Forty-Five can neither hold the map nor open a window nor walk.
    assert(!T.Can(A::HoldMap, true) && !T.Can(A::OpenRow, true) && !T.Can(A::North, true) && !T.MapOpen());
    assert(T.Use(A::Regroup, true) && T.Split && !T.MapOpen());
    // The windows need both the flat map and Nine at the cord.
    assert(!T.Can(A::OpenRow, true) && !T.Can(A::North, true));
    assert(T.Use(A::ToWindows, true) && !T.Can(A::OpenRow, true));
    assert(T.Use(A::HoldMap, true) && T.Flat() && T.MapOpen() && T.Can(A::OpenRow, true));
    // A step onto a closed window, or off the map, is not taken.
    assert(T.Use(A::North, true) && T.Step == 0 && T.Missed() == M::Closed);
    assert(T.Use(A::East, true) && T.Step == 0 && T.Missed() == M::OffMap);
    assert(T.Use(A::OpenRow, true) && T.Opened == 1 && T.OpenWindows() == 3 && T.TrailShowing() == 2 && T.Missed() == M::None);
    assert(T.Use(A::North, true) && T.Step == 1 && T.Missed() == M::None);
    assert(T.Use(A::West, true) && T.Step == 1 && T.Missed() == M::OffMap);
    assert(T.Use(A::North, true) && T.Step == 1 && T.Missed() == M::Closed);    // the second row is not open yet
    assert(T.Use(A::East, true) && T.Step == 2 && T.Walked() == 2);
    assert(T.Use(A::East, true) && T.Step == 2 && T.Missed() == M::NoTrail);    // an open window without the trail
    assert(!T.WayOpen() && T.Use(A::North, true) && T.Step == 2 && T.Missed() == M::Closed);
    // A step back is always possible, and the map folds when Thirty-Six lets go.
    assert(T.Use(A::West, true) && T.Step == 1 && T.Use(A::East, true) && T.Step == 2);
    assert(T.Use(A::HoldMap, true) && !T.MapOpen() && !T.Can(A::North, true) && !T.Can(A::OpenRow, true) && T.Use(A::HoldMap, true));
    assert(T.Use(A::OpenRow, true) && T.TrailShowing() == 4 && T.WayOpen());
    assert(T.Use(A::North, true) && T.Step == 3 && T.Use(A::North, true) && T.Step == 3 && T.Missed() == M::Closed);
    assert(T.Use(A::West, true) && T.Step == 3 && T.Missed() == M::NoTrail);
    assert(T.Use(A::East, true) && T.Step == 4);
    // Rejoining early compares nothing. The map folds, and the open windows and the walker's place are kept.
    assert(T.Use(A::Regroup, true) && !T.Split && !T.Compared && !T.MapOpen() && T.Opened == 2 && T.Step == 4);
    assert(T.Use(A::Regroup, true) && T.Use(A::HoldMap, true) && T.Use(A::ToWindows, true));
    assert(T.Use(A::OpenRow, true) && T.Opened == 3 && T.OpenWindows() == 9 && T.TrailShowing() == 5 && !T.Can(A::OpenRow, true));
    assert(T.Use(A::North, true) && T.Step == 5 && !T.Through() && T.Walked() == 5);
    assert(T.Use(A::North, true) && T.Step == 6 && T.Through() && T.Walked() == 5);
    assert(T.Use(A::North, true) && T.Step == 6 && T.Missed() == M::OffMap);
    // Whole again, Forty-Five compares the walked route with the opened map and keeps the map open.
    assert(!T.Complete() && T.Use(A::Regroup, true) && T.Compared && T.Complete() && T.MapOpen() && T.Missed() == M::None);

    P Read;
    assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Complete() && Read.Missed() == M::None);
    auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[0] = '3'; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[3] |= 32; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[4] = 4; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[5] = 7; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[7] = 1; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[3] |= 4; assert(!P::Decode(Bad, Read));                           // the map held without a split
    Bad = T.Encode(); Bad[4] = 2; assert(!P::Decode(Bad, Read));                            // through the gate with a row still closed
    Bad = T.Encode(); Bad[3] &= ~16; assert(!P::Decode(Bad, Read));                         // whole and through the gate, yet not compared
    Bad = T.Encode(); Bad[4] = 2; Bad[5] = 4; assert(!P::Decode(Bad, Read));                // compared with a row still closed
    Bad = T.Encode(); Bad[3] &= ~16; Bad[4] = 1; Bad[5] = 3; assert(!P::Decode(Bad, Read)); // the walker on a closed window
    Bad = T.Encode(); Bad[3] &= ~16; Bad[4] = 1; Bad[5] = 2; assert(P::Decode(Bad, Read) && Read.Step == 2 && Read.Opened == 1);

    // The map stays compared when Forty-Five splits and the walker goes back.
    assert(T.Use(A::Regroup, true) && !T.MapOpen() && T.Use(A::HoldMap, true) && T.MapOpen());
    assert(T.Use(A::South, true) && T.Step == 5 && T.Use(A::South, true) && T.Step == 4 && T.Complete());
    assert(T.Use(A::Regroup, true) && T.Complete() && T.MapOpen());

    // The shortest way through, Thirty-Six first: thirteen actions.
    P Quick;
    for (A Act : {A::Begin, A::Regroup, A::HoldMap, A::ToWindows, A::OpenRow, A::North, A::East, A::OpenRow, A::North, A::East,
                  A::OpenRow, A::North, A::North})
        assert(Quick.Use(Act, true) && Quick.Missed() == M::None && !Quick.Complete());
    assert(Quick.Through() && Quick.Use(A::Regroup, true) && Quick.Complete());

    // Every reachable state survives the save record. A step that was not taken is part of the state but not of the save.
    std::set<std::pair<P::FRecord, M>> Reached;
    std::set<P::FRecord> Saves;
    std::vector<P> Frontier{P{}};
    int Complete = 0;
    while (!Frontier.empty())
    {
        const P State = Frontier.back();
        Frontier.pop_back();
        if (!Reached.insert({State.Encode(), State.Missed()}).second) continue;
        if (Saves.insert(State.Encode()).second && State.Complete()) ++Complete;
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode() && Copy.Missed() == M::None);
        assert(State.Opened >= 0 && State.Opened <= 3 && State.Step >= 0 && State.Step <= P::Last);
        if (State.Step > 0 && State.Step < P::Last) assert(State.IsOpen(State.Where()));
        if (State.Compared || State.Through()) assert(State.Opened == 3);
        if (!State.Split) assert(!State.Hold[0] && !State.Hold[1]);
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == State.Encode()); continue; }
            if (P::IsStep(A(Act)))
            {
                // A step that is not taken changes nothing but the reason. A taken step moves one place along the route.
                assert(State.Flat());
                if (Next.Missed() != M::None) assert(Next.Encode() == State.Encode());
                else assert(Next.Step - State.Step == 1 || Next.Step - State.Step == -1);
            }
            else assert(Next.Missed() == M::None && Next.Step == State.Step);
            if (Next.Opened != State.Opened)
                assert(A(Act) == A::OpenRow && State.Flat() && State.Hold[1] && Next.Opened == State.Opened + 1);
            if (Next.Compared && !State.Compared) assert(A(Act) == A::Regroup && State.Split && State.Through() && State.Opened == 3);
            if (State.Compared) assert(Next.Compared);
            Frontier.push_back(Next);
        }
    }
    // Sixteen ways the windows and the walker can stand, five ways the cast can, in and out of the visit; the
    // whole cast with a finished walk is always compared; and thirty-five more once the route has been compared.
    assert(Saves.size() == 228 && Complete == 70 && Reached.size() > Saves.size());
    P Fresh;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.Split && Read.Opened == 0 && Read.Step == 0);
    std::printf("Forty-Five paper forest: Thirty-Six holds the map flat, Nine opens nine windows in three rows, the walker keeps to the marked trail, a step off it is not taken and says why, %zu save states passed.\n",
        Saves.size());
    return 0;
}
