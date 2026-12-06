#pragma once

#include <array>
#include <cstdint>

// Twenty-One on the garden overlook. The old map shows a path of twenty marks
// that ends at the rail. Twenty-One splits into Twenty and One. Twenty holds
// the old twenty-mark survey ribbon and stretches it along the path in four
// lengths of five. One walks to its end and looks for the step beyond: north
// is hedge and east is the rail, but south a stone leads on toward the inlet.
// There One marks the new end, one step past the old map: 20 + 1 = 21. The
// bend is traced on the chart the way it lies on the ground, and Twenty-One,
// rejoined, walks the measured route.
struct FCoastTwentyOnePuzzle
{
    enum class EWay : std::uint8_t { North, East, South };
    enum class EAction { Begin, Regroup, TwentyToRibbon, Stretch, Rewind, OneToEnd, StepNorth, StepEast, StepSouth,
        TraceNorth, TraceEast, TraceSouth, Walk, Back };
    using FRecord = std::array<std::uint8_t, 8>;
    static constexpr int Cells = 21, Old = 20, Lengths = 4, MarksPerLength = 5;
    static constexpr EWay Bend = EWay::South;

    bool Active = false, Split = false, AtRibbon = false, OneAtEnd = false, Flagged = false, Traced = false, Walked = false;
    int Stretched = 0;     // lengths of five marks laid along the path, 0 to 4
    unsigned Tried = 0;    // one bit for each way One has tried beyond the ribbon

    // Twenty-One's first twenty cells are Twenty's, in Twenty's own order; the last cell is One.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : Id < Old ? Old : 1; }
    static constexpr int IndexInGroup(int Id) { return Id < 0 || Id >= Cells ? -1 : Id < Old ? Id : 0; }
    static constexpr EWay WayFor(EAction A)
    {
        return A == EAction::StepNorth || A == EAction::TraceNorth ? EWay::North :
            A == EAction::StepEast || A == EAction::TraceEast ? EWay::East : EWay::South;
    }

    int Marks() const { return Stretched * MarksPerLength; }
    bool Laid() const { return Stretched == Lengths; }
    bool HasTried(EWay Way) const { return (Tried >> int(Way)) & 1u; }
    // The last trace that did not match the ground, for the hint; not saved.
    bool MissedTrace() const { return Missed; }
    bool Complete() const { return Traced && Walked; }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        case EAction::TwentyToRibbon: return Split;
        case EAction::Stretch: return Split && AtRibbon && Stretched < Lengths;
        // The ribbon stays down once One stands at its end or has tried a way beyond it.
        case EAction::Rewind: return Split && AtRibbon && Stretched > 0 && !OneAtEnd && Tried == 0;
        case EAction::OneToEnd: return Split && Laid();
        case EAction::StepNorth: case EAction::StepEast: case EAction::StepSouth:
            return Split && OneAtEnd && !Flagged && !HasTried(WayFor(A));
        case EAction::TraceNorth: case EAction::TraceEast: case EAction::TraceSouth: return Split && Flagged && !Traced;
        case EAction::Walk: return !Split && Traced;
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        Missed = false;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        case EAction::Regroup: Split = !Split; AtRibbon = OneAtEnd = false; break;
        case EAction::TwentyToRibbon: AtRibbon = !AtRibbon; break;
        case EAction::Stretch: ++Stretched; break;
        case EAction::Rewind: --Stretched; break;
        case EAction::OneToEnd: OneAtEnd = !OneAtEnd; break;
        case EAction::StepNorth: case EAction::StepEast: case EAction::StepSouth:
            Tried |= 1u << int(WayFor(A));
            if (WayFor(A) == Bend) Flagged = true;
            break;
        case EAction::TraceNorth: case EAction::TraceEast: case EAction::TraceSouth:
            if (WayFor(A) == Bend) Traced = true; else Missed = true;
            break;
        case EAction::Walk: Walked = true; break;
        case EAction::Back: Active = false; break;
        }
        return true;
    }

    FRecord Encode() const
    {
        return {'T', 'O', 1,
            std::uint8_t(Active | (Split << 1) | (AtRibbon << 2) | (OneAtEnd << 3) | (Flagged << 4) | (Traced << 5) | (Walked << 6)),
            std::uint8_t(Stretched), std::uint8_t(Tried), 0, 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastTwentyOnePuzzle& Out)
    {
        if (Bytes[0] != 'T' || Bytes[1] != 'O' || Bytes[2] != 1 || Bytes[3] > 127 || Bytes[4] > Lengths || Bytes[5] > 7 ||
            Bytes[6] != 0 || Bytes[7] != 0) return false;
        FCoastTwentyOnePuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.AtRibbon = F & 4; Read.OneAtEnd = F & 8;
        Read.Flagged = F & 16; Read.Traced = F & 32; Read.Walked = F & 64;
        Read.Stretched = Bytes[4]; Read.Tried = Bytes[5];
        if (!Read.Split && (Read.AtRibbon || Read.OneAtEnd)) return false;
        // One walks the whole ribbon before trying a way; the flag is the tried bend; the trace follows the flag.
        if ((Read.OneAtEnd || Read.Tried) && !Read.Laid()) return false;
        if (Read.Flagged != Read.HasTried(Bend)) return false;
        if ((Read.Traced && !Read.Flagged) || (Read.Walked && !Read.Traced)) return false;
        Out = Read;
        return true;
    }

private:
    bool Missed = false;
};
