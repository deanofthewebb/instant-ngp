#include "../Source/LoreCoast/CoastFiftyPuzzle.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>

int main()
{
    using P = FCoastFiftyPuzzle;
    using A = P::EAction;
    using C = P::ECue;

    // Fifty's fifty cells: the left five columns leave as one Twenty-Five and the right five as the
    // other, each keeping its row and its place in the row, every cell accounted for.
    unsigned Half[2] = {0, 0};
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 50);
        const int G = P::GroupForCell(Id, true), K = P::IndexInGroup(Id);
        assert((G == 0 || G == 1) && G == (Id % 10 >= 5) && K >= 0 && K < P::Group);
        assert(K / 5 == Id / 10 && K % 5 == Id % 10 - 5 * G && !(Half[G] & (1u << K)));
        Half[G] |= 1u << K;
    }
    assert(Half[0] == (1u << 25) - 1 && Half[1] == (1u << 25) - 1);
    assert(P::GroupForCell(50, true) == -1 && P::GroupForCell(-1, false) == -1 && P::IndexInGroup(50) == -1);
    assert(2 * P::Group == P::Cells && P::Columns * 5 == P::Cells && P::Steps + P::Cues == P::Notes && P::Notes == P::Columns);

    P T;
    assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true) && !T.Can(A::Begin, true));
    // Whole, Fifty has no free hands for either project, and there is nothing to close yet.
    assert(!T.Can(A::Step, true) && !T.Can(A::Knock, true) && !T.Can(A::TakeBack, true) && !T.Can(A::Closing, true));
    assert(T.Use(A::Regroup, true) && T.Split && !T.Can(A::StepBack, true) && !T.Can(A::TakeBack, true) && !T.Can(A::Closing, true));
    // The Explorer's five counted steps; each can be undone.
    for (int N = 1; N <= 5; ++N) assert(T.Use(A::Step, true) && T.Folded == N && T.Performed() == (N == 5));
    assert(!T.Can(A::Step, true) && T.Use(A::StepBack, true) && T.Folded == 4 && !T.Performed() && T.Use(A::Step, true));
    // One finished project is not a performance.
    assert(T.Parts() == 5 && !T.Ready() && T.Use(A::Regroup, true) && !T.Can(A::Closing, true) && !T.Closed && T.Use(A::Regroup, true));
    // The Navigator's order: bell, knock, gull. A cue already in the reply is refused, and nothing changes.
    assert(T.Use(A::Bell, true) && T.Use(A::Knock, true) && T.Use(A::Gull, true) && T.Placed() == 3);
    const auto Before = T.Encode();
    assert(!T.Use(A::Bell, true) && !T.Use(A::Knock, true) && !T.Use(A::Gull, true) && T.Encode() == Before);
    // The last cue comes back, and another takes its place.
    assert(T.Use(A::TakeBack, true) && T.Placed() == 2 && !T.Used(C::Gull) && T.Use(A::Slap, true) && T.Use(A::Gull, true));
    assert(!T.Arranged() && !T.Ready() && T.Use(A::Horn, true) && T.Arranged() && T.Ready() && T.Parts() == 10);
    assert(T.Reply == (P::FReply{C::Bell, C::Knock, C::Slap, C::Gull, C::Horn}));
    for (const A Cue : {A::Knock, A::Slap, A::Horn, A::Bell, A::Gull}) assert(!T.Can(Cue, true));
    // The Navigator's work never touched the Explorer's, and only the whole Fifty closes: 25 + 25 = 50.
    assert(T.Folded == 5 && !T.Can(A::Closing, true) && !T.Complete());
    assert(T.Use(A::Regroup, true) && !T.Split && !T.Closed && T.Use(A::Closing, true) && T.Closed && T.Complete());
    // The closing phrase can be played again.
    assert(T.Use(A::Closing, true) && T.Closed);

    P Read;
    assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Complete() && Read.Reply == T.Reply);
    auto Bad = T.Encode(); Bad[0] = 'G'; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[3] |= 8; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[4] = 6; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[5] = 6; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[6] = Bad[5]; assert(!P::Decode(Bad, Read));     // a cue in the reply twice
    Bad = T.Encode(); Bad[6] = 0; assert(!P::Decode(Bad, Read));          // a gap in the reply
    Bad = T.Encode(); Bad[10] = 1; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[11] = 1; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[9] = 0; assert(P::Decode(Bad, Read) && Read.Placed() == 4 && Read.Closed);   // changed after the first performance

    // Later changes: each sibling's project changes without the other's, and the first performance is kept.
    assert(T.Use(A::Regroup, true) && T.Use(A::TakeBack, true) && T.Use(A::TakeBack, true) && T.Folded == 5 && T.Closed);
    assert(T.Use(A::Horn, true) && T.Use(A::Gull, true) && T.Reply == (P::FReply{C::Bell, C::Knock, C::Slap, C::Horn, C::Gull}));
    assert(T.Use(A::StepBack, true) && T.Arranged() && T.Reply[4] == C::Gull && T.Use(A::Regroup, true) && !T.Can(A::Closing, true));
    assert(T.Complete() && T.Use(A::Regroup, true) && T.Use(A::Step, true) && T.Use(A::Regroup, true) && T.Use(A::Closing, true));

    // Every reachable state survives the save record, and the loader takes nothing else.
    std::set<P::FRecord> Reached, Replies;
    std::vector<P> Frontier{P{}};
    while (!Frontier.empty())
    {
        const P State = Frontier.back();
        Frontier.pop_back();
        if (!Reached.insert(State.Encode()).second) continue;
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode());
        // The reply fills from the front with five different cues at most; ten parts make the performance.
        unsigned Seen = 0;
        for (int K = 0; K < P::Cues; ++K)
        {
            const int Kind = static_cast<int>(State.Reply[K]);
            assert(Kind >= 0 && Kind <= P::Cues && (K < State.Placed()) == (Kind != 0) && !(Kind && (Seen & (1u << Kind))));
            Seen |= 1u << Kind;
        }
        assert(State.Folded >= 0 && State.Folded <= P::Steps && State.Parts() <= P::Notes && State.Ready() == (State.Parts() == P::Notes));
        assert(State.Complete() == State.Closed);
        if (State.Arranged()) { auto Order = State.Encode(); Order[3] = Order[4] = 0; Replies.insert(Order); }
        // Apart, an unfinished project always has a next step, and every step has a way back.
        if (State.Active && State.Split)
        {
            assert(State.Can(A::Step, true) == !State.Performed() && State.Can(A::StepBack, true) == (State.Folded > 0));
            assert(State.Can(A::TakeBack, true) == (State.Placed() > 0));
            int Open = 0;
            for (const A Cue : {A::Knock, A::Slap, A::Horn, A::Bell, A::Gull}) Open += State.Can(Cue, true);
            assert(Open == P::Cues - State.Placed());
        }
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == State.Encode()); continue; }
            // A kept performance stays kept; only the whole Fifty around two finished projects makes one.
            assert(!State.Closed || Next.Closed);
            if (Next.Closed && !State.Closed) assert(A(Act) == A::Closing && !State.Split && State.Ready());
            // The Explorer's steps and the Navigator's cues never change each other.
            if (A(Act) == A::Step || A(Act) == A::StepBack) assert(State.Split && Next.Reply == State.Reply && Next.Folded == State.Folded + (A(Act) == A::Step ? 1 : -1));
            else assert(Next.Folded == State.Folded);
            if (P::CueFor(A(Act)) != C::None)
                assert(State.Split && Next.Placed() == State.Placed() + 1 && Next.Reply[State.Placed()] == P::CueFor(A(Act)) && !State.Used(P::CueFor(A(Act))));
            else if (A(Act) == A::TakeBack) assert(State.Split && Next.Placed() == State.Placed() - 1);
            else assert(Next.Reply == State.Reply);
            for (int K = 0; K < P::Cues; ++K)
                if (K < State.Placed() && K < Next.Placed()) assert(Next.Reply[K] == State.Reply[K]);
            Frontier.push_back(Next);
        }
    }
    // Every record the loader takes is one the game can reach: 8 flag sets, 6 step counts and 326 replies in the making.
    std::size_t Loadable = 0;
    for (int Flags = 0; Flags < 16; ++Flags)
        for (int Folded = 0; Folded < 8; ++Folded)
            for (int Code = 0; Code < 7 * 7 * 7 * 7 * 7; ++Code)
            {
                P::FRecord Bytes{'F', 'P', 1, std::uint8_t(Flags), std::uint8_t(Folded)};
                for (int K = 0, Rest = Code; K < P::Cues; ++K, Rest /= 7) Bytes[5 + K] = std::uint8_t(Rest % 7);
                P Loaded;
                if (!P::Decode(Bytes, Loaded)) continue;
                assert(Loaded.Encode() == Bytes && Reached.count(Bytes));
                ++Loadable;
            }
    assert(Reached.size() == 8 * 6 * 326 && Loadable == Reached.size() && Replies.size() == 120);
    P Fresh;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.Active && !Read.Split && !Read.Closed && Read.Parts() == 0);
    std::printf("Fifty postcard: 25 + 25 cells, five counted steps, %zu harbor replies of five cues each used once, "
        "%zu save states (all the loader takes) passed.\n", Replies.size(), Reached.size());
    return 0;
}
