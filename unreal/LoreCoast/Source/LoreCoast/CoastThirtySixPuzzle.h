#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

// Thirty-Six and the pavilion floor for the evening show. The floor plan lies
// on its planning table, held still by two floor latches. Thirty-Six splits
// into two Eighteens, one to stand on each latch, and the plan comes free only
// while both are held at once: 18 + 18 = 36. Rejoined on the clear planning
// mat, Thirty-Six turns the six-by-six plan a quarter turn at a time. Of the
// four ways it can lie only one fits the pavilion: the screen faces the
// audience steps, the aisle meets the door, and the listening bench keeps out
// of the doorway. A turn that does not fit names the piece to look at. The
// fitting plan's route is walked from the door along the aisle to the bench,
// and only then can the plan be locked for the show.
struct FCoastThirtySixPuzzle
{
    enum class EAction { Begin, Regroup, LeftLatch, RightLatch, Turn, TurnBack, Walk, Lock, Back };
    enum class EPiece : std::uint8_t { None, Screen, Aisle, Bench };
    using FRecord = std::array<std::uint8_t, 8>;
    // A position on the floor: X counts columns from the door wall, Y counts rows from the audience steps.
    struct FSpot { int X, Y; };
    static constexpr int Cells = 36, Group = 18, Side = 6, Quarters = 4;

    // The pavilion itself never turns: a door in the left wall, one row back from the front,
    // and the audience steps along the front.
    static constexpr FSpot Door{0, 1}, TowardSteps{0, -1};
    // The plan as it was found: the screen along the right wall, looking across the room; the aisle
    // from its door end at the back wall to its bench end; the listening bench in the front row.
    static constexpr std::array<FSpot, 4> Screen{{{5, 4}, {5, 3}, {5, 2}, {5, 1}}};
    static constexpr FSpot ScreenLooks{-1, 0};
    static constexpr std::array<FSpot, 7> Aisle{{{1, 5}, {1, 4}, {1, 3}, {1, 2}, {1, 1}, {2, 1}, {3, 1}}};
    static constexpr std::array<FSpot, 2> Bench{{{3, 0}, {4, 0}}};
    // Positions under the three pieces; the rest of the thirty-six stay open floor for the audience.
    static constexpr int Taken = int(Screen.size() + Aisle.size() + Bench.size());

    bool Active = false, Split = false, Freed = false, Walked = false, Locked = false;
    std::array<bool, 2> Hold{false, false};   // an Eighteen stands on the left (0) or right (1) floor latch
    int Turn = 0;                             // quarter turns clockwise since the plan was found, 0 to 3

    // Thirty-Six stands six cells wide and six tall. The left three columns leave as one
    // Eighteen and the right three as the other, each in Eighteen's own reading order.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : (Id % Side) / 3; }
    static constexpr int IndexInGroup(int Id) { return Id < 0 || Id >= Cells ? -1 : (Id / Side) * 3 + Id % 3; }

    static constexpr int Wrapped(int Quarter) { return ((Quarter % Quarters) + Quarters) % Quarters; }
    static constexpr bool Same(FSpot A, FSpot B) { return A.X == B.X && A.Y == B.Y; }
    // Where a position of the found plan lies after quarter turns clockwise, seen from above with the back wall on top.
    static constexpr FSpot Turned(FSpot S, int Quarter)
    {
        for (int Q = Wrapped(Quarter); Q > 0; --Q) S = FSpot{S.Y, Side - 1 - S.X};
        return S;
    }
    // The way a piece looks after the same turns.
    static constexpr FSpot Facing(FSpot Way, int Quarter)
    {
        for (int Q = Wrapped(Quarter); Q > 0; --Q) Way = FSpot{Way.Y, -Way.X};
        return Way;
    }
    template <std::size_t N> static constexpr bool InDoorway(const std::array<FSpot, N>& Piece, int Quarter)
    {
        for (const FSpot& S : Piece) if (Same(Turned(S, Quarter), Door)) return true;
        return false;
    }
    // The three things a plan must do to fit the pavilion.
    static constexpr bool ScreenFacesSteps(int Quarter) { return Same(Facing(ScreenLooks, Quarter), TowardSteps); }
    static constexpr bool AisleMeetsDoor(int Quarter) { return Same(Turned(Aisle[0], Quarter), Door); }
    static constexpr bool BenchInDoorway(int Quarter) { return InDoorway(Bench, Quarter); }
    static constexpr bool ScreenInDoorway(int Quarter) { return InDoorway(Screen, Quarter); }
    static constexpr bool Fits(int Quarter) { return ScreenFacesSteps(Quarter) && AisleMeetsDoor(Quarter) && !BenchInDoorway(Quarter); }
    // The piece to look at when a turn does not fit: whatever stands in the doorway, then an aisle
    // that misses the door, then a screen that looks away from the steps.
    static constexpr EPiece Wrong(int Quarter)
    {
        if (BenchInDoorway(Quarter)) return EPiece::Bench;
        if (ScreenInDoorway(Quarter)) return EPiece::Screen;
        if (!AisleMeetsDoor(Quarter)) return EPiece::Aisle;
        return ScreenFacesSteps(Quarter) ? EPiece::None : EPiece::Screen;
    }

    int Held() const { return int(Hold[0]) + int(Hold[1]); }
    bool Fits() const { return Fits(Turn); }
    EPiece Wrong() const { return Wrong(Turn); }
    bool Complete() const { return Locked; }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        case EAction::LeftLatch: case EAction::RightLatch: return Split;
        // The plan turns only for Thirty-Six, whole on the planning mat, once the latches have let go.
        case EAction::Turn: case EAction::TurnBack: return !Split && Freed && !Locked;
        // Only a plan that fits has a way in from the door.
        case EAction::Walk: return !Split && Freed && Fits();
        case EAction::Lock: return !Split && Freed && Fits() && Walked && !Locked;
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        case EAction::Regroup: Split = !Split; Hold = {false, false}; break;
        case EAction::LeftLatch: Hold[0] = !Hold[0]; break;
        case EAction::RightLatch: Hold[1] = !Hold[1]; break;
        // A plan that has been turned is a new plan: its route has not been walked yet.
        case EAction::Turn: Turn = (Turn + 1) % Quarters; Walked = false; break;
        case EAction::TurnBack: Turn = (Turn + Quarters - 1) % Quarters; Walked = false; break;
        case EAction::Walk: Walked = true; break;
        case EAction::Lock: Locked = true; break;
        case EAction::Back: Active = false; break;
        }
        // The paired latches let go only while both are held at once; after that the plan stays free.
        if (Split && Hold[0] && Hold[1]) Freed = true;
        return true;
    }

    FRecord Encode() const
    {
        return {'3', '6', 1,
            std::uint8_t(Active | (Split << 1) | (Hold[0] << 2) | (Hold[1] << 3) | (Freed << 4) | (Walked << 5) | (Locked << 6)),
            std::uint8_t(Turn), 0, 0, 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastThirtySixPuzzle& Out)
    {
        if (Bytes[0] != '3' || Bytes[1] != '6' || Bytes[2] != 1 || Bytes[3] > 127 || Bytes[4] >= Quarters ||
            Bytes[5] != 0 || Bytes[6] != 0 || Bytes[7] != 0) return false;
        FCoastThirtySixPuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.Hold = {(F & 4) != 0, (F & 8) != 0};
        Read.Freed = F & 16; Read.Walked = F & 32; Read.Locked = F & 64;
        Read.Turn = Bytes[4];
        if (!Read.Split && (Read.Hold[0] || Read.Hold[1])) return false;
        // Both latches held is exactly what frees the plan, and a held plan has never been turned.
        if (Read.Held() == 2 && !Read.Freed) return false;
        if (!Read.Freed && (Read.Turn != 0 || Read.Walked || Read.Locked)) return false;
        // Only a fitting plan is walked, and only a walked plan is locked.
        if ((Read.Walked && !Read.Fits()) || (Read.Locked && !Read.Walked)) return false;
        Out = Read;
        return true;
    }
};
