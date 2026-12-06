#include "../Source/LoreCoast/CoastFortyPuzzle.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <utility>
#include <vector>

int main()
{
    using P = FCoastFortyPuzzle;
    using A = P::EAction;

    // Forty's forty cells: the left and right four columns each leave as one Twenty in Twenty's reading order.
    unsigned Seen[2]{};
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 40);
        const int G = P::GroupForCell(Id, true), K = P::IndexInGroup(Id);
        assert((G == 0 || G == 1) && K >= 0 && K < 20 && !(Seen[G] & (1u << K)));
        // A cell keeps its row, and its column inside its own half.
        assert(G == (Id % 8 >= 4) && K / 4 == Id / 8 && K % 4 == Id % 8 - 4 * G);
        Seen[G] |= 1u << K;
    }
    assert(Seen[0] == (1u << 20) - 1 && Seen[1] == (1u << 20) - 1 && P::GroupForCell(40, true) == -1 && P::IndexInGroup(-1) == -1);

    // Four fives make twenty and two twenties make forty, one cue for each of Forty's cells.
    assert(P::Fives * P::CuesPerFive == P::Cues && P::Cues == P::Group && 2 * P::Cues == P::Show && P::Show == P::Cells);
    // Every five of cues sounds each of the five lamp notes once, and the two openings are different.
    int Differ = 0;
    for (int Opening = 0; Opening < 2; ++Opening)
        for (int Five = 0; Five < P::Fives; ++Five)
        {
            unsigned Sounded = 0;
            for (int K = 0; K < P::CuesPerFive; ++K) Sounded |= 1u << P::Note(Opening, Five * P::CuesPerFive + K);
            assert(Sounded == 31);
        }
    for (int Cue = 0; Cue < P::Cues; ++Cue) Differ += P::Note(0, Cue) != P::Note(1, Cue);
    assert(Differ == 16 && P::Note(0, 0) == 0 && P::Note(0, 4) == 4 && P::Note(1, 0) == 4 && P::Note(1, 4) == 0);
    // Whichever opening begins, the whole show is the same forty cues: twenty from each opening, each in its own order.
    for (int Begins = 0; Begins < 2; ++Begins)
    {
        int Count[2]{};
        for (int Beat = 0; Beat < P::Show; ++Beat)
        {
            const int Opening = P::OpeningAt(Begins, Beat);
            assert((Beat < P::Cues ? Opening == Begins : Opening != Begins) && P::CueAt(Beat) == Count[Opening]);
            ++Count[Opening];
        }
        assert(Count[0] == 20 && Count[1] == 20);
    }

    const A Door[2] = {A::PaperDoor, A::SoundDoor}, Rehearse[2] = {A::RehearsePaper, A::RehearseSound},
        Rewind[2] = {A::RewindPaper, A::RewindSound}, Test[2] = {A::TestPaper, A::TestSound};
    for (int Order = 0; Order < 2; ++Order)
    {
        // Either door can be rehearsed first.
        const int Near = Order, Far = 1 - Order;
        P T;
        assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true) && T.Opener == 0);
        assert(!T.Can(Rehearse[Near], true) && !T.Can(A::Play, true) && T.Use(A::Regroup, true) && T.Split);
        // An opening is rehearsed only with a Twenty at its own door.
        assert(!T.Can(Rehearse[Near], true) && T.Use(Door[Far], true) && !T.Can(Rehearse[Near], true) && T.Use(Door[Far], true));
        assert(T.Use(Door[Near], true) && !T.Can(Rehearse[Far], true) && !T.Can(Test[Near], true));
        // Five cues at a time, and a five can be taken back.
        assert(T.Use(Rehearse[Near], true) && T.CuesReady(Near) == 5 && T.Use(Rehearse[Near], true) && T.Use(Rewind[Near], true));
        assert(T.CuesReady(Near) == 5 && T.Use(Rehearse[Near], true) && T.Use(Rehearse[Near], true) && T.CuesReady(Near) == 15);
        // A test at fifteen cues is refused: the tested opening is five short of the join. Nothing is lost.
        const auto Before = T.Encode();
        assert(!T.Ready(Near) && T.Use(Test[Near], true) && T.RefusedTest() == Near + 1 && T.ShortOpening() == Near);
        assert(!T.Held[Near] && T.Encode() == Before);
        assert(T.Use(Rehearse[Near], true) && T.RefusedTest() == 0 && T.ShortOpening() == -1 && T.Ready(Near) && !T.Can(Rehearse[Near], true));
        // At twenty the opening reaches the join, but the join needs the other opening as well.
        assert(T.Use(Test[Near], true) && T.RefusedTest() == Near + 1 && T.ShortOpening() == Far && !T.Held[0] && !T.Held[1]);
        assert(T.Use(Door[Far], true) && T.RefusedTest() == 0 && !T.Can(Test[Far], true));
        for (int Five = 1; Five <= P::Fives; ++Five) assert(!T.BothReady() && T.Use(Rehearse[Far], true) && T.CuesReady(Far) == 5 * Five);
        assert(T.BothReady() && T.CuesReady(0) + T.CuesReady(1) == 40 && T.Can(Rewind[Far], true));
        // The join is tested from both doors. One door is not enough, and once it has held the openings stay whole.
        assert(T.Use(Test[Far], true) && T.Held[Far] && !T.Held[Near] && !T.JoinHolds() && T.RefusedTest() == 0);
        assert(!T.Can(Rewind[Near], true) && !T.Can(Rewind[Far], true));
        assert(T.Use(A::Regroup, true) && !T.Can(A::Play, true) && T.Use(A::Regroup, true) && !T.Can(Test[Near], true));
        assert(T.Use(Door[Near], true) && T.Use(Test[Near], true) && T.JoinHolds() && !T.Complete());
        // Only Forty plays the whole show.
        assert(!T.Can(A::Play, true) && T.Use(A::Regroup, true) && !T.Split && !T.AtDoor[0] && !T.AtDoor[1] && T.Can(A::Play, true));
        // Tonight's opening can be changed at any time, and the other is kept.
        if (Order) assert(T.Use(A::Choose, true));
        assert(T.Opener == Order && T.Use(A::Play, true) && T.Played == (1u << Order) && T.Complete());
        assert(T.Use(A::Choose, true) && T.Opener == 1 - Order && T.BothReady() && T.JoinHolds() && T.Complete());
        assert(T.Use(A::Play, true) && T.Played == 3u && T.Can(A::Play, true) && T.Can(A::Choose, true));

        P Read;
        assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Complete() && Read.Opener == 1 - Order);
        auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 5; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[5] = 3; assert(!P::Decode(Bad, Read));    // a held join with an opening short of twenty
        Bad = T.Encode(); Bad[3] &= ~16; assert(!P::Decode(Bad, Read)); // a whole show without the join held from both doors
        Bad = T.Encode(); Bad[3] |= 4; assert(!P::Decode(Bad, Read));   // a Twenty at a door without a split
        Bad = T.Encode(); Bad[3] |= 128; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[6] = 4; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[7] = 1; assert(!P::Decode(Bad, Read));
    }

    // Every reachable state survives the save record. A refused test is part of the state but not of the save.
    std::set<std::pair<P::FRecord, int>> Reached;
    std::set<P::FRecord> Saves;
    std::vector<P> Frontier{P{}};
    while (!Frontier.empty())
    {
        const P State = Frontier.back();
        Frontier.pop_back();
        if (!Reached.insert({State.Encode(), State.RefusedTest()}).second) continue;
        Saves.insert(State.Encode());
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode() && Copy.RefusedTest() == 0);
        // Tonight's opening can always be changed, and Forty can always regroup or leave.
        if (State.Active) assert(State.Can(A::Choose, true) && State.Can(A::Regroup, true) && State.Can(A::Back, true));
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == State.Encode()); continue; }
            // Choosing changes only which opening begins: neither opening, the join nor the played shows.
            if (A(Act) == A::Choose)
                assert(Next.Opener != State.Opener && Next.Rehearsed == State.Rehearsed && Next.Held == State.Held && Next.Played == State.Played);
            else assert(Next.Opener == State.Opener);
            for (int D = 0; D < 2; ++D)
            {
                // Cues change only from their own door, never once the join has held; a held join is never lost.
                if (Next.Rehearsed[D] != State.Rehearsed[D]) assert(State.Split && State.AtDoor[D] && !State.Held[0] && !State.Held[1]);
                if (Next.Held[D] != State.Held[D]) assert(Next.Held[D] && A(Act) == Test[D] && State.BothReady() && State.AtDoor[D]);
            }
            // A refused test changes nothing that is saved.
            if (Next.RefusedTest() != 0)
                assert(A(Act) == Test[Next.RefusedTest() - 1] && !State.BothReady() && Next.Encode() == State.Encode() && Next.ShortOpening() >= 0);
            if (A(Act) == A::Play) assert(!State.Split && State.JoinHolds() && (Next.Played >> State.Opener & 1u));
            assert((Next.Played & State.Played) == State.Played);
            Frontier.push_back(Next);
        }
    }
    assert(Reached.size() > 500);
    // The loader accepts exactly the saves that play can reach: every other record of the same shape is refused.
    int Accepted = 0;
    for (int Flags = 0; Flags < 256; ++Flags)
        for (int Paper = 0; Paper < 8; ++Paper)
            for (int Sound = 0; Sound < 8; ++Sound)
                for (int Shows = 0; Shows < 8; ++Shows)
                {
                    const P::FRecord Record{'F', 'D', 1, std::uint8_t(Flags), std::uint8_t(Paper), std::uint8_t(Sound), std::uint8_t(Shows), 0};
                    P Loaded;
                    const bool Loads = P::Decode(Record, Loaded);
                    assert(Loads == (Saves.count(Record) == 1));
                    if (Loads) { assert(Loaded.Encode() == Record); ++Accepted; }
                }
    assert(Accepted == int(Saves.size()));
    // The steps the game uses to write a complete save for a later review are all accepted, and they finish the mission.
    P Seeded;
    for (A Step : {A::Begin, A::Regroup, A::PaperDoor, A::RehearsePaper, A::RehearsePaper, A::RehearsePaper, A::RehearsePaper, A::SoundDoor,
             A::RehearseSound, A::RehearseSound, A::RehearseSound, A::RehearseSound, A::TestPaper, A::TestSound, A::Regroup, A::Play})
        assert(Seeded.Use(Step, true));
    assert(Seeded.Complete() && Reached.count({Seeded.Encode(), 0}) == 1);
    P Fresh, Read;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.Split && !Read.JoinHolds() && Read.Opener == 0 && !Read.Complete());
    std::printf("Forty doors: either door first, four fives to twenty, a join refused until both openings reach it, forty cues from either door, %zu reachable states in %zu saves passed.\n",
        Reached.size(), Saves.size());
    return 0;
}
