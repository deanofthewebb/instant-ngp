#include "../Source/LoreCoast/CoastTwelvePuzzle.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>

int main()
{
    using P = FCoastTwelvePuzzle;
    using A = P::EAction;

    // Twelve's twelve cells: the lower and upper halves each leave as one Six, every cell accounted for.
    unsigned Seen[2]{};
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 12);
        const int G = P::GroupForCell(Id, true), K = P::IndexInGroup(Id);
        assert((G == 0 || G == 1) && K >= 0 && K < 6 && !(Seen[G] & (1u << K)));
        Seen[G] |= 1u << K;
    }
    assert(Seen[0] == 63 && Seen[1] == 63 && P::GroupForCell(12, true) == -1 && P::GroupForCell(-1, false) == -1);

    for (int Order = 0; Order < 2; ++Order)
    {
        P T;
        assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true));
        assert(!T.Can(A::LeftArm, true) && !T.Can(A::Crank, true) && T.Use(A::Regroup, true) && T.Split);

        // One rider tips the beam toward her arm, and the crane will not roll.
        assert(T.Use(Order ? A::RightArm : A::LeftArm, true));
        assert(T.Torque() == (Order ? -18 : 18) && !T.Can(A::Crank, true) && !T.Can(A::Regroup, true));
        assert(T.Use(Order ? A::LeftArm : A::RightArm, true) && T.Crewed() && T.Torque() == 0);

        // Level on matching marks: the handwheel carries both crates across.
        assert(T.Use(A::LeftOut, true) && T.Torque() == 6 && !T.Can(A::Crank, true));
        assert(T.Use(A::RightOut, true) && T.Torque() == 0 && T.Mark[0] == 4 && T.Tried == 0);
        assert(!T.Can(A::Release, true) && T.Use(A::Crank, true) && T.Far);
        // At the far plinths nobody leaves the crane; an uneven beam refuses the release.
        assert(!T.Can(A::LeftArm, true) && !T.Can(A::Regroup, true));
        assert(T.Use(A::LeftIn, true) && !T.Can(A::Release, true) && !T.Can(A::Crank, true));
        assert(T.Use(A::LeftOut, true) && T.Use(A::Release, true) && T.Delivered && !T.Can(A::Release, true));
        // Uneven placements before the regroup do not count as experiments.
        assert(T.Use(A::RightIn, true) && T.Torque() == 6 && T.Tried == 0 && T.Use(A::RightOut, true));
        assert(T.Use(A::Crank, true) && !T.Far && T.Use(A::LeftArm, true) && T.Use(A::RightArm, true));
        assert(T.Use(A::Regroup, true) && !T.Split && T.Regrouped && T.Mark[0] == P::Home && T.Mark[1] == P::Home);

        // After the release and regroup, each uneven placement is one experiment.
        assert(T.Use(A::Regroup, true) && T.Use(A::LeftArm, true) && T.Tried == 0 && T.Use(A::RightArm, true));
        assert(!T.Complete() && T.Use(A::LeftOut, true) && T.Use(A::LeftOut, true) && T.Use(A::LeftOut, true));
        assert(T.Mark[0] == 6 && !T.Can(A::LeftOut, true) && T.Torque() == 18 && T.TriedCount() == 3 && T.Complete());
        assert(T.Use(A::RightIn, true) && T.Use(A::RightIn, true) && !T.Can(A::RightIn, true) && T.Torque() == 30);
        assert(T.TriedCount() == 5 && T.Use(A::LeftIn, true) && T.TriedCount() == 6);
        // Returning to a placement already watched does not count twice.
        assert(T.Use(A::LeftOut, true) && T.TriedCount() == 6);

        P Read;
        assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Tried == T.Tried && Read.Complete());
        auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] |= 128; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 7; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[5] = 0; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[10] = 16; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[6] |= 1; assert(!P::Decode(Bad, Read));  // (1,1) is level, never an experiment
        Bad = T.Encode(); Bad[3] &= ~16; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] &= ~2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[11] = 1; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] |= 4; Bad[3] &= ~32; assert(!P::Decode(Bad, Read));
    }

    // Every reachable state survives the save record, and the crane never rolls on a tilted beam.
    // States are told apart without the experiment bits, which only ever grow.
    auto Key = [](P::FRecord R) { for (int I = 6; I < 11; ++I) R[I] = 0; return R; };
    std::set<P::FRecord> Reached;
    std::vector<P::FRecord> Frontier;
    P Fresh;
    Frontier.push_back(Fresh.Encode());
    while (!Frontier.empty())
    {
        const auto Record = Frontier.back();
        Frontier.pop_back();
        if (!Reached.insert(Key(Record)).second) continue;
        P State;
        assert(P::Decode(Record, State) && State.Encode() == Record);
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == Record); continue; }
            if (A(Act) == A::Crank || A(Act) == A::Release) assert(State.Torque() == 0 && State.Crewed());
            assert((Next.Tried & State.Tried) == State.Tried);
            if (!Reached.count(Key(Next.Encode()))) Frontier.push_back(Next.Encode());
        }
    }
    assert(Reached.size() > 500);
    P Read;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.Delivered && !Read.Split);
    std::printf("Twelve crane: one rider tips, level crossing, far release, regroup before experiments, %zu save states passed.\n",
        Reached.size());
    return 0;
}
