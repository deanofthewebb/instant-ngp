#include "../Source/LoreCoast/CoastTenPuzzle.h"
#include <cassert>
#include <cstdio>

int main()
{
    using P = FCoastTenPuzzle;
    using A = P::EAction;
    using S = P::ESound;

    // Ten's ten cells: each column of five leaves as one Five, in order up the column.
    unsigned Seen[2]{};
    for (int Id = 0; Id < 10; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 10);
        const int G = P::GroupForCell(Id, true), K = P::IndexInGroup(Id);
        assert((G == 0 || G == 1) && K >= 0 && K < 5 && !(Seen[G] & (1u << K)));
        Seen[G] |= 1u << K;
    }
    assert(Seen[0] == 31 && Seen[1] == 31 && P::GroupForCell(10, true) == -1 && P::Beats == 10);

    for (int Order = 0; Order < 2; ++Order)
    {
        P T;
        assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true));
        assert(!T.Use(A::NearFive, true) && T.Use(A::Regroup, true) && T.Split);
        // Either window can be crewed first. Only the crewed window takes sounds.
        assert(T.Use(Order ? A::FarFive : A::NearFive, true));
        assert(T.Can(A::Knock, true) == !Order && !T.Can(A::Listen, true));
        assert(T.Use(Order ? A::NearFive : A::FarFive, true) && T.BothWindows());

        // First verse at the near window: knock, rest, slap, rest, reply.
        assert(!T.Can(A::Call, true));
        assert(T.Use(A::Knock, true) && T.Use(A::Next, true) && T.Use(A::Slap, true));
        assert(T.Use(A::Next, true) && T.Use(A::Reply, true) && T.Cursor == 4);
        assert(FCoastNinePuzzle::Complete(T.Verse[0]) && T.Can(A::Call, true));

        // Call across the quay. An echo of the first verse is not a reply.
        assert(T.Use(A::Call, true) && T.Window == 1 && T.Cursor == 0);
        for (A Step : {A::Knock, A::Next, A::Slap, A::Next, A::Reply}) assert(T.Use(Step, true));
        assert(T.Verse[1] == T.Verse[0] && !T.Duet());
        assert(T.Use(A::Listen, true) && !T.Can(A::Keep, true));
        // Change the reply: reply, slap, rest, knock, knock.
        assert(T.Use(A::Previous, true) && T.Use(A::Previous, true) && T.Use(A::Previous, true));
        assert(T.Use(A::Previous, true) && T.Cursor == 0);
        for (A Step : {A::Reply, A::Slap, A::Rest, A::Knock, A::Knock}) assert(T.Use(Step, true));
        assert(T.Verse[1] == (P::FPhrase{S::Reply, S::Slap, S::Rest, S::Knock, S::Knock}) && T.Duet());
        assert(!T.Can(A::Keep, true) && T.Use(A::Listen, true) && T.HeardVerses() && T.Use(A::Keep, true));
        assert(!T.Can(A::Keep, true) && T.HasKept);

        // Rejoined, Ten holds both verses and plays them in order.
        assert(T.Use(A::Regroup, true) && !T.Split && T.Verse == T.Kept && !T.AtWindow[0] && !T.AtWindow[1]);
        for (int Beat = 0; Beat < P::Beats; ++Beat)
            assert(P::BeatSound(T.Verse, Beat) == T.Kept[Beat / 5][Beat % 5]);

        P Read;
        assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Kept == T.Kept);
        auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] |= 8; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 5; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[11] = Bad[9]; Bad[12] = Bad[10]; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[10] = 4; assert(!P::Decode(Bad, Read));
    }
    P Fresh, Read;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.HasKept && !Read.Split);
    std::puts("Ten duet corner: both window orders, call across, echo refused, listen-before-keep, rejoin and save records passed.");
    return 0;
}
