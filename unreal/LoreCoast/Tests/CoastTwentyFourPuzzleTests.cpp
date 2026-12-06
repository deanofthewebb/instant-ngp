#include "../Source/LoreCoast/CoastTwentyFourPuzzle.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
#include <vector>

int main()
{
    using P = FCoastTwentyFourPuzzle;
    using A = P::EAction;
    using S = P::EShape;
    using M = P::EMisfit;

    // Twenty-Four's twenty-four cells: the left two columns and the right two each leave as one Twelve,
    // in Twelve's own two-column order, every cell accounted for.
    unsigned Seen[2]{};
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 24);
        const int G = P::GroupForCell(Id, true), K = P::IndexInGroup(Id);
        assert((G == 0 || G == 1) && K >= 0 && K < 12 && !(Seen[G] & (1u << K)));
        assert(G == (Id % 4) / 2 && K % 2 == Id % 2 && K / 2 == Id / 4);
        Seen[G] |= 1u << K;
    }
    assert(Seen[0] == 4095 && Seen[1] == 4095 && P::GroupForCell(24, true) == -1 && P::IndexInGroup(-1) == -1);

    // The same twenty-four cells fill each of the four outlines exactly: every column of every row, once.
    const int Sizes[4][2] = {{4, 6}, {6, 4}, {3, 8}, {8, 3}};
    for (int Shape = 0; Shape < P::Shapes; ++Shape)
    {
        const S Outline = S(Shape);
        assert(P::Wide(Outline) == Sizes[Shape][0] && P::Tall(Outline) == Sizes[Shape][1] && P::Wide(Outline) * P::Tall(Outline) == 24);
        unsigned Filled = 0;
        for (int Id = 0; Id < P::Cells; ++Id)
        {
            const int C = P::Column(Id, Outline), R = P::Row(Id, Outline);
            assert(C >= 0 && C < P::Wide(Outline) && R >= 0 && R < P::Tall(Outline));
            const unsigned Bit = 1u << (R * P::Wide(Outline) + C);
            assert(!(Filled & Bit));
            Filled |= Bit;
        }
        assert(Filled == (1u << 24) - 1 && P::Column(24, Outline) == -1 && P::Row(-1, Outline) == -1);
        // No outline of the whole Twenty-Four is narrow enough for the side passage; a Twelve is.
        assert(P::Wide(Outline) > P::PassageWide);
    }
    assert(P::TwelveWide <= P::PassageWide && 2 * P::TwelveWide * P::TwelveTall == P::Cells);

    // Each door takes exactly one outline: 6 by 4 through the wide hatch and 3 by 8 through the tall door.
    assert(P::DoorWide(0) == 6 && P::DoorTall(0) == 4 && P::DoorWide(1) == 3 && P::DoorTall(1) == 8);
    assert(P::Misfit(S::Stand, 0) == M::TooTall && P::Misfit(S::Low, 0) == M::None && P::Misfit(S::Tower, 0) == M::TooTall && P::Misfit(S::Long, 0) == M::TooWide);
    assert(P::Misfit(S::Stand, 1) == M::TooWide && P::Misfit(S::Low, 1) == M::TooWide && P::Misfit(S::Tower, 1) == M::None && P::Misfit(S::Long, 1) == M::TooWide);
    for (int Door = 0; Door < P::Doors; ++Door)
    {
        int Fitting = 0;
        for (int Shape = 0; Shape < P::Shapes; ++Shape)
        {
            const bool Inside = P::Wide(S(Shape)) <= P::DoorWide(Door) && P::Tall(S(Shape)) <= P::DoorTall(Door);
            assert(P::Fits(S(Shape), Door) == Inside);
            if (Inside) { ++Fitting; assert(P::Template(Door) == S(Shape)); }
        }
        assert(Fitting == 1);
    }
    assert(P::ShapeFor(A::Stand) == S::Stand && P::ShapeFor(A::Low) == S::Low && P::ShapeFor(A::Tower) == S::Tower && P::ShapeFor(A::Long) == S::Long);

    for (int Order = 0; Order < 2; ++Order)
    {
        // Either bar can be lifted first, and either door tried first.
        P T;
        assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true) && T.Shape == S::Stand && T.Wide() == 4 && T.Tall() == 6);
        // Both doors are barred from the lane: nothing can be tried, and whole Twenty-Four cannot lift a bar.
        assert(!T.Can(A::TryWide, true) && !T.Can(A::TryTall, true) && !T.Can(A::UnbarWide, true) && !T.Can(A::UnbarTall, true));
        // The cells can already rearrange, and splitting from any outline gives two standing Twelves.
        assert(!T.Can(A::Stand, true) && T.Use(A::Long, true) && T.Wide() == 8 && T.Tall() == 3 && !T.Can(A::Long, true));
        assert(T.Use(A::Regroup, true) && T.Split && T.Shape == S::Stand);
        assert(!T.Can(A::Low, true) && !T.Can(A::TryWide, true));
        const A First = Order ? A::UnbarTall : A::UnbarWide, Second = Order ? A::UnbarWide : A::UnbarTall;
        const int FirstDoor = Order ? 1 : 0, SecondDoor = 1 - FirstDoor;
        const A TryFirst = Order ? A::TryTall : A::TryWide, TrySecond = Order ? A::TryWide : A::TryTall;
        // One Twelve takes the passage and lifts its bar; that bar does not need lifting twice.
        assert(T.Use(First, true) && T.Unbarred[FirstDoor] && !T.Unbarred[SecondDoor] && !T.Can(First, true));
        // The Twelves cannot take the trolley through: that needs Twenty-Four.
        assert(!T.Can(TryFirst, true) && T.Use(A::Regroup, true) && !T.Split);
        // With one bar lifted, only that door can be tried.
        assert(T.Can(TryFirst, true) && !T.Can(TrySecond, true) && !T.Can(Second, true));
        // Standing four wide and six tall fits neither door, and a refused try loses nothing.
        assert(T.Use(TryFirst, true) && !T.Passed[FirstDoor] && T.TriedDoor() == FirstDoor);
        assert(T.TriedMisfit() == (FirstDoor == 0 ? M::TooTall : M::TooWide) && T.Shape == S::Stand && !T.Complete());
        // Rearranging clears the refusal; the outline that fits goes through.
        const A Right = FirstDoor == 0 ? A::Low : A::Tower, Wrong = FirstDoor == 0 ? A::Tower : A::Low;
        assert(T.Use(Wrong, true) && T.TriedDoor() == -1 && T.TriedMisfit() == M::None);
        assert(T.Use(TryFirst, true) && !T.Passed[FirstDoor] && T.TriedMisfit() != M::None);
        assert(T.Use(Right, true) && T.Use(TryFirst, true) && T.Passed[FirstDoor] && T.TriedMisfit() == M::None && T.TriedDoor() == FirstDoor);
        assert(!T.Complete() && !T.Can(TrySecond, true));
        // The other Twelve follows through the passage.
        assert(T.Use(A::Regroup, true) && T.Split && T.Shape == S::Stand && T.Use(Second, true) && T.Unbarred[SecondDoor]);
        assert(!T.Can(A::UnbarWide, true) && !T.Can(A::UnbarTall, true) && T.Use(A::Regroup, true));
        // The first door's outline does not fit the second door.
        assert(T.Use(Right, true) && T.Use(TrySecond, true) && !T.Passed[SecondDoor] && T.TriedMisfit() != M::None);
        // Eight wide and three tall is twenty-four too, and fits neither.
        assert(T.Use(A::Long, true) && T.Use(A::TryWide, true) && T.TriedMisfit() == M::TooWide);
        assert(T.Use(A::TryTall, true) && T.TriedMisfit() == M::TooWide && !T.Complete());
        assert(T.Use(Wrong, true) && T.Use(TrySecond, true) && T.Passed[SecondDoor] && T.Complete());
        // The templates stay kept through later tries, rearrangements and splits.
        assert(T.Use(TryFirst, true) && T.TriedMisfit() != M::None && T.Complete());
        assert(T.Use(A::Regroup, true) && T.Use(A::Regroup, true) && T.Complete() && T.Shape == S::Stand);

        P Read;
        assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Complete() && Read.TriedDoor() == -1);
        auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[0] = 'E'; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 4; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[7] = 1; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] |= 64; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] &= ~4; assert(!P::Decode(Bad, Read));              // a door passed behind its bar
        Bad = T.Encode(); Bad[3] |= 2; Bad[4] = 1; assert(!P::Decode(Bad, Read));   // two Twelves in a rearranged outline
    }

    // The review and the seeded save follow this route to the end.
    P Seeded;
    for (const A Step : {A::Begin, A::Regroup, A::UnbarWide, A::UnbarTall, A::Regroup, A::Low, A::TryWide, A::Tower, A::TryTall, A::Stand})
        assert(Seeded.Use(Step, true));
    assert(Seeded.Complete() && !Seeded.Split && Seeded.Shape == S::Stand && Seeded.Active);

    // Every reachable state survives the save record. A door is passed only by an outline that fits it,
    // nothing is ever lost, and Twenty-Four can always split or rejoin.
    std::map<P::FRecord, std::vector<P::FRecord>> Next;
    std::vector<P> Frontier{P{}};
    while (!Frontier.empty())
    {
        const P State = Frontier.back();
        Frontier.pop_back();
        if (Next.count(State.Encode())) continue;
        auto& Out = Next[State.Encode()];
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode());
        if (State.Active) assert(State.Can(A::Regroup, true) && State.Can(A::Back, true));
        if (State.Split) assert(State.Shape == S::Stand);
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P After = State;
            if (!After.Use(A(Act), true)) { assert(After.Encode() == State.Encode()); continue; }
            for (int Door = 0; Door < P::Doors; ++Door)
            {
                assert(After.Unbarred[Door] >= State.Unbarred[Door] && After.Passed[Door] >= State.Passed[Door]);
                if (After.Unbarred[Door] != State.Unbarred[Door]) assert(State.Split && A(Act) == (Door ? A::UnbarTall : A::UnbarWide));
                if (After.Passed[Door] != State.Passed[Door])
                    assert(!State.Split && State.Unbarred[Door] && A(Act) == (Door ? A::TryTall : A::TryWide) && P::Fits(State.Shape, Door) &&
                        State.Shape == P::Template(Door));
            }
            if (A(Act) == A::TryWide || A(Act) == A::TryTall) assert(After.Shape == State.Shape && After.TriedDoor() == (A(Act) == A::TryTall));
            else assert(After.TriedDoor() == -1);
            Out.push_back(After.Encode());
            Frontier.push_back(After);
        }
    }
    // The save record accepts exactly the states that play can reach.
    std::size_t Accepted = 0;
    for (int Flags = 0; Flags < 256; ++Flags) for (int Shape = 0; Shape < 256; ++Shape)
    {
        P Read;
        const P::FRecord Record{'T', 'F', 1, std::uint8_t(Flags), std::uint8_t(Shape), 0, 0, 0};
        if (!P::Decode(Record, Read)) { assert(!Next.count(Record)); continue; }
        assert(Next.count(Record) && Read.Encode() == Record);
        ++Accepted;
    }
    assert(Accepted == Next.size() && Next.size() == 90);
    // No dead ends: from every state both templates can still be earned.
    std::set<P::FRecord> Winning;
    for (bool Grew = true; Grew;)
    {
        Grew = false;
        for (const auto& [Record, Outs] : Next)
        {
            if (Winning.count(Record)) continue;
            P Read;
            assert(P::Decode(Record, Read));
            bool Wins = Read.Complete();
            for (const auto& Out : Outs) Wins |= Winning.count(Out) != 0;
            // A closed visit reopens through Begin, which the actor uses on entry.
            if (!Wins && !Read.Active) { P Again = Read; Wins = Again.Use(A::Begin, true) && Winning.count(Again.Encode()); }
            if (Wins) { Winning.insert(Record); Grew = true; }
        }
    }
    assert(Winning.size() == Next.size());
    P Fresh, Read;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.Active && !Read.Split && !Read.Unbarred[0] && !Read.Passed[1] && Read.Shape == S::Stand);
    std::printf("Twenty-Four trolley: two Twelves through the 2-wide passage in either order, four outlines of 24, one fits each door (6 by 4 and 3 by 8), misfits refused by width or height, no dead ends, %zu save states passed.\n",
        Next.size());
    return 0;
}
