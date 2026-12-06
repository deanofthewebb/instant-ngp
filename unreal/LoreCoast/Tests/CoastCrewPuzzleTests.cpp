#include "../Source/LoreCoast/CoastCrewPuzzle.h"
#include "../Source/LoreCoast/CoastFiveGreeting.h"
#include <cassert>
#include <set>

using FPuzzle = FCoastCrewPuzzle;

static void Explore(FPuzzle Puzzle, std::set<FPuzzle::FRecord>& Seen)
{
    if (!Seen.insert(Puzzle.Encode()).second) return;
    const auto Parties = Puzzle.Groups();
    unsigned IDs = 0;
    for (unsigned Party : Parties)
    {
        assert(!(IDs & Party));
        IDs |= Party;
        assert(!(Party & Puzzle.Boarded()) || (Party & Puzzle.Boarded()) == Party);
    }
    assert(IDs == FPuzzle::AllCells);
    FPuzzle Loaded;
    assert(FPuzzle::Decode(Puzzle.Encode(), Loaded) && Loaded.Encode() == Puzzle.Encode());
    for (int Slot = 0; Slot < 3; ++Slot)
    {
        auto Next = Loaded;
        if (!Next.Board(Slot)) continue;
        assert(!Next.Board(Slot));
        assert(FPuzzle::Count(Next.Boarded()) == FPuzzle::Count(Puzzle.Boarded()) + FPuzzle::Count(Parties[Slot]));
        Explore(Next, Seen);
    }
    for (auto Change : {&FPuzzle::EarnShoreCrew, &FPuzzle::SplitThree, &FPuzzle::MixTwos, &FPuzzle::WelcomeFive, &FPuzzle::Restart})
    {
        auto Next = Loaded;
        if ((Next.*Change)()) Explore(Next, Seen);
    }
}

int main()
{
    using FGreeting = FCoastFiveGreeting;
    assert(FGreeting::At(0.f).Roll == 0.f && FGreeting::At(0.f).Turn == 0.f);
    assert(FGreeting::At(.16f).Roll > 0.f && FGreeting::At(.16f).Turn < 0.f);
    assert(FGreeting::At(.42f).Roll == -12.f && FGreeting::At(.60f).Turn == 8.f);
    assert(FGreeting::At(.90f).Roll > 0.f);
    assert(FGreeting::At(FGreeting::End).Roll == 0.f && FGreeting::At(FGreeting::End + 1.f).Turn == 0.f);
    FPuzzle Locked;
    assert(!Locked.Board(0) && !Locked.SplitThree() && !Locked.MixTwos() && !Locked.WelcomeFive());
    std::set<FPuzzle::FRecord> Seen;
    Explore(Locked, Seen);
    // Every accepted save must represent an actually reachable state.
    for (int Shore = 0; Shore <= 1; ++Shore)
        for (int Layout = 0; Layout < 3; ++Layout)
            for (int Mask = 0; Mask <= 31; ++Mask)
                for (int Five = 0; Five <= 1; ++Five)
                for (int Welcome = 0; Welcome <= 1; ++Welcome)
                {
                    FPuzzle::FRecord Bytes{'L','C',1, std::uint8_t(Shore),std::uint8_t(Layout),
                        std::uint8_t(Mask),std::uint8_t(Five),std::uint8_t(Welcome)};
                    FPuzzle Restored;
                    assert(FPuzzle::Decode(Bytes, Restored) == (Seen.count(Bytes) != 0));
                }
    for (bool Split : {false, true})
        for (int First : {0, 1})
        {
            FPuzzle P;
            assert(P.EarnShoreCrew());
            if (Split) { assert(P.SplitThree() && P.MixTwos()); }
            assert(P.Board(First));
            assert(!P.WelcomeFive());
            FPuzzle Reload;
            assert(FPuzzle::Decode(P.Encode(), Reload));
            assert(Reload.Board(1 - First) && Reload.WelcomeFive() && !Reload.WelcomeFive());
            assert(Reload.HasFive() && Reload.HasShoreCrew() && Reload.Boarded() == 31);
            assert(Reload.Restart() && Reload.HasFive() && Reload.HasShoreCrew() && !Reload.IsWelcomed());
            assert(FPuzzle::Decode(Reload.Encode(), P) && P.HasFive() && P.Boarded() == 0);
        }
    auto Invalid = Locked.Encode();
    Invalid[2] = 99;
    assert(!FPuzzle::Decode(Invalid, Locked));
}
