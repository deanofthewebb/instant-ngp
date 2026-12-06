#include "../Source/LoreCoast/CoastNinePuzzle.h"
#include <cassert>
#include <cstdio>

int main()
{
    using P = FCoastNinePuzzle;
    using A = P::EAction;
    using S = P::ESound;

    // Nine's nine cells: five travel as Five, four as Four, none are lost.
    unsigned Counts[10]{};
    for (int Id = 0; Id < 9; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 9);
        ++Counts[P::GroupForCell(Id, true)];
    }
    assert(Counts[5] == 5 && Counts[4] == 4 && P::GroupForCell(9, true) == 0 && P::Beats == 9);
    // Each departing group fills its own positions exactly once.
    unsigned FiveSeen = 0, FourSeen = 0;
    for (int Id = 0; Id < 9; ++Id)
    {
        const int K = P::IndexInGroup(Id);
        unsigned& Seen = P::InFour(Id) ? FourSeen : FiveSeen;
        assert(K >= 0 && !(Seen & (1u << K)));
        Seen |= 1u << K;
    }
    assert(FiveSeen == 31 && FourSeen == 15 && P::IndexInGroup(9) == -1);
    // Four is the upper right square: both of its rows sit directly above one another.
    assert(P::InFour(4) && P::InFour(5) && P::InFour(7) && P::InFour(8) && !P::InFour(6) && !P::InFour(3));

    // Which rests are intentional silences.
    assert(!P::Complete({S::Knock, S::Slap, S::Reply, S::Rest, S::Rest}));
    assert(!P::Complete({S::Rest, S::Knock, S::Slap, S::Reply, S::Rest}));
    assert(!P::Complete({S::Knock, S::Rest, S::Knock, S::Rest, S::Slap}));
    assert(P::Complete({S::Knock, S::Rest, S::Slap, S::Rest, S::Reply}));
    assert(P::Complete({S::Rest, S::Knock, S::Rest, S::Slap, S::Reply}));
    assert(P::Complete({S::Reply, S::Slap, S::Knock, S::Rest, S::Reply}));

    for (int Order = 0; Order < 2; ++Order)
    {
        P N;
        assert(!N.Use(A::Begin, false) && N.Use(A::Begin, true) && !N.Use(A::Begin, true));
        assert(!N.Use(A::FiveToTray, true) && !N.Use(A::Knock, true) && !N.Use(A::Listen, true));
        assert(N.Use(A::Regroup, true) && N.Split);
        // Either friend can take a station first. Only Five's tray accepts sounds.
        const A First = Order ? A::FourToWheel : A::FiveToTray;
        const A Second = Order ? A::FiveToTray : A::FourToWheel;
        assert(N.Use(First, true) && !N.Ready());
        assert(N.Can(A::Knock, true) == (First == A::FiveToTray));
        assert(N.Use(Second, true) && N.Ready());

        // Place knock, rest, slap, rest, reply. The cursor advances after each choice.
        assert(!N.Use(A::Rest, true) && N.Use(A::Knock, true) && N.Cursor == 1);
        assert(!N.Use(A::Previous, true) || N.Cursor == 0);
        if (N.Cursor == 0) assert(N.Use(A::Next, true));
        assert(N.Cursor == 1 && N.Use(A::Next, true) && N.Use(A::Slap, true) && N.Cursor == 3);
        assert(N.Use(A::Next, true) && N.Use(A::Reply, true) && N.Cursor == 4 && !N.Use(A::Next, true));
        assert(P::Complete(N.Draft) && !N.Can(A::Keep, true));
        assert(N.Use(A::Listen, true) && N.HeardDraft() && N.Use(A::Keep, true) && N.HasKept);
        assert(!N.Can(A::Keep, true));

        // Changing a slot needs a fresh listen before a different phrase is kept.
        assert(N.Use(A::Previous, true) && N.Use(A::Knock, true) && !N.HeardDraft());
        assert(!N.Can(A::Keep, true) && N.Use(A::Listen, true) && N.Can(A::Keep, true));

        // Rejoining Nine brings the kept phrase back onto the tray. Nothing else is saved.
        assert(N.Use(A::Regroup, true) && !N.Split && N.Draft == N.Kept);
        assert(!N.FiveOnTray && !N.FourOnWheel && N.Cursor == 0);
        for (int Beat = 0; Beat < P::Beats; ++Beat)
            assert(P::BeatSound(N.Draft, Beat) == (Beat < 4 ? S::Rest : N.Kept[Beat - 4]));

        // The save round-trips exactly and refuses inconsistent records.
        P Read;
        assert(P::Decode(N.Encode(), Read) && Read.Encode() == N.Encode() && Read.Kept == N.Kept);
        auto Bad = N.Encode();
        Bad[2] = 2; assert(!P::Decode(Bad, Read));
        Bad = N.Encode(); Bad[4] = 5; assert(!P::Decode(Bad, Read));
        Bad = N.Encode(); Bad[3] |= 4; assert(!P::Decode(Bad, Read));
        Bad = N.Encode(); Bad[8] = 4; assert(!P::Decode(Bad, Read));
        Bad = N.Encode(); Bad[7] = 0; Bad[8] = 0; assert(!P::Decode(Bad, Read));
        assert(N.Use(A::Back, true) && !N.Active && N.Use(A::Begin, true) && N.HasKept);
    }
    // A fresh record has no phrase and no stations.
    P Fresh, Read;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.HasKept && !Read.Split);
    std::puts("Nine listening bench: both station orders, inner rests, listen-before-keep, rejoin and save records passed.");
    return 0;
}
