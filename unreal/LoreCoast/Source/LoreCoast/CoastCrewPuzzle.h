#pragma once

#include <array>
#include <cstdint>

// Each bit identifies one of the five physical cells, for the lifetime of the relay.
// The layout partitions that fixed supply. Boarding only moves a whole group.
class FCoastCrewPuzzle
{
public:
    enum class ELayout : std::uint8_t { TwoAndThree, TwoTwoOne, FourAndOne };
    using FRecord = std::array<std::uint8_t, 8>;
    static constexpr unsigned AllCells = 31;

    bool EarnShoreCrew()
    {
        if (bShoreCrew) return false;
        bShoreCrew = true;
        return true;
    }

    bool HasShoreCrew() const { return bShoreCrew; }
    bool HasFive() const { return bFive; }
    bool IsWelcomed() const { return bWelcomed; }
    unsigned Boarded() const { return BoardedCells; }

    static int Count(unsigned Bits)
    {
        int Total = 0;
        for (; Bits; Bits &= Bits - 1) ++Total;
        return Total;
    }

    std::array<unsigned, 3> Groups() const
    {
        switch (Layout)
        {
        case ELayout::TwoAndThree: return {3, 28, 0};  // {0,1} and {2,3,4}
        case ELayout::TwoTwoOne: return {3, 12, 16};
        case ELayout::FourAndOne: return {15, 16, 0};
        }
        return {};
    }

    bool CanBoard(int Slot) const
    {
        if (!bShoreCrew || Slot < 0 || Slot >= 3) return false;
        const unsigned Party = Groups()[Slot];
        return Party && !(BoardedCells & Party);
    }
    bool Board(int Slot)
    {
        if (!CanBoard(Slot)) return false;
        BoardedCells |= Groups()[Slot];
        return true;
    }
    bool CanSplit() const { return bShoreCrew && Layout == ELayout::TwoAndThree && !(BoardedCells & 28); }
    bool SplitThree()
    {
        if (!CanSplit()) return false;
        Layout = ELayout::TwoTwoOne;
        return true;
    }
    bool CanMix() const { return bShoreCrew && Layout == ELayout::TwoTwoOne && !(BoardedCells & 15); }
    bool MixTwos()
    {
        if (!CanMix()) return false;
        Layout = ELayout::FourAndOne;
        return true;
    }
    bool CanWelcome() const { return BoardedCells == AllCells && !bWelcomed; }
    bool WelcomeFive()
    {
        if (!CanWelcome()) return false;
        bFive = true;
        bWelcomed = true;
        return true;
    }

    bool CanRestart() const
    {
        return bShoreCrew && (BoardedCells || Layout != ELayout::TwoAndThree);
    }
    bool Restart()
    {
        if (!CanRestart()) return false;
        Layout = ELayout::TwoAndThree;
        BoardedCells = 0;
        bWelcomed = false;
        return true;
    }

    FRecord Encode() const
    {
        return {'L', 'C', 1, std::uint8_t(bShoreCrew), static_cast<std::uint8_t>(Layout),
            static_cast<std::uint8_t>(BoardedCells), std::uint8_t(bFive), std::uint8_t(bWelcomed)};
    }

    static bool Decode(const FRecord& Bytes, FCoastCrewPuzzle& Out)
    {
        if (Bytes[0] != 'L' || Bytes[1] != 'C' || Bytes[2] != 1 ||
            Bytes[3] > 1 || Bytes[4] > static_cast<unsigned>(ELayout::FourAndOne) ||
            Bytes[5] > AllCells || Bytes[6] > 1 || Bytes[7] > 1) return false;
        if (!Bytes[3] && (Bytes[4] || Bytes[5] || Bytes[6] || Bytes[7])) return false;
        if (Bytes[7] && (!Bytes[6] || Bytes[5] != AllCells)) return false;
        FCoastCrewPuzzle Candidate;
        Candidate.bShoreCrew = Bytes[3] != 0;
        Candidate.Layout = static_cast<ELayout>(Bytes[4]);
        Candidate.BoardedCells = Bytes[5];
        Candidate.bFive = Bytes[6] != 0;
        Candidate.bWelcomed = Bytes[7] != 0;
        for (unsigned Party : Candidate.Groups())
        {
            const unsigned InBoat = Candidate.BoardedCells & Party;
            if (InBoat && InBoat != Party) return false;
        }
        Out = Candidate;
        return true;
    }

private:
    ELayout Layout = ELayout::TwoAndThree;
    unsigned BoardedCells = 0;
    bool bShoreCrew = false;
    bool bFive = false;
    bool bWelcomed = false;
};
