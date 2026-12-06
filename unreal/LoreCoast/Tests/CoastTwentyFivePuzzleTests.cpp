#include "../Source/LoreCoast/CoastTwentyFivePuzzle.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <utility>
#include <vector>

int main()
{
    using P = FCoastTwentyFivePuzzle;
    using A = P::EAction;
    using D = P::EDetail;
    using S = P::ESound;

    // Twenty-Five's twenty-five cells: the left four columns leave as Twenty in Twenty's own order,
    // the right column as Five from the floor up, every cell accounted for.
    unsigned Twenty = 0, Five = 0;
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 25);
        const int G = P::GroupForCell(Id, true), K = P::IndexInGroup(Id);
        assert((G == 5) == (Id % 5 == 4) && (G == 5 || G == 20));
        if (G == 5)
        {
            assert(K == Id / 5 && !(Five & (1u << K)));
            Five |= 1u << K;
        }
        else
        {
            assert(K >= 0 && K < 20 && K % 4 == Id % 5 && K / 4 == Id / 5 && !(Twenty & (1u << K)));
            Twenty |= 1u << K;
        }
    }
    assert(Twenty == (1u << 20) - 1 && Five == 31);
    assert(P::GroupForCell(25, true) == -1 && P::GroupForCell(-1, false) == -1 && P::IndexInGroup(25) == -1);

    // The panel's twenty-five places: one window in every row and in every column, and four lots
    // of five tiles around them, one tile of each lot in every row.
    unsigned Places = 0, WindowColumns = 0;
    for (int Row = 0; Row < P::Side; ++Row)
    {
        const int W = P::WindowColumn(Row);
        assert(W >= 0 && W < P::Side && !(WindowColumns & (1u << W)));
        WindowColumns |= 1u << W;
        Places |= 1u << (Row * P::Side + W);
    }
    for (int Lot = 0; Lot < P::Lots; ++Lot)
        for (int Row = 0; Row < P::Side; ++Row)
        {
            const int C = P::TileColumn(Lot, Row);
            assert(C >= 0 && C < P::Side && C != P::WindowColumn(Row) && !(Places & (1u << (Row * P::Side + C))));
            Places |= 1u << (Row * P::Side + C);
        }
    assert(Places == (1u << 25) - 1 && WindowColumns == 31);
    assert(P::Lots * P::PerLot == P::Tiles && P::Tiles + P::Windows == P::Cells && P::Side * P::Side == P::Cells);

    P T;
    assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true) && !T.Can(A::Begin, true));
    // Whole, Twenty-Five has no free hands for tiles or windows, and an empty panel has nothing to play.
    assert(!T.Can(A::Lay, true) && !T.Can(A::Ferry, true) && !T.Can(A::Attach, true) && !T.Can(A::Play, true));
    assert(T.Use(A::Regroup, true) && T.Split && T.Cursor == 0);
    // The windows wait for the story around them: no shadow and no cue before all twenty tiles.
    assert(!T.Can(A::Ferry, true) && !T.Can(A::Attach, true) && !T.Can(A::NextWindow, true) && !T.Can(A::Lift, true));
    for (int Lot = 1; Lot <= 4; ++Lot)
    {
        assert(T.Use(A::Lay, true) && T.TilesLaid() == 5 * Lot && T.Tiled() == (Lot == 4) && T.Filled() == 5 * Lot);
        assert(T.Can(A::Gull, true) == (Lot == 4) && T.Can(A::Attach, true) == (Lot == 4));
    }
    // Five, ten, fifteen, twenty; a lot can come off again while every window is empty.
    assert(!T.Can(A::Lay, true) && T.Use(A::Lift, true) && T.TilesLaid() == 15 && !T.Can(A::Ferry, true));
    assert(T.Use(A::Lay, true) && T.TilesLaid() == 20);
    // Rejoining around an unfinished panel is allowed and plays nothing.
    assert(T.Use(A::Regroup, true) && !T.Played && !T.Can(A::Play, true) && T.Use(A::Regroup, true) && T.Cursor == 0);

    // The Explorer can change a shadow as often as they like; Five waits at the window for its cue.
    assert(T.Use(A::Gull, true) && !T.Can(A::Gull, true) && T.Use(A::Ferry, true) && T.Detail[0] == D::Ferry && T.Cursor == 0);
    assert(!T.Can(A::NextWindow, true) && !T.Can(A::Lift, true) && !T.Can(A::PreviousWindow, true));
    // The Navigator's cue is the window's own slot of the offered phrase, and it sends Five on.
    assert(T.Use(A::Attach, true) && T.Attached[0] && T.Cue[0] == S::Knock && T.Cursor == 1 && T.DressedCount() == 1);
    // The cue can come first: a rest is a cue too, and then the shadow finishes the window.
    assert(T.Use(A::Attach, true) && T.Attached[1] && T.Cue[1] == S::Rest && T.Cursor == 1 && !T.Can(A::Attach, true));
    assert(!T.Can(A::NextWindow, true) && T.Use(A::Lantern, true) && T.Cursor == 2 && T.Filled() == 22);
    // Going back changes a shadow without touching its cue, and Five cannot skip an unfinished window.
    assert(T.Use(A::PreviousWindow, true) && T.Use(A::PreviousWindow, true) && !T.Can(A::PreviousWindow, true));
    assert(T.Use(A::Lantern, true) && T.Detail[0] == D::Lantern && T.Cue[0] == S::Knock && T.Cursor == 0 && T.Use(A::Ferry, true));
    assert(T.Use(A::NextWindow, true) && T.Use(A::NextWindow, true) && T.Cursor == 2 && !T.Can(A::NextWindow, true));
    assert(T.Use(A::Gull, true) && T.Cursor == 2 && T.Use(A::Attach, true) && T.Cue[2] == S::Slap && T.Cursor == 3);
    assert(T.Use(A::Lantern, true) && T.Use(A::Attach, true) && T.Cue[3] == S::Rest && T.Cursor == 4);
    assert(T.Use(A::Ferry, true) && !T.Ready() && T.Use(A::Attach, true) && T.Cursor == 4 && T.Ready() && T.Filled() == 25);
    // Only the whole Twenty-Five reads the panel: 20 + 5 = 25.
    assert(!T.Can(A::Play, true) && !T.Played && !T.Complete() && !T.Can(A::Lay, true) && !T.Can(A::Lift, true));
    assert(T.Use(A::Regroup, true) && !T.Split && T.Played && T.Complete() && T.Cursor == 0 && T.Use(A::Play, true));
    assert(T.Cue == P::Fallback() && T.Detail == (std::array<D, 5>{D::Ferry, D::Lantern, D::Gull, D::Lantern, D::Ferry}));

    P Read;
    assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Complete() && Read.Cue == T.Cue);
    auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[3] |= 8; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[4] = 5; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[4] = 3; assert(!P::Decode(Bad, Read));       // dressed windows without all twenty tiles
    Bad = T.Encode(); Bad[5] = 1; assert(!P::Decode(Bad, Read));       // Five at a window while Twenty-Five is whole
    Bad = T.Encode(); Bad[5] = 5; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[6] &= ~3; assert(!P::Decode(Bad, Read));     // the first window bare, later ones dressed
    Bad = T.Encode(); Bad[7] = 4; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[9] = 4; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[10] &= ~1; assert(!P::Decode(Bad, Read));    // a cue without its attaching
    Bad = T.Encode(); Bad[10] |= 32; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[11] = 1; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[3] &= ~4; assert(!P::Decode(Bad, Read));     // whole around a finished panel, yet never played

    // Later edits: each sibling changes their own part, and the other's part stays.
    assert(T.Use(A::Regroup, true) && T.Split && T.Cursor == 4 && T.Played && !T.Can(A::Lift, true) && !T.Can(A::Lay, true));
    const auto Cues = T.Cue;
    assert(T.Use(A::Gull, true) && T.Detail[4] == D::Gull && T.Cue == Cues && T.Cursor == 4 && T.Ready());
    const auto Shadows = T.Detail;
    // Something that is not a kept phrase is not offered.
    T.Offer(P::FPhrase{S::Knock, S::Knock, S::Knock, S::Knock, S::Knock});
    assert(T.Offered == P::Fallback() && !T.Can(A::Attach, true));
    // Nine's bench keeps a new phrase: the Navigator can refresh the cue of a window whose slot changed.
    const P::FPhrase Other{S::Knock, S::Rest, S::Slap, S::Reply, S::Reply};
    assert(FCoastNinePuzzle::Complete(Other));
    T.Offer(Other);
    assert(T.Offered == Other && !T.Can(A::Attach, true) && T.Use(A::PreviousWindow, true) && T.Use(A::Attach, true));
    assert(T.Cue[3] == S::Reply && T.Detail == Shadows && T.Cursor == 3 && !T.Can(A::Attach, true) && T.Ready() && T.Played);
    assert(T.Use(A::Regroup, true) && T.Can(A::Play, true) && P::Decode(T.Encode(), Read) && Read.Cue == T.Cue);
    // The offered phrase belongs to Nine's bench and is not part of this save.
    assert(Read.Offered == P::Fallback());

    // Every reachable state survives the save record, whichever of the two kept phrases Nine's bench offers.
    const P::FPhrase Offers[2] = {P::Fallback(), Other};
    std::set<std::pair<P::FRecord, int>> Reached;
    std::set<P::FRecord> Saves;
    std::vector<std::pair<P, int>> Frontier{{P{}, 0}};
    while (!Frontier.empty())
    {
        const P State = Frontier.back().first;
        const int Kept = Frontier.back().second;
        Frontier.pop_back();
        if (!Reached.insert({State.Encode(), Kept}).second) continue;
        Saves.insert(State.Encode());
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode());
        // Twenty-five places in all; shadows and cues only around twenty tiles; windows finished in order.
        assert(State.Filled() >= 0 && State.Filled() <= P::Cells && (State.Tiled() || (State.Bare() && State.Cursor == 0)));
        assert(State.Cursor <= State.DressedCount() && (State.Split || State.Cursor == 0));
        assert(State.Played ? State.Ready() : (State.Split || !State.Ready()));
        assert(State.Complete() == State.Played && State.Offered == Offers[Kept]);
        for (int W = 0; W < P::Windows; ++W)
            assert(State.Attached[W] ? (State.Cue[W] == Offers[0][W] || State.Cue[W] == Offers[1][W]) : State.Cue[W] == S::Rest);
        // An unfinished panel always has a next step for the window Five is visiting.
        if (State.Active && State.Split && State.Tiled() && !State.Ready())
            assert(State.Dressed(State.Cursor) ? State.Can(A::NextWindow, true) :
                (State.Detail[State.Cursor] == D::None || State.Can(A::Attach, true)));
        if (State.Active && State.Split && !State.Tiled()) assert(State.Can(A::Lay, true));
        for (int Next = 0; Next < 2; ++Next)
        {
            P Visit = State;
            Visit.Offer(Offers[Next]);
            assert(Visit.Encode() == State.Encode());
            Frontier.push_back({Visit, Next});
        }
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == State.Encode()); continue; }
            // A played panel stays played, and only lifting a lot takes anything off the panel.
            assert((!State.Played || Next.Played) && (A(Act) == A::Lift || Next.Filled() >= State.Filled()));
            if (A(Act) == A::Lay || A(Act) == A::Lift) assert(Next.Bare() && Next.Laid == State.Laid + (A(Act) == A::Lay ? 1 : -1));
            else assert(Next.Laid == State.Laid);
            // The Explorer's shadows and the Navigator's cues never erase each other.
            if (A(Act) == A::Ferry || A(Act) == A::Lantern || A(Act) == A::Gull)
                assert(Next.Cue == State.Cue && Next.Attached == State.Attached && Next.Detail[State.Cursor] == P::DetailFor(A(Act)));
            else assert(Next.Detail == State.Detail);
            if (A(Act) == A::Attach) assert(Next.Attached[State.Cursor] && Next.Cue[State.Cursor] == State.Offered[State.Cursor]);
            else assert(Next.Cue == State.Cue && Next.Attached == State.Attached);
            for (int W = 0; W < P::Windows; ++W)
                if (W != State.Cursor) assert(Next.Detail[W] == State.Detail[W] && Next.Cue[W] == State.Cue[W] && Next.Attached[W] == State.Attached[W]);
            if (A(Act) == A::Play) assert(!State.Split && State.Ready() && Next.Encode() == State.Encode());
            Frontier.push_back({Next, Kept});
        }
    }
    assert(Saves.size() > 10000 && Reached.size() > Saves.size());
    P Fresh;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.Active && !Read.Split && Read.Bare() && Read.Laid == 0);
    std::printf("Twenty-Five story panel: 20 + 5 cells, four lots of five tiles around five windows, shadows and cues kept apart, "
        "%zu save states (%zu with either offered phrase) passed.\n", Saves.size(), Reached.size());
    return 0;
}
