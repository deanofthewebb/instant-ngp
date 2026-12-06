#include "../Source/LoreCoast/CoastAlbumProgress.h"
#include "../Source/LoreCoast/CoastCabPacking.h"
#include "../Source/LoreCoast/CoastCrewPuzzle.h"
#include "../Source/LoreCoast/CoastSevenPuzzle.h"
#include <cassert>
#include <iostream>
#include <set>

using State = ECoastAlbumEntryState;
using Crew = FCoastCrewPuzzle;

static std::set<int> ReadAlbum(const Crew& Progress, bool EarnedSix = false, bool AtTheatre = false, bool EarnedSeven = false, bool EarnedEight = false, bool EarnedNine = false, bool EarnedTen = false, bool EarnedTwelve = false, bool EarnedFifteen = false, bool EarnedEighteen = false, bool EarnedTwenty = false, bool EarnedTwentyOne = false, unsigned long long LaterKept = 0)
{
    const auto Before = Progress.Encode();
    std::set<int> Owned;
    for (int Number = 1; Number <= 100; ++Number)
    {
        const State Entry = CoastAlbumEntryState(Number, Progress.HasShoreCrew(), Progress.HasFive(), EarnedSix, AtTheatre, EarnedSeven, EarnedEight, EarnedNine, EarnedTen, EarnedTwelve, EarnedFifteen, EarnedEighteen, EarnedTwenty, EarnedTwentyOne, LaterKept);
        if (Entry == State::InCrew) Owned.insert(Number);
        const bool Later = Number == 24 || Number == 25 || Number == 27 || Number == 30 || Number == 34 || Number == 35 || Number == 36 ||
            Number == 40 || Number == 42 || Number == 45 || Number == 48 || Number == 50;
        if ((Number > 10 && Number != 12 && Number != 15 && Number != 18 && Number != 20 && Number != 21 && !Later) || (Later && !EarnedTwentyOne) || (Number == 21 && !(EarnedNine && EarnedTen && EarnedTwelve && EarnedFifteen && EarnedEighteen && EarnedTwenty)) || (Number == 20 && !(EarnedNine && EarnedTen && EarnedTwelve && EarnedFifteen && EarnedEighteen)) || (Number == 18 && !(EarnedNine && EarnedTen && EarnedTwelve && EarnedFifteen)) || (Number == 15 && !(EarnedNine && EarnedTen && EarnedTwelve)) || (Number >= 8 && !EarnedSeven) || (Number == 10 && !EarnedNine) || (Number == 12 && !(EarnedNine && EarnedTen)) || (Number == 7 && !AtTheatre)) assert(Entry == State::Story);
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

    FCoastCabPacking Case;
    using A = FCoastCabPacking::EAction;
    assert(CoastAlbumEntryState(6,false,false,true)==State::Story);
    assert(CoastAlbumEntryState(6,true,true)==State::AtTheCabStand);
    for (auto I : {A::InviteB,A::InviteC,A::InviteA,A::FormCab,A::Join,A::Lift,A::Split,A::Brace})
    {
        assert(Case.Apply(I));
        assert(ReadAlbum(Reopened, Case.EarnedSix)==(std::set<int>{1,2,3,5}));
    }
    assert(Case.Apply(A::Clip) && Case.EarnedSix);
    assert(Case.Apply(A::Unclip));
    FCoastCabPacking ReloadedCase;
    assert(FCoastCabPacking::Decode(Case.Encode(),ReloadedCase));
    assert(ReadAlbum(Reopened,ReloadedCase.EarnedSix)==(std::set<int>{1,2,3,5,6}));

    assert(CoastAlbumEntryState(7,true,true,true,false,true)==State::Story);
    assert(CoastAlbumEntryState(7,true,true,false,true,true)==State::Story);
    assert(CoastAlbumEntryState(7,true,true,true,true,false)==State::AtTheTheatre);
    FCoastSevenPuzzle Theatre;
    using T=FCoastSevenPuzzle::EAction;
    for (T Action : {T::Begin,T::Regroup,T::BraceFeet,T::HoldRail,T::TowardLamp,T::TowardLamp})
        assert(Theatre.Use(Action,3));
    for (int I=0;I<5;++I)
    {
        assert(Theatre.Observe(FCoastSevenPuzzle::ShadowWidth(I)));
        if (I<4) assert(Theatre.Use(T::TowardScreen,3));
    }
    assert(ReadAlbum(Reopened,true,true,Theatre.Favorite>=0).count(7)==0);
    assert(Theatre.Use(T::KeepOutline,3) && Theatre.Use(T::Regroup,3));
    FCoastSevenPuzzle Restored;
    assert(FCoastSevenPuzzle::Decode(Theatre.Encode(),Restored));
    assert(ReadAlbum(Reopened,true,true,Restored.Favorite>=0)==(std::set<int>{1,2,3,5,6,7}));

    assert(CoastAlbumEntryState(8,true,true,true,true,true,false)==State::AtTheCourtyard);
    assert(CoastAlbumEntryState(8,true,true,true,true,false,true)==State::Story);
    assert(ReadAlbum(Reopened,true,true,true,true)==(std::set<int>{1,2,3,5,6,7,8}));
    // Nine joins with a kept phrase whether or not the courtyard shade was kept.
    assert(CoastAlbumEntryState(9,true,true,true,true,true,false,false)==State::AtTheBench);
    assert(CoastAlbumEntryState(9,true,true,true,true,false,true,true)==State::Story);
    assert(ReadAlbum(Reopened,true,true,true,false,true)==(std::set<int>{1,2,3,5,6,7,9}));
    assert(ReadAlbum(Reopened,true,true,true,true,true)==(std::set<int>{1,2,3,5,6,7,8,9}));
    // Ten follows Nine's kept phrase.
    assert(CoastAlbumEntryState(10,true,true,true,true,true,false,true,false)==State::AtTheWindows);
    assert(CoastAlbumEntryState(10,true,true,true,true,true,true,false,true)==State::Story);
    assert(ReadAlbum(Reopened,true,true,true,false,true,true)==(std::set<int>{1,2,3,5,6,7,9,10}));
    // Twelve follows Ten's kept duet, and joins once the crates are delivered and the balance tested.
    assert(CoastAlbumEntryState(12,true,true,true,true,true,false,true,true,false)==State::AtTheCrane);
    assert(CoastAlbumEntryState(12,true,true,true,true,true,true,true,false,true)==State::Story);
    assert(CoastAlbumEntryState(11,true,true,true,true,true,true,true,true,true)==State::Story);
    assert(ReadAlbum(Reopened,true,true,true,false,true,true,true)==(std::set<int>{1,2,3,5,6,7,9,10,12}));
    // Fifteen follows Twelve's delivered crates, and joins once the exhibit is confirmed.
    assert(CoastAlbumEntryState(15,true,true,true,true,true,false,true,true,true,false)==State::AtTheWorkbench);
    assert(CoastAlbumEntryState(15,true,true,true,true,true,true,true,true,false,true)==State::Story);
    assert(CoastAlbumEntryState(13,true,true,true,true,true,true,true,true,true,true)==State::Story);
    assert(ReadAlbum(Reopened,true,true,true,false,true,true,true,true)==(std::set<int>{1,2,3,5,6,7,9,10,12,15}));
    // Eighteen follows Fifteen's confirmed exhibit, and joins once the bridge opens both ways.
    assert(CoastAlbumEntryState(18,true,true,true,true,true,false,true,true,true,true,false)==State::AtTheLock);
    assert(CoastAlbumEntryState(18,true,true,true,true,true,true,true,true,true,false,true)==State::Story);
    assert(CoastAlbumEntryState(17,true,true,true,true,true,true,true,true,true,true,true)==State::Story);
    assert(ReadAlbum(Reopened,true,true,true,false,true,true,true,true,true)==(std::set<int>{1,2,3,5,6,7,9,10,12,15,18}));
    // Twenty follows Eighteen's bridge, and joins once the kept trail is walked.
    assert(CoastAlbumEntryState(20,true,true,true,true,true,false,true,true,true,true,true,false)==State::AtTheGarden);
    assert(CoastAlbumEntryState(20,true,true,true,true,true,true,true,true,true,true,false,true)==State::Story);
    assert(CoastAlbumEntryState(19,true,true,true,true,true,true,true,true,true,true,true,true)==State::Story);
    assert(ReadAlbum(Reopened,true,true,true,false,true,true,true,true,true,true)==(std::set<int>{1,2,3,5,6,7,9,10,12,15,18,20}));
    // Twenty-One follows Twenty's walked trail, and joins once the measured route is walked.
    assert(CoastAlbumEntryState(21,true,true,true,true,true,false,true,true,true,true,true,true,false)==State::AtTheOverlook);
    assert(CoastAlbumEntryState(21,true,true,true,true,true,true,true,true,true,true,true,false,true)==State::Story);
    assert(CoastAlbumEntryState(22,true,true,true,true,true,true,true,true,true,true,true,true,true)==State::Story);
    assert(ReadAlbum(Reopened,true,true,true,false,true,true,true,true,true,true,true)==(std::set<int>{1,2,3,5,6,7,9,10,12,15,18,20,21}));
    // The later main missions follow one another: each waits at its place once the one before is complete.
    const auto At=[](int Number,bool TwentyOne,unsigned long long Kept)
    {
        return CoastAlbumEntryState(Number,true,true,true,true,true,false,true,true,true,true,true,true,TwentyOne,Kept);
    };
    assert(At(24,true,0)==State::AtTheNextPlace && At(24,false,0)==State::Story && At(25,true,0)==State::Story);
    assert(At(24,true,1ull<<24)==State::InCrew && At(25,true,1ull<<24)==State::AtTheNextPlace && At(27,true,1ull<<24)==State::Story);
    assert(At(26,true,~0ull)==State::Story && At(50,true,1ull<<48)==State::AtTheNextPlace && At(50,true,(1ull<<48)|(1ull<<50))==State::InCrew);
    assert(At(50,true,1ull<<50)==State::Story && At(51,true,~0ull)==State::Story);
    assert(ReadAlbum(Reopened,true,true,true,false,true,true,true,true,true,true,true,(1ull<<24)|(1ull<<25))==(std::set<int>{1,2,3,5,6,7,9,10,12,15,18,20,21,24,25}));
    std::set<Crew::FRecord> Seen;
    Explore(Fresh, Seen);
    assert(Seen.size() > 20);
    std::cout << "Album reads preserve all " << Seen.size()
              << " reachable crew checkpoints; legacy saves, formation-only Four and durable Five passed.\n";
}
