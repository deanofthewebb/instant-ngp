#pragma once

#include <array>
#include <cstdint>

// Twenty-Four and the display trolley at the workshop doors. Two doors lead from
// the workshop to the delivery lane behind it: a wide hatch, 6 cells wide and 4
// tall, and a tall door, 3 wide and 8 tall. Both are barred from the lane side.
// A side passage also leads to the lane, but it is 2 cells wide and Twenty-Four
// stands 4 wide. Twenty-Four splits into two Twelves, each 2 wide and 6 tall.
// They take the side passage one after the other, and each lifts one bar.
// Rejoined, Twenty-Four rearranges the same twenty-four cells on the clear
// turning mat: 4 by 6, 6 by 4, 3 by 8 or 8 by 3. The trolley carries an outline
// through a door only if it fits in both width and height. A try that does not
// fit is refused and nothing is lost. The outline that fits each door is kept
// beside it as a template.
struct FCoastTwentyFourPuzzle
{
    // The four rectangles of twenty-four on the trolley: 4 by 6 (standing), 6 by 4, 3 by 8 and 8 by 3.
    enum class EShape : std::uint8_t { Stand, Low, Tower, Long };
    enum class EMisfit : std::uint8_t { None, TooWide, TooTall };
    enum class EAction { Begin, Regroup, UnbarWide, UnbarTall, Stand, Low, Tower, Long, TryWide, TryTall, Back };
    using FRecord = std::array<std::uint8_t, 8>;
    static constexpr int Cells = 24, Group = 12, Doors = 2, Shapes = 4;
    // The side passage and a Twelve, in cells.
    static constexpr int PassageWide = 2, TwelveWide = 2, TwelveTall = 6;

    bool Active = false, Split = false;
    std::array<bool, Doors> Unbarred{false, false};   // the wide hatch (0) and the tall door (1)
    std::array<bool, Doors> Passed{false, false};     // the trolley has been through with an outline that fits
    EShape Shape = EShape::Stand;

    static constexpr int Wide(EShape S)
    {
        constexpr int Columns[Shapes] = {4, 6, 3, 8};
        return Columns[int(S)];
    }
    static constexpr int Tall(EShape S) { return Cells / Wide(S); }
    static constexpr int DoorWide(int Door) { return Door == 0 ? 6 : 3; }
    static constexpr int DoorTall(int Door) { return Door == 0 ? 4 : 8; }
    // An outline passes a door only if it fits in both width and height.
    static constexpr EMisfit Misfit(EShape S, int Door)
    {
        return Wide(S) > DoorWide(Door) ? EMisfit::TooWide : Tall(S) > DoorTall(Door) ? EMisfit::TooTall : EMisfit::None;
    }
    static constexpr bool Fits(EShape S, int Door) { return Misfit(S, Door) == EMisfit::None; }
    // The one outline of twenty-four that fits each door, kept beside it as a template.
    static constexpr EShape Template(int Door) { return Door == 0 ? EShape::Low : EShape::Tower; }
    static constexpr EShape ShapeFor(EAction A)
    {
        return A == EAction::Low ? EShape::Low : A == EAction::Tower ? EShape::Tower : A == EAction::Long ? EShape::Long : EShape::Stand;
    }

    // Twenty-Four stands four cells wide and six tall, counted along the rows from the floor. The left two
    // columns leave as one Twelve and the right two as the other, each in Twelve's own reading order.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : (Id % 4) / 2; }
    static constexpr int IndexInGroup(int Id) { return Id < 0 || Id >= Cells ? -1 : (Id / 4) * 2 + Id % 2; }
    // In every outline the cells keep their counting order: cell Id fills this column of this row.
    static constexpr int Column(int Id, EShape S) { return Id < 0 || Id >= Cells ? -1 : Id % Wide(S); }
    static constexpr int Row(int Id, EShape S) { return Id < 0 || Id >= Cells ? -1 : Id / Wide(S); }

    int Wide() const { return Wide(Shape); }
    int Tall() const { return Tall(Shape); }
    bool Complete() const { return Passed[0] && Passed[1]; }
    // The door of the last try (-1 for none) and what stopped the outline there, for the hint; not saved.
    int TriedDoor() const { return Tried; }
    EMisfit TriedMisfit() const { return Tried < 0 ? EMisfit::None : Misfit(Shape, Tried); }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        // A bar is lifted from the lane, and only a Twelve is narrow enough for the side passage.
        case EAction::UnbarWide: return Split && !Unbarred[0];
        case EAction::UnbarTall: return Split && !Unbarred[1];
        // Whole, Twenty-Four can always rearrange the same cells on the turning mat.
        case EAction::Stand: case EAction::Low: case EAction::Tower: case EAction::Long: return !Split && Shape != ShapeFor(A);
        // Any outline may try an unbarred door; only one that fits goes through.
        case EAction::TryWide: return !Split && Unbarred[0];
        case EAction::TryTall: return !Split && Unbarred[1];
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        Tried = -1;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        // Twenty-Four splits from any outline, and rejoins standing four wide and six tall.
        case EAction::Regroup: Split = !Split; Shape = EShape::Stand; break;
        case EAction::UnbarWide: Unbarred[0] = true; break;
        case EAction::UnbarTall: Unbarred[1] = true; break;
        case EAction::Stand: case EAction::Low: case EAction::Tower: case EAction::Long: Shape = ShapeFor(A); break;
        case EAction::TryWide: case EAction::TryTall:
            Tried = A == EAction::TryTall ? 1 : 0;
            if (Fits(Shape, Tried)) Passed[Tried] = true;
            break;
        case EAction::Back: Active = false; break;
        }
        return true;
    }

    FRecord Encode() const
    {
        return {'T', 'F', 1,
            std::uint8_t(Active | (Split << 1) | (Unbarred[0] << 2) | (Unbarred[1] << 3) | (Passed[0] << 4) | (Passed[1] << 5)),
            std::uint8_t(Shape), 0, 0, 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastTwentyFourPuzzle& Out)
    {
        if (Bytes[0] != 'T' || Bytes[1] != 'F' || Bytes[2] != 1 || Bytes[3] > 63 || Bytes[4] >= Shapes ||
            Bytes[5] != 0 || Bytes[6] != 0 || Bytes[7] != 0) return false;
        FCoastTwentyFourPuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.Unbarred = {(F & 4) != 0, (F & 8) != 0};
        Read.Passed = {(F & 16) != 0, (F & 32) != 0}; Read.Shape = EShape(Bytes[4]);
        // The Twelves stand as Twelves, and a door is passed only after its bar is lifted.
        if (Read.Split && Read.Shape != EShape::Stand) return false;
        for (int Door = 0; Door < Doors; ++Door) if (Read.Passed[Door] && !Read.Unbarred[Door]) return false;
        Out = Read;
        return true;
    }

private:
    int Tried = -1;
};
