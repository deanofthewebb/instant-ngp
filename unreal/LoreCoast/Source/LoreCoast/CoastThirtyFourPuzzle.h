#pragma once

#include <array>
#include <cstdint>

// Thirty-Four and the inlet's two listening dishes. Thirty-Four splits into two
// Seventeens, one for the dish on each bank. A bell rings at one of the five
// buoys along the inlet, and each dish draws what it hears as a trace of
// seventeen marks. A dish aimed straight at the bell hears the whole pattern.
// For every buoy it is off it loses one more ring: the west dish from the end
// of the pattern and the east dish from its beginning. So the two traces agree
// on all seventeen marks only when both dishes point at the bell. Then the
// Seventeens record, one channel each. Rejoined, Thirty-Four compares the two
// channels, west on the left and east on the right: 17 + 17 = 34 marks.
struct FCoastThirtyFourPuzzle
{
    enum class EAction { Begin, Regroup, WestDish, EastDish, WestFarther, WestNearer, EastFarther, EastNearer, Record, Compare, Back };
    using FRecord = std::array<std::uint8_t, 8>;
    static constexpr int Cells = 34, Group = 17, Marks = 17, Buoys = 5, Rings = 10;
    static constexpr int West = 0, East = 1;
    // The bell is the fourth buoy from the near end. The dishes are found pointing elsewhere.
    static constexpr int Source = 3, FoundWest = 1, FoundEast = 2;

    bool Active = false, Split = false, Recorded = false, Compared = false;
    std::array<bool, 2> AtDish{false, false};       // a Seventeen listens at the west dish (0) or the east dish (1)
    std::array<int, 2> Aim{FoundWest, FoundEast};   // the buoy each dish points at, counted from the near end

    // Thirty-Four stands six cells wide: five full rows of white cells and four green cells in a
    // sixth row. The left three columns leave as the west Seventeen and the right three as the
    // east one. Each takes two of the green cells for its own short top row, so the two green
    // cells in the middle step one column to the right as they leave.
    static constexpr int GroupForCell(int Id, bool Apart)
    {
        return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : Id < 30 ? (Id % 6) / 3 : (Id - 30) / 2;
    }
    // A Seventeen counts its cells in rows of three from the floor: fifteen, and two more on top.
    static constexpr int IndexInGroup(int Id)
    {
        return Id < 0 || Id >= Cells ? -1 : Id < 30 ? (Id / 6) * 3 + Id % 3 : 15 + (Id - 30) % 2;
    }

    // The bell's pattern: ring, rest, ring, ring, rest, over and over. Ten rings in seventeen marks.
    static constexpr bool Rang(int Mark) { return Mark % 5 == 0 || Mark % 5 == 2 || Mark % 5 == 3; }
    static constexpr int RingsBefore(int Mark)
    {
        int Count = 0;
        for (int K = 0; K < Mark; ++K) Count += Rang(K);
        return Count;
    }
    // How many buoys an aim is away from the bell: the number of rings that dish loses.
    static constexpr int Off(int Buoy) { return Buoy < Source ? Source - Buoy : Buoy - Source; }
    // What a dish aimed at a buoy hears at a mark. The west dish loses the last rings, the east dish the first.
    static constexpr bool Hears(int Dish, int Buoy, int Mark)
    {
        return Rang(Mark) && (Dish == West ? RingsBefore(Mark) < Rings - Off(Buoy) : RingsBefore(Mark) >= Off(Buoy));
    }
    static constexpr int Agreement(int WestBuoy, int EastBuoy)
    {
        int Same = 0;
        for (int Mark = 0; Mark < Marks; ++Mark) Same += Hears(West, WestBuoy, Mark) == Hears(East, EastBuoy, Mark);
        return Same;
    }

    bool BothListening() const { return Split && AtDish[West] && AtDish[East]; }
    bool Trace(int Dish, int Mark) const { return Hears(Dish, Aim[Dish], Mark); }
    // The marks on which the two traces agree, whether or not anyone is listening.
    int Agree() const { return Agreement(Aim[West], Aim[East]); }
    bool Matched() const { return BothListening() && Agree() == Marks; }
    // What the board draws for a dish at a mark: the live trace while its Seventeen listens,
    // and the recorded channel once Thirty-Four carries the recording whole.
    bool Shown(int Dish, int Mark) const { return Split ? AtDish[Dish] && Trace(Dish, Mark) : Recorded && Rang(Mark); }
    bool Drawing(int Dish) const { return Split ? AtDish[Dish] : Recorded; }
    bool Complete() const { return Recorded && Compared; }

    static constexpr int DishFor(EAction A)
    {
        return A == EAction::WestDish || A == EAction::WestFarther || A == EAction::WestNearer ? West : East;
    }
    static constexpr int StepFor(EAction A) { return A == EAction::WestFarther || A == EAction::EastFarther ? 1 : -1; }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        case EAction::WestDish: case EAction::EastDish: return Split;
        // A dish turns only with its own Seventeen listening at it, one buoy at a time.
        case EAction::WestFarther: case EAction::WestNearer: case EAction::EastFarther: case EAction::EastNearer:
            return Split && AtDish[DishFor(A)] && Aim[DishFor(A)] + StepFor(A) >= 0 && Aim[DishFor(A)] + StepFor(A) < Buoys;
        // Only traces that agree on every mark are worth recording.
        case EAction::Record: return Matched() && !Recorded;
        // Comparing takes both channels in one head.
        case EAction::Compare: return !Split && Recorded;
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        case EAction::Regroup: Split = !Split; AtDish = {false, false}; break;
        case EAction::WestDish: case EAction::EastDish: AtDish[DishFor(A)] = !AtDish[DishFor(A)]; break;
        case EAction::WestFarther: case EAction::WestNearer: case EAction::EastFarther: case EAction::EastNearer:
            Aim[DishFor(A)] += StepFor(A);
            break;
        case EAction::Record: Recorded = true; break;
        case EAction::Compare: Compared = true; break;
        case EAction::Back: Active = false; break;
        }
        return true;
    }

    FRecord Encode() const
    {
        return {'T', 'F', 1, std::uint8_t(Active | (Split << 1) | (Recorded << 2) | (Compared << 3) | (AtDish[West] << 4) | (AtDish[East] << 5)),
            std::uint8_t(Aim[West]), std::uint8_t(Aim[East]), 0, 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastThirtyFourPuzzle& Out)
    {
        if (Bytes[0] != 'T' || Bytes[1] != 'F' || Bytes[2] != 1 || Bytes[3] > 63 || Bytes[4] >= Buoys || Bytes[5] >= Buoys ||
            Bytes[6] != 0 || Bytes[7] != 0) return false;
        FCoastThirtyFourPuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.Recorded = F & 4; Read.Compared = F & 8;
        Read.AtDish = {bool(F & 16), bool(F & 32)};
        Read.Aim = {int(Bytes[4]), int(Bytes[5])};
        // Only a Seventeen listens at a dish, and only a recording can have been compared.
        if ((!Read.Split && (Read.AtDish[West] || Read.AtDish[East])) || (Read.Compared && !Read.Recorded)) return false;
        Out = Read;
        return true;
    }
};
