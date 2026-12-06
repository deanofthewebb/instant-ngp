#pragma once

#include <array>
#include <cstdint>

// Eighteen and the two-leaf bridge over the dry demonstration lock. Eighteen
// splits into two Nines, one for the winch on each bank. Each winch pays out
// nine marks in three turns of three, and nine marks lay its leaf level. The
// walker lowers the leaf on the bank where they stand, takes the bank path
// around the lock head, and lowers the other: 9 + 9 = 18 marks and the leaves
// meet. The bank path is always open, so nobody is ever stranded. Rejoined,
// Eighteen raises and lowers the whole bridge, all eighteen marks at once.
struct FCoastEighteenPuzzle
{
    enum class EAction { Begin, Regroup, MarketWinch, GardenWinch, Lower, Raise, Walk, Cross, LowerAll, RaiseAll, Back };
    using FRecord = std::array<std::uint8_t, 8>;
    static constexpr int Cells = 18, Group = 9, Turns = 3, MarksPerTurn = 3, Marks = Turns * MarksPerTurn;

    bool Active = false, Split = false, Opened = false, Crossed = false, RaisedWhole = false, Cycled = false;
    std::array<bool, 2> Hold{false, false};   // a Nine holds the market (0) or garden (1) winch
    std::array<int, 2> Leaf{0, 0};            // turns paid out on each winch, 0 raised to 3 level
    int Side = 0;                             // the bank where the walker stands: 0 market, 1 garden

    // Eighteen stands three cells wide and six tall. The lower three rows leave as the market
    // bank's Nine and the upper three rows as the garden bank's Nine, each in reading order.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : Id / Group; }
    static constexpr int IndexInGroup(int Id) { return Id < 0 || Id >= Cells ? -1 : Id % Group; }

    int MarksOut(int Bank) const { return Leaf[Bank] * MarksPerTurn; }
    int MarksOut() const { return MarksOut(0) + MarksOut(1); }
    bool Level() const { return Leaf[0] == Turns && Leaf[1] == Turns; }
    bool Complete() const { return Opened && Cycled; }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        // The bank path around the lock head is always open.
        case EAction::Regroup: case EAction::Back: case EAction::Walk: return true;
        case EAction::MarketWinch: case EAction::GardenWinch: return Split;
        // A leaf moves only from its own bank, with a Nine holding its winch.
        case EAction::Lower: return Split && Hold[Side] && Leaf[Side] < Turns;
        case EAction::Raise: return Split && Hold[Side] && Leaf[Side] > 0;
        case EAction::Cross: return Level();
        // Eighteen works both winches at once after the Nines have opened the bridge.
        case EAction::LowerAll: return !Split && Opened && !Level();
        case EAction::RaiseAll: return !Split && Opened && (Leaf[0] > 0 || Leaf[1] > 0);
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
        case EAction::MarketWinch: Hold[0] = !Hold[0]; break;
        case EAction::GardenWinch: Hold[1] = !Hold[1]; break;
        case EAction::Lower: ++Leaf[Side]; break;
        case EAction::Raise: --Leaf[Side]; break;
        case EAction::Walk: Side ^= 1; break;
        case EAction::Cross: Side ^= 1; Crossed = true; break;
        case EAction::LowerAll: Leaf = {Turns, Turns}; if (RaisedWhole) Cycled = true; break;
        case EAction::RaiseAll: Leaf = {0, 0}; RaisedWhole = true; break;
        case EAction::Back: Active = false; break;
        }
        // The two Nines open the bridge the first time both leaves lie level.
        if (Split && Level()) Opened = true;
        return true;
    }

    FRecord Encode() const
    {
        return {'E', 'B', 1,
            std::uint8_t(Active | (Split << 1) | (Opened << 2) | (Crossed << 3) | (RaisedWhole << 4) | (Cycled << 5) | (Hold[0] << 6) | (Hold[1] << 7)),
            std::uint8_t(Leaf[0]), std::uint8_t(Leaf[1]), std::uint8_t(Side), 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastEighteenPuzzle& Out)
    {
        if (Bytes[0] != 'E' || Bytes[1] != 'B' || Bytes[2] != 1 || Bytes[4] > Turns || Bytes[5] > Turns ||
            Bytes[6] > 1 || Bytes[7] != 0) return false;
        FCoastEighteenPuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.Opened = F & 4; Read.Crossed = F & 8;
        Read.RaisedWhole = F & 16; Read.Cycled = F & 32; Read.Hold = {(F & 64) != 0, (F & 128) != 0};
        Read.Leaf = {Bytes[4], Bytes[5]}; Read.Side = Bytes[6];
        if (!Read.Split && (Read.Hold[0] || Read.Hold[1])) return false;
        // Crossing and the whole-bridge cycle both need a bridge the Nines have opened.
        if (!Read.Opened && (Read.Crossed || Read.RaisedWhole || Read.Cycled)) return false;
        if (Read.Cycled && !Read.RaisedWhole) return false;
        if (!Read.Opened && Read.Level()) return false;
        Out = Read;
        return true;
    }
};
