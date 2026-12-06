#include "../Source/LoreCoast/CoastAlbumProgress.h"
#include "../Source/LoreCoast/CoastCrewPuzzle.h"
#include <cassert>
#include <iostream>
#include <set>

using State = ECoastAlbumEntryState;
using Crew = FCoastCrewPuzzle;

static std::set<int> ReadAlbum(const Crew& Progress)
{
    const auto Before = Progress.Encode();
    std::set<int> Owned;
    for (int Number = 1; Number <= 100; ++Number)
    {
        const State Entry = CoastAlbumEntryState(Number, Progress.HasShoreCrew(), Progress.HasFive());
        if (Entry == State::InCrew) Owned.insert(Number);
        if (Number > 5) assert(Entry == State::Story);
        if (Number == 4) assert(Entry != State::InCrew && Entry != State::AtTheFerry);
    }
    assert(Progress.Encode() == Before);
    return Owned;
}

static void Explore(const Crew& Progress, std::set<Crew::FRecord>& Seen)
{
    if (!Seen.insert(Progress.Encode()).second) return;
    const auto Owned = ReadAlbum(Progress);
    Crew Reopened;
    assert(Crew::Decode(Progress.Encode(), Reopened));
    assert(ReadAlbum(Reopened) == Owned);
    for (int Slot = 0; Slot < 3; ++Slot)
    {
        auto Next = Progress;
        if (Next.Board(Slot))
        {
            assert(ReadAlbum(Next) == Owned);
            Explore(Next, Seen);
        }
    }
    for (auto Action : {&Crew::SplitThree, &Crew::MixTwos, &Crew::Restart})
    {
        auto Next = Progress;
        if ((Next.*Action)())
        {
            assert(ReadAlbum(Next) == Owned);
            Explore(Next, Seen);
        }
    }
    auto Earned = Progress;
    if (Earned.EarnShoreCrew())
    {
        assert(ReadAlbum(Earned) == (std::set<int>{1, 2, 3}));
        Explore(Earned, Seen);
    }
    auto Welcomed = Progress;
    if (Welcomed.WelcomeFive())
    {
        assert(ReadAlbum(Welcomed) == (std::set<int>{1, 2, 3, 5}));
        Explore(Welcomed, Seen);
    }
}

int main()
{
    Crew Fresh;
    assert(ReadAlbum(Fresh).empty());
    assert(CoastAlbumEntryState(1, false, false) == State::AtTheFerry);
    assert(CoastAlbumEntryState(5, false, false) == State::AtTheFerry);
    assert(CoastAlbumEntryState(4, false, false) == State::Story);
    assert(CoastAlbumEntryState(0, true, true) == State::Story);
    assert(CoastAlbumEntryState(101, true, true) == State::Story);

    // Literal existing version-1 checkpoints, not records made by new album code.
    const Crew::FRecord OldFresh{'L', 'C', 1, 0, 0, 0, 0, 0};
    const Crew::FRecord OldFourAndOne{'L', 'C', 1, 1, 2, 16, 0, 0};
    const Crew::FRecord OldWelcomedFive{'L', 'C', 1, 1, 0, 31, 1, 1};
    const Crew::FRecord OldFiveAfterRestart{'L', 'C', 1, 1, 0, 0, 1, 0};
    Crew Loaded;
    assert(Crew::Decode(OldFresh, Loaded) && ReadAlbum(Loaded).empty());
    assert(Crew::Decode(OldFourAndOne, Loaded));
    assert(ReadAlbum(Loaded) == (std::set<int>{1, 2, 3}));
    assert(CoastAlbumEntryState(4, Loaded.HasShoreCrew(), Loaded.HasFive()) == State::Formation);
    assert(Crew::Decode(OldWelcomedFive, Loaded));
    assert(ReadAlbum(Loaded) == (std::set<int>{1, 2, 3, 5}));
    assert(Loaded.Restart() && !Loaded.IsWelcomed() && Loaded.HasFive());
    Crew Reopened;
    assert(Crew::Decode(OldFiveAfterRestart, Reopened));
    const Crew::FRecord MigratedFiveAfterRestart{'L', 'C', 2, 1, 0, 0, 1, 0};
    assert(Loaded.Encode() == MigratedFiveAfterRestart);
    assert(Reopened.Encode() == MigratedFiveAfterRestart);
    assert(ReadAlbum(Reopened) == ReadAlbum(Loaded));

    // A rejected checkpoint must leave the last known state intact.
    const auto Good = Reopened.Encode();
    auto Invalid = Good;
    Invalid[2] = 99;
    assert(!Crew::Decode(Invalid, Reopened));
    assert(Reopened.Encode() == Good);
    assert(ReadAlbum(Reopened) == (std::set<int>{1, 2, 3, 5}));

    std::set<Crew::FRecord> Seen;
    Explore(Fresh, Seen);
    assert(Seen.size() > 20);
    std::cout << "Album reads preserve all " << Seen.size()
              << " reachable crew checkpoints; legacy saves, formation-only Four and durable Five passed.\n";
}
