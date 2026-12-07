#include "../Source/LoreCoast/CoastThirtyFourPuzzle.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>

int main()
{
    using P = FCoastThirtyFourPuzzle;
    using A = P::EAction;
    static_assert(P::RingsBefore(P::Marks) == P::Rings && 2 * P::Group == P::Cells && P::Marks == P::Group);
    static_assert(P::Agreement(P::Source, P::Source) == P::Marks && P::Agreement(P::FoundWest, P::FoundEast) == 14);

    // Thirty-Four's cells: whole, then two Seventeens, every cell accounted for. A cell keeps its
    // row, and only the two middle green cells change column, by one step.
    unsigned Seen[2]{};
    int Moved = 0;
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == P::Cells);
        const int G = P::GroupForCell(Id, true), J = P::IndexInGroup(Id);
        assert((G == 0 || G == 1) && J >= 0 && J < P::Group && !(Seen[G] >> J & 1u));
        Seen[G] |= 1u << J;
        const int Row = Id / 6, Column = Id % 6, PartColumn = 3 * G + J % 3;
        assert(J / 3 == Row && PartColumn >= Column && PartColumn - Column <= 1);
        Moved += PartColumn != Column;
        // The white cells never change place; the west Seventeen's green cells stay where they are too.
        if (Id < 30 || G == P::West) assert(PartColumn == Column);
    }
    assert(Seen[0] == (1u << 17) - 1 && Seen[1] == (1u << 17) - 1 && Moved == 2);
    assert(P::GroupForCell(34, true) == -1 && P::GroupForCell(-1, false) == -1 && P::IndexInGroup(34) == -1);

    // The bell and the dishes. Aimed at the bell a dish hears all ten rings; every buoy off costs
    // one ring, from the end for the west dish and from the beginning for the east dish.
    int Rings = 0;
    for (int Mark = 0; Mark < P::Marks; ++Mark) Rings += P::Rang(Mark);
    assert(Rings == 10 && P::Rang(0) && !P::Rang(1) && P::Rang(2) && P::Rang(3) && !P::Rang(4) && !P::Rang(16));
    for (int Buoy = 0; Buoy < P::Buoys; ++Buoy)
    {
        const int Lost = P::Off(Buoy);
        assert(Lost == (Buoy <= 3 ? 3 - Buoy : 1));
        int Heard[2]{};
        for (int Mark = 0; Mark < P::Marks; ++Mark)
            for (int Dish = 0; Dish < 2; ++Dish)
            {
                const bool Hears = P::Hears(Dish, Buoy, Mark);
                // A dish never draws a ring the bell did not make.
                assert(!Hears || P::Rang(Mark));
                Heard[Dish] += Hears;
                if (P::Rang(Mark))
                    assert(Hears == (Dish == P::West ? P::RingsBefore(Mark) < 10 - Lost : P::RingsBefore(Mark) >= Lost));
            }
        assert(Heard[0] == 10 - Lost && Heard[1] == 10 - Lost);
        for (int Other = 0; Other < P::Buoys; ++Other)
        {
            // Every lost ring is a mark where the traces differ, so only the bell gives seventeen.
            assert(P::Agreement(Buoy, Other) == 17 - Lost - P::Off(Other));
            assert((P::Agreement(Buoy, Other) == 17) == (Buoy == P::Source && Other == P::Source));
        }
    }
    // Two dishes on the same wrong buoy still disagree.
    assert(P::Agreement(2, 2) == 15 && P::Agreement(4, 4) == 15 && P::Agreement(0, 0) == 11);

    P Game;
    assert(!Game.Can(A::Begin, false) && !Game.Can(A::Regroup, true) && Game.Use(A::Begin, true) && Game.Active);
    assert(Game.Aim[P::West] == 1 && Game.Aim[P::East] == 2 && !Game.Complete());
    // Whole, Thirty-Four cannot crew a dish, turn one, record or compare.
    assert(!Game.Can(A::WestDish, true) && !Game.Can(A::EastFarther, true) && !Game.Can(A::Record, true) && !Game.Can(A::Compare, true));
    for (int Mark = 0; Mark < P::Marks; ++Mark) assert(!Game.Shown(P::West, Mark) && !Game.Shown(P::East, Mark));
    assert(Game.Use(A::Regroup, true) && Game.Split);
    // A dish turns only with its own Seventeen listening at it.
    assert(!Game.Can(A::WestFarther, true) && !Game.Can(A::EastNearer, true) && !Game.Drawing(P::West));
    assert(Game.Use(A::WestDish, true) && Game.AtDish[P::West] && Game.Drawing(P::West) && !Game.Drawing(P::East));
    assert(Game.Can(A::WestFarther, true) && Game.Can(A::WestNearer, true) && !Game.Can(A::EastFarther, true) && !Game.BothListening());
    // The west dish is two buoys off: it draws eight rings and loses the last two.
    int Drawn = 0;
    for (int Mark = 0; Mark < P::Marks; ++Mark) Drawn += Game.Shown(P::West, Mark);
    assert(Drawn == 8 && !Game.Shown(P::West, 13) && !Game.Shown(P::West, 15) && Game.Shown(P::West, 12));
    assert(Game.Use(A::EastDish, true) && Game.BothListening() && Game.Agree() == 14 && !Game.Matched() && !Game.Can(A::Record, true));
    // The east dish is one buoy off: it loses the first ring.
    assert(!Game.Shown(P::East, 0) && Game.Shown(P::East, 2));
    assert(Game.Use(A::WestFarther, true) && Game.Agree() == 15 && Game.Use(A::WestFarther, true) && Game.Agree() == 16);
    for (int Mark = 0; Mark < P::Marks; ++Mark) assert(Game.Shown(P::West, Mark) == P::Rang(Mark));
    // A turn the wrong way costs a mark and can be taken back.
    assert(Game.Use(A::EastNearer, true) && Game.Agree() == 15 && !Game.Can(A::Record, true));
    assert(Game.Use(A::EastFarther, true) && Game.Agree() == 16 && Game.Use(A::EastFarther, true) && Game.Agree() == 17 && Game.Matched());
    // Leaving a dish stops its trace; nothing can be recorded with one listener.
    assert(Game.Use(A::EastDish, true) && !Game.Matched() && !Game.Can(A::Record, true) && !Game.Shown(P::East, 2));
    assert(Game.Use(A::EastDish, true) && Game.Matched());
    assert(!Game.Can(A::Compare, true) && Game.Use(A::Record, true) && Game.Recorded && !Game.Can(A::Record, true) && !Game.Complete());
    // The recording is compared by Thirty-Four, not by a Seventeen.
    assert(!Game.Can(A::Compare, true) && Game.Use(A::Regroup, true) && !Game.Split && !Game.AtDish[0] && !Game.AtDish[1]);
    for (int Mark = 0; Mark < P::Marks; ++Mark) assert(Game.Shown(P::West, Mark) == P::Rang(Mark) && Game.Shown(P::East, Mark) == P::Rang(Mark));
    assert(Game.Use(A::Compare, true) && Game.Compared && Game.Complete() && Game.Can(A::Compare, true));
    // The dishes can be revisited and turned again; the recording stays.
    assert(Game.Use(A::Regroup, true) && Game.Use(A::WestDish, true) && Game.Use(A::WestNearer, true) && Game.Aim[P::West] == 2 && Game.Complete());
    assert(Game.Use(A::Regroup, true) && Game.Aim[P::West] == 2 && Game.Complete() && Game.Shown(P::West, 15));
    const auto Record = Game.Encode();
    P Loaded;
    assert(P::Decode(Record, Loaded) && Loaded.Encode() == Record && Loaded.Complete() && Loaded.Aim[P::West] == 2);
    assert(Game.Use(A::Back, true) && !Game.Active && !Game.Can(A::Compare, true) && Game.Use(A::Begin, true) && Game.Complete());

    // A dish stops at the first and the last buoy.
    P Ends;
    assert(Ends.Use(A::Begin, true) && Ends.Use(A::Regroup, true) && Ends.Use(A::WestDish, true) && Ends.Use(A::EastDish, true));
    assert(Ends.Use(A::WestNearer, true) && Ends.Aim[P::West] == 0 && !Ends.Can(A::WestNearer, true) && Ends.Can(A::WestFarther, true));
    assert(Ends.Use(A::EastFarther, true) && Ends.Use(A::EastFarther, true) && Ends.Aim[P::East] == 4 && !Ends.Can(A::EastFarther, true));
    assert(Ends.Agree() == 17 - 3 - 1);

    // Records that no play can write are refused.
    auto Bad = Record;
    Bad[2] = 2; assert(!P::Decode(Bad, Loaded));
    Bad = Record; Bad[0] = 'X'; assert(!P::Decode(Bad, Loaded));
    Bad = Record; Bad[3] = 64; assert(!P::Decode(Bad, Loaded));
    Bad = Record; Bad[4] = 5; assert(!P::Decode(Bad, Loaded));
    Bad = Record; Bad[5] = 9; assert(!P::Decode(Bad, Loaded));
    Bad = Record; Bad[6] = 1; assert(!P::Decode(Bad, Loaded));
    Bad = Record; Bad[3] = 1 | 16; assert(!P::Decode(Bad, Loaded));          // a listener without a split
    Bad = Record; Bad[3] = 1 | 8; assert(!P::Decode(Bad, Loaded));           // compared with nothing recorded
    assert(Loaded.Encode() == Record);

    // Every state any play can reach saves, loads and saves again to the same record.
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
        assert(State.Aim[0] >= 0 && State.Aim[0] < P::Buoys && State.Aim[1] >= 0 && State.Aim[1] < P::Buoys);
        assert(State.Split || (!State.AtDish[0] && !State.AtDish[1]));
        assert(!State.Compared || State.Recorded);
        assert(State.Matched() == (State.BothListening() && State.Aim[0] == P::Source && State.Aim[1] == P::Source));
        for (int Dish = 0; Dish < 2; ++Dish)
            for (int Mark = 0; Mark < P::Marks; ++Mark)
            {
                // The board never draws a ring the bell did not make, and draws nothing for a dish nobody listens at.
                assert(!State.Shown(Dish, Mark) || (P::Rang(Mark) && State.Drawing(Dish)));
                if (!State.Split && State.Recorded) assert(State.Shown(Dish, Mark) == P::Rang(Mark));
            }
        // Splitting and rejoining are always possible, so no state is a dead end.
        if (State.Active) assert(State.Can(A::Regroup, true) && State.Can(A::Back, true));
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == State.Encode()); continue; }
            if (Next.Recorded && !State.Recorded) assert(A(Act) == A::Record && State.Matched() && State.Agree() == 17);
            if (Next.Compared && !State.Compared) assert(A(Act) == A::Compare && !State.Split && State.Recorded);
            if (Next.Aim != State.Aim)
            {
                const int Dish = P::DishFor(A(Act));
                assert(State.Split && State.AtDish[Dish] && Next.Aim[1 - Dish] == State.Aim[1 - Dish]);
                assert(Next.Aim[Dish] - State.Aim[Dish] == P::StepFor(A(Act)));
                // One buoy nearer the bell wins one mark, one buoy away loses one.
                assert(Next.Agree() - State.Agree() == P::Off(State.Aim[Dish]) - P::Off(Next.Aim[Dish]));
            }
            Frontier.push_back(Next);
        }
    }
    // Every record the loader accepts is a state some play can reach, and the other way round.
    std::size_t Accepted = 0;
    for (int Flags = 0; Flags < 256; ++Flags)
        for (int W = 0; W < 8; ++W)
            for (int E = 0; E < 8; ++E)
            {
                P Any;
                const P::FRecord Bytes{'T', 'F', 1, std::uint8_t(Flags), std::uint8_t(W), std::uint8_t(E), 0, 0};
                if (!P::Decode(Bytes, Any)) continue;
                ++Accepted;
                assert(Reached.count(Bytes) == 1);
            }
    assert(Accepted == Reached.size() && Reached.size() == 750 && Finished == 250);

    // The scripted review's eleven beats with what it expects on the board before each one and after
    // the last, every refusal it checks, and the save the game seeds to start a later chapter's review.
    {
        const A Beats[] = {A::Regroup, A::WestDish, A::EastDish, A::WestFarther, A::WestFarther, A::EastNearer, A::EastFarther,
            A::EastFarther, A::Record, A::Regroup, A::Compare};
        const int AgreeBefore[] = {14, 14, 14, 14, 15, 16, 15, 16, 17, 17, 17, 17};
        const int WestBars[] = {0, 0, 8, 8, 9, 10, 10, 10, 10, 10, 10, 10};
        const int EastBars[] = {0, 0, 0, 9, 9, 9, 8, 9, 10, 10, 10, 10};
        P Film;
        assert(Film.Use(A::Begin, true));
        for (int Step = 0; Step <= 11; ++Step)
        {
            int Bars[2]{};
            for (int Dish = 0; Dish < 2; ++Dish)
                for (int Mark = 0; Mark < P::Marks; ++Mark) Bars[Dish] += Film.Shown(Dish, Mark);
            assert(Bars[0] == WestBars[Step] && Bars[1] == EastBars[Step]);
            assert(Film.Agree() == AgreeBefore[Step]);
            // A beam shows, and a row draws, exactly while a Seventeen listens at that dish.
            for (int Dish = 0; Dish < 2; ++Dish) assert(Film.Drawing(Dish) == (Film.Split ? Film.AtDish[Dish] : Film.Recorded));
            if (Step == 0)
                assert(!Film.Can(A::WestDish, true) && !Film.Can(A::EastDish, true) && !Film.Can(A::WestFarther, true) &&
                       !Film.Can(A::Record, true) && !Film.Can(A::Compare, true));
            if (Step == 1) assert(!Film.Can(A::WestFarther, true) && !Film.Can(A::EastFarther, true) && !Film.Can(A::Record, true));
            if (Step == 2)
                assert(!Film.Can(A::EastFarther, true) && !Film.Can(A::EastNearer, true) && !Film.Can(A::Record, true) && !Film.BothListening());
            if (Step >= 3 && Step <= 7) assert(!Film.Can(A::Record, true) && !Film.Matched());
            if (Step == 8) assert(Film.Matched() && !Film.Can(A::Compare, true) && !Film.Recorded);
            if (Step == 9) assert(Film.Recorded && !Film.Can(A::Compare, true) && !Film.Can(A::Record, true));
            if (Step == 10) assert(!Film.Split && !Film.Compared && !Film.Complete());
            if (Step < 11)
            {
                assert(Film.Can(Beats[Step], true));
                assert(Film.Use(Beats[Step], true));
            }
        }
        assert(Film.Complete() && !Film.Split && Film.Aim[0] == P::Source && Film.Aim[1] == P::Source);
        P Seeded;
        for (A Step : {A::Begin, A::Regroup, A::WestDish, A::EastDish, A::WestFarther, A::WestFarther, A::EastFarther, A::Record,
                 A::Regroup, A::Compare})
            assert(Seeded.Use(Step, true));
        assert(Seeded.Complete() && P::Decode(Seeded.Encode(), Loaded) && Loaded.Complete() && Loaded.Encode() == Film.Encode());
    }
    std::printf("Thirty-Four listening dishes: two Seventeens, traces that agree on all 17 marks only at the bell, a recording compared by Thirty-Four, %zu save states passed.\n",
        Reached.size());
    return 0;
}
