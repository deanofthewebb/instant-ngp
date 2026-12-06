#include "../Source/LoreCoast/CoastFifteenPuzzle.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <utility>
#include <vector>

int main()
{
    using P = FCoastFifteenPuzzle;
    using A = P::EAction;
    using S = P::ESound;
    const P::FPhrase NinePhrase{S::Knock, S::Rest, S::Slap, S::Reply, S::Rest};
    const P::FPhrase Verse{S::Knock, S::Rest, S::Slap, S::Rest, S::Reply};
    const P::FPhrase Reply{S::Reply, S::Slap, S::Rest, S::Knock, S::Knock};

    // Fifteen's cells: the left two columns leave as Ten in reading order, the right column as Five.
    unsigned TenSeen = 0, FiveSeen = 0;
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 15);
        const int G = P::GroupForCell(Id, true), K = P::IndexInGroup(Id);
        if (G == 10) { assert(K >= 0 && K < 10 && !(TenSeen & (1u << K))); TenSeen |= 1u << K; }
        else { assert(G == 5 && K >= 0 && K < 5 && !(FiveSeen & (1u << K))); FiveSeen |= 1u << K; }
    }
    assert(TenSeen == 1023 && FiveSeen == 31 && P::GroupForCell(15, true) == -1);
    assert(P::IndexInGroup(0) == 0 && P::IndexInGroup(1) == 1 && P::IndexInGroup(3) == 2 && P::IndexInGroup(14) == 4);

    // An incomplete phrase is never offered; a missing option is skipped when choosing.
    {
        P T;
        T.Offer(0, P::FPhrase{});
        T.Offer(2, Reply);
        T.Settle();
        assert(!T.Offered[0] && T.Offered[2] && T.Choice == 2);
        assert(T.Use(A::Begin, true) && T.Use(A::Regroup, true) && T.Use(A::FiveToTray, true));
        assert(!T.Can(A::NextPhrase, true) && !T.Can(A::PreviousPhrase, true) && T.Can(A::Listen, true));
    }

    P T;
    T.Offer(0, NinePhrase); T.Offer(1, Verse); T.Offer(2, Reply); T.Settle();
    assert(T.Choice == 0 && !T.Use(A::Begin, false) && T.Use(A::Begin, true));
    assert(!T.Can(A::Fold, true) && !T.Can(A::Cart, true) && T.Use(A::Regroup, true) && T.Split);
    // Ten steadies the screen before any panel folds; folding goes two panels at a time and can be undone.
    assert(!T.Can(A::Fold, true) && T.Use(A::TenToScreen, true) && T.AtScreen);
    assert(T.Use(A::Fold, true) && T.Use(A::Fold, true) && T.Folded == 2 && T.Use(A::Unfold, true) && T.Folded == 1);
    for (int K = 0; K < 4; ++K) assert(T.Use(A::Fold, true));
    assert(T.Cased() && !T.Can(A::Fold, true) && !T.Exhibit());
    // Rejoining without a packed phrase does not confirm the exhibit, and keeps the folded screen.
    assert(T.Use(A::Regroup, true) && !T.Split && !T.Confirmed && T.Cased() && !T.Can(A::Cart, true));
    assert(T.Use(A::Regroup, true) && !T.AtScreen && !T.AtTray);

    // Five checks each phrase on the tray; only a heard phrase can be packed.
    assert(!T.Can(A::Listen, true) && T.Use(A::FiveToTray, true));
    assert(!T.Can(A::Pack, true) && T.Use(A::NextPhrase, true) && T.Choice == 1 && T.Use(A::NextPhrase, true) && T.Choice == 2);
    assert(T.Use(A::NextPhrase, true) && T.Choice == 0 && T.Use(A::PreviousPhrase, true) && T.Choice == 2);
    assert(T.Use(A::Listen, true) && T.HeardChoice() && T.Use(A::Pack, true) && T.Packed && T.PackedFrom == 2 && T.Phrase == Reply);
    assert(!T.Can(A::Pack, true));
    // Choosing another phrase after packing needs another listen before it replaces the packed one.
    assert(T.Use(A::PreviousPhrase, true) && !T.Can(A::Pack, true) && T.Use(A::NextPhrase, true) && T.Choice == 2);

    assert(T.Use(A::Regroup, true) && T.Confirmed && T.Can(A::Cart, true) && T.Use(A::Cart, true) && T.CartTaken);
    // The cart has the exhibit: no folding or packing, and it leaves only once.
    assert(!T.Can(A::Cart, true) && T.Use(A::Regroup, true) && !T.Can(A::TenToScreen, true) && !T.Can(A::FiveToTray, true));
    assert(T.Use(A::Regroup, true) && !T.Split);
    // The exhibit keeps its own copy even if the workshop phrase changes later.
    T.Options[2] = Verse;
    assert(T.Phrase == Reply);

    P Read;
    assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Phrase == Reply && Read.CartTaken);
    // Reopening offers the saved phrases again in order; the saved choice survives.
    Read.Offer(0, NinePhrase); Read.Offer(1, Verse); Read.Offer(2, Reply); Read.Settle();
    assert(Read.Choice == T.Choice && Read.Encode() == T.Encode());
    auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[3] |= 128; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[4] = 6; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[5] = 3; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[5] = 0x30; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[3] &= ~16; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[3] &= ~32; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[3] |= 4; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[6] = 0; Bad[7] = 0; assert(!P::Decode(Bad, Read));
    Bad = T.Encode(); Bad[9] = 1; assert(!P::Decode(Bad, Read));

    // Every reachable state survives the save record. A heard phrase is part of the state but not of the save.
    std::set<std::pair<P::FRecord, bool>> Reached;
    std::vector<P> Frontier;
    P Fresh;
    Fresh.Offer(0, NinePhrase); Fresh.Offer(1, Verse); Fresh.Offer(2, Reply);
    Frontier.push_back(Fresh);
    while (!Frontier.empty())
    {
        P State = Frontier.back();
        Frontier.pop_back();
        if (!Reached.insert({State.Encode(), State.HeardChoice()}).second) continue;
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode());
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == State.Encode() && Next.HeardChoice() == State.HeardChoice()); continue; }
            if (A(Act) == A::Fold || A(Act) == A::Unfold) assert(State.AtScreen && State.Split);
            if (Next.Confirmed && !State.Confirmed) assert(State.Exhibit() && A(Act) == A::Regroup);
            Frontier.push_back(Next);
        }
    }
    assert(Reached.size() > 300);
    assert(P::Decode(P{}.Encode(), Read) && !Read.Packed && !Read.Split);
    std::printf("Fifteen portable harbor: Ten at the screen, five folds of two, phrase choice and listen-before-pack, confirm, cart, %zu save states passed.\n",
        Reached.size());
    return 0;
}
