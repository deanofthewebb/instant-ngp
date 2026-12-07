#include "../Source/LoreCoast/CoastFortyEightPuzzle.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
#include <vector>

int main()
{
    using P = FCoastFortyEightPuzzle;
    using A = P::EAction;

    // Forty-Eight's forty-eight cells: the left four columns and the right four each leave as one Twenty-Four,
    // in Twenty-Four's own four-column order, every cell accounted for.
    unsigned Seen[2]{};
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 48);
        const int G = P::GroupForCell(Id, true), K = P::IndexInGroup(Id);
        assert((G == 0 || G == 1) && K >= 0 && K < P::Group && !(Seen[G] & (1u << K)));
        assert(G == (Id % 8) / 4 && K % 4 == Id % 4 && K / 4 == Id / 8);
        Seen[G] |= 1u << K;
    }
    assert(Seen[0] == (1u << 24) - 1 && Seen[1] == (1u << 24) - 1 && P::GroupForCell(48, true) == -1 && P::IndexInGroup(-1) == -1);

    // Two gears reach the same twenty-four marks: four sixes on the case lift and three eights on the kit lift.
    assert(P::Marks == 24 && P::Step(0) == 6 && P::Turns(0) == 4 && P::Step(1) == 8 && P::Turns(1) == 3);
    for (int Lift = 0; Lift < P::Lifts; ++Lift) assert(P::Step(Lift) * P::Turns(Lift) == P::Marks);
    assert(P::LiftFor(A::CaseWheel) == 0 && P::LiftFor(A::RaiseCase) == 0 && P::LiftFor(A::LowerCase) == 0 && P::LiftFor(A::UnloadCase) == 0);
    assert(P::LiftFor(A::KitWheel) == 1 && P::LiftFor(A::RaiseKit) == 1 && P::LiftFor(A::LowerKit) == 1 && P::LiftFor(A::UnloadKit) == 1);
    assert(P::LiftFor(A::Begin) == -1 && P::LiftFor(A::Regroup) == -1 && P::LiftFor(A::Back) == -1);

    const A Wheel[2] = {A::CaseWheel, A::KitWheel}, Raise[2] = {A::RaiseCase, A::RaiseKit}, Lower[2] = {A::LowerCase, A::LowerKit},
        Unload[2] = {A::UnloadCase, A::UnloadKit};
    for (int Order = 0; Order < 2; ++Order)
    {
        // Either lift can be worked first.
        const int First = Order, Second = 1 - Order;
        P T;
        assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true) && !T.Split && T.MarksUp(0) == 0 && T.MarksUp(1) == 0);
        // Whole, Forty-Eight cannot hold a wheel, turn one or unload a platform.
        for (int Lift = 0; Lift < P::Lifts; ++Lift)
            assert(!T.Can(Wheel[Lift], true) && !T.Can(Raise[Lift], true) && !T.Can(Lower[Lift], true) && !T.Can(Unload[Lift], true));
        assert(T.Use(A::Regroup, true) && T.Split);
        // A wheel does not turn until its own Twenty-Four holds it.
        assert(!T.Can(Raise[First], true) && !T.Can(Unload[First], true) && T.Use(Wheel[First], true) && T.Hold[First] && !T.Can(Wheel[First], true));
        assert(!T.Can(Raise[Second], true) && !T.Can(Unload[Second], true) && !T.Can(Lower[First], true));
        // One turn of the wheel lifts the platform by its gear, and the turn can be wound back.
        assert(T.Use(Raise[First], true) && T.MarksUp(First) == P::Step(First) && T.MarksUp(Second) == 0);
        assert(T.Use(Lower[First], true) && T.MarksUp(First) == 0 && !T.Can(Lower[First], true));
        // Below the deck the platform does not unload. The try is refused, and nothing changes that is saved.
        for (int Turn = 1; Turn < P::Turns(First); ++Turn)
        {
            assert(T.Use(Raise[First], true) && T.MarksUp(First) == Turn * P::Step(First) && !T.AtDeck(First));
            const auto Before = T.Encode();
            assert(T.Use(Unload[First], true) && !T.Unloaded[First] && T.RefusedLift() == First && T.Encode() == Before);
        }
        // The last turn brings it level: four sixes, or three eights, make twenty-four.
        assert(T.Use(Raise[First], true) && T.RefusedLift() == -1 && T.MarksUp(First) == 24 && T.AtDeck(First) && !T.Can(Raise[First], true));
        assert(T.Use(Unload[First], true) && T.Unloaded[First] && T.RefusedLift() == -1 && !T.Can(Unload[First], true) && T.Delivered() == 1);
        // One project on the deck is not both: rejoining now does not reach Moon Deck.
        assert(T.Use(A::Regroup, true) && !T.Split && !T.Reached && !T.Complete() && !T.Hold[0] && !T.Hold[1]);
        assert(T.MarksUp(First) == 24 && T.Use(A::Regroup, true) && T.Split && !T.Can(Raise[Second], true));
        // The second lift, with its own Twenty-Four. The empty first platform can still be wound down and up.
        assert(T.Use(Wheel[Second], true) && T.Use(Wheel[First], true) && T.Use(Lower[First], true) && T.Unloaded[First]);
        assert(T.MarksUp(First) == 24 - P::Step(First) && T.Use(Raise[First], true));
        for (int Turn = 1; Turn <= P::Turns(Second); ++Turn) assert(T.Use(Raise[Second], true) && T.MarksUp(Second) == Turn * P::Step(Second));
        assert(!T.Can(Raise[Second], true) && T.Use(Unload[Second], true) && T.Unloaded[Second] && T.Delivered() == 2);
        // Both projects are on the deck, but Moon Deck is reached only when Forty-Eight rejoins.
        assert(!T.Reached && !T.Complete() && T.Use(A::Regroup, true) && !T.Split && T.Reached && T.Complete());
        // It stays reached through later splits and turns of the empty lifts.
        assert(T.Use(A::Regroup, true) && T.Complete() && T.Use(Wheel[0], true) && T.Use(Lower[0], true) && T.Complete());
        assert(!T.Can(Unload[0], true) && !T.Can(Unload[1], true) && T.Use(A::Regroup, true) && T.Complete());

        P Read;
        assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Complete() && Read.RefusedLift() == -1);
        auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[0] = 'T'; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 5; assert(!P::Decode(Bad, Read));               // more sixes than twenty-four holds
        Bad = T.Encode(); Bad[5] = 4; assert(!P::Decode(Bad, Read));               // more eights than twenty-four holds
        Bad = T.Encode(); Bad[7] = 1; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] |= 128; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] |= 4; assert(!P::Decode(Bad, Read));              // whole Forty-Eight holding a wheel
        Bad = T.Encode(); Bad[3] &= ~16; assert(!P::Decode(Bad, Read));            // Moon Deck reached with a project still below
        Bad = T.Encode(); Bad[3] &= ~64; assert(!P::Decode(Bad, Read));            // whole, both delivered, and not reached
        Bad = T.Encode(); Bad[3] = 1 | 2 | 16 | 32; assert(!P::Decode(Bad, Read));  // both delivered with nobody left at a wheel, not reached
        Bad[3] |= 8; assert(P::Decode(Bad, Read) && Read.Split && Read.Hold[1] && !Read.Reached && Read.Delivered() == 2);
    }

    // The review and the seeded save follow this route to the end.
    P Seeded;
    for (const A Step : {A::Begin, A::Regroup, A::CaseWheel, A::RaiseCase, A::RaiseCase, A::RaiseCase, A::RaiseCase, A::UnloadCase,
                         A::KitWheel, A::RaiseKit, A::RaiseKit, A::RaiseKit, A::UnloadKit, A::Regroup})
        assert(Seeded.Use(Step, true));
    assert(Seeded.Complete() && !Seeded.Split && Seeded.Active && Seeded.MarksUp(0) == 24 && Seeded.MarksUp(1) == 24);
    // The review's own fourteen beats: the early try at eighteen marks is refused, and the route still finishes.
    P Reviewed;
    assert(Reviewed.Use(A::Begin, true));
    for (const A Step : {A::Regroup, A::CaseWheel, A::RaiseCase, A::RaiseCase, A::RaiseCase, A::UnloadCase})
        assert(Reviewed.Use(Step, true));
    assert(Reviewed.MarksUp(0) == 18 && !Reviewed.Unloaded[0] && Reviewed.RefusedLift() == 0);
    for (const A Step : {A::RaiseCase, A::UnloadCase, A::KitWheel, A::RaiseKit, A::RaiseKit, A::RaiseKit, A::UnloadKit, A::Regroup})
        assert(Reviewed.Use(Step, true));
    assert(Reviewed.Complete() && Reviewed.Encode() == Seeded.Encode());

    // Every reachable state survives the save record. A project reaches the deck only from a platform at the
    // top with its Twenty-Four at the wheel, nothing kept is ever lost, and Forty-Eight can always split or rejoin.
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
        if (!State.Split) assert(!State.Hold[0] && !State.Hold[1]);
        for (int Lift = 0; Lift < P::Lifts; ++Lift)
        {
            assert(State.Turned[Lift] >= 0 && State.Turned[Lift] <= P::Turns(Lift) && State.MarksUp(Lift) <= P::Marks);
            // A turn up can always be undone, and a turn down too, by whoever holds the wheel.
            if (State.Active && State.Split && State.Hold[Lift])
                assert(State.Can(Raise[Lift], true) != State.AtDeck(Lift) && State.Can(Lower[Lift], true) == (State.Turned[Lift] > 0));
        }
        assert(State.Complete() == (State.Reached && State.Delivered() == 2) && (!State.Reached || State.Delivered() == 2));
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P After = State;
            if (!After.Use(A(Act), true)) { assert(After.Encode() == State.Encode()); continue; }
            for (int Lift = 0; Lift < P::Lifts; ++Lift)
            {
                assert(After.Unloaded[Lift] >= State.Unloaded[Lift]);
                if (After.Unloaded[Lift] != State.Unloaded[Lift])
                    assert(State.Split && State.Hold[Lift] && State.AtDeck(Lift) && A(Act) == Unload[Lift]);
                if (After.Turned[Lift] != State.Turned[Lift])
                    assert(State.Split && State.Hold[Lift] && (A(Act) == Raise[Lift] || A(Act) == Lower[Lift]) &&
                        (After.Turned[Lift] - State.Turned[Lift] == (A(Act) == Raise[Lift] ? 1 : -1)));
            }
            assert(After.Reached >= State.Reached);
            if (After.Reached != State.Reached) assert(A(Act) == A::Regroup && State.Split && State.Delivered() == 2);
            // A refused try is the only thing that sets the hint's lift, and it changes nothing that is saved.
            const int Lift = P::LiftFor(A(Act));
            const bool Early = (A(Act) == A::UnloadCase || A(Act) == A::UnloadKit) && !State.AtDeck(Lift);
            assert(After.RefusedLift() == (Early ? Lift : -1));
            if (Early) assert(After.Encode() == State.Encode());
            Out.push_back(After.Encode());
            Frontier.push_back(After);
        }
    }
    // The save record accepts exactly the states that play can reach: every set of flags with every count of
    // turns, valid or not (the counts 0 to 15, then the largest bytes).
    std::size_t Accepted = 0;
    const int Counts[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 24, 127, 128, 255};
    for (int Flags = 0; Flags < 256; ++Flags) for (const int Case : Counts) for (const int Kit : Counts)
    {
        P Read;
        const P::FRecord Record{'F', 'E', 1, std::uint8_t(Flags), std::uint8_t(Case), std::uint8_t(Kit), 0, 0};
        if (!P::Decode(Record, Read)) { assert(!Next.count(Record)); continue; }
        assert(Next.count(Record) && Read.Encode() == Record && Case <= P::Turns(0) && Kit <= P::Turns(1));
        ++Accepted;
    }
    assert(Accepted == Next.size() && Next.size() == 920);
    // No dead ends: from every state both projects can still reach Moon Deck.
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
    assert(P::Decode(Fresh.Encode(), Read) && !Read.Active && !Read.Split && !Read.Hold[0] && !Read.Unloaded[1] && !Read.Reached && Read.MarksUp(1) == 0);
    std::printf("Forty-Eight lift: two Twenty-Fours at two 24-mark lifts, four sixes and three eights, either order, a platform unloads only at the top, every turn winds back, no dead ends, %zu save states passed.\n",
        Next.size());
    return 0;
}
