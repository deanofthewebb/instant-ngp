#pragma once

#include <array>
#include <cstdint>

// Forty-Five and the folded trail map of the paper forest. Thirty-Six and Nine
// have come back together as Forty-Five: 36 + 9 = 45. Their map springs shut
// unless somebody holds it flat, so Forty-Five splits again. Thirty-Six holds
// the map flat: it is six squares by six, thirty-six in all. Nine works the
// cord of the nine trail windows, three rows of three, each window over four
// squares: 9 × 4 = 36. A row of three opens at a time, and each open window
// shows whether the trail crosses it. The walker follows the marked trail one
// step at a time, north, east, south or west, from the garden gate to the
// Moon Deck gate. A step onto a closed window, onto a window the trail does
// not cross, or off the map is not taken, and says why. Rejoined, Forty-Five
// compares the walked route with the opened map.
struct FCoastFortyFivePuzzle
{
    enum class EAction { Begin, Regroup, HoldMap, ToWindows, OpenRow, North, East, South, West, Back };
    enum class EMiss : std::uint8_t { None, Closed, NoTrail, OffMap };
    using FRecord = std::array<std::uint8_t, 8>;
    // A window of the map: X counts columns from the west (the left), Y counts rows from the garden gate.
    struct FSpot { int X, Y; };
    static constexpr int Cells = 45, Wide = 5, Tall = 9, Side = 3, Windows = Side * Side, Squares = 36, SquaresPerWindow = 4;

    // The route: in at the garden gate under the first window, through five windows, out at the Moon Deck gate.
    static constexpr std::array<FSpot, 7> Route{{{0, -1}, {0, 0}, {1, 0}, {1, 1}, {2, 1}, {2, 2}, {2, 3}}};
    static constexpr int Last = int(Route.size()) - 1, TrailWindows = Last - 1;

    bool Active = false, Split = false, Compared = false;
    std::array<bool, 2> Hold{false, false};   // Thirty-Six holds the map flat (0); Nine stands at the window cord (1)
    int Opened = 0;                           // rows of three windows opened, from the garden side, 0 to 3
    int Step = 0;                             // the walker's place on the route: 0 at the garden gate, Last through the far gate

    // Forty-Five stands five cells wide and nine tall. The left four columns, four nines, leave as
    // Thirty-Six (group 0) and the right column of nine leaves as Nine (group 1). Each part keeps
    // counting order, row by row from the floor, as it regroups into its own square.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : Id % Wide == Wide - 1 ? 1 : 0; }
    static constexpr int IndexInGroup(int Id)
    {
        return Id < 0 || Id >= Cells ? -1 : Id % Wide == Wide - 1 ? Id / Wide : (Id / Wide) * (Wide - 1) + Id % Wide;
    }

    static constexpr bool Same(FSpot A, FSpot B) { return A.X == B.X && A.Y == B.Y; }
    static constexpr bool OnMap(FSpot S) { return S.X >= 0 && S.X < Side && S.Y >= 0 && S.Y < Side; }
    // A window's place on the route, 1 to TrailWindows, or 0 when the trail does not cross it.
    static constexpr int TrailIndex(FSpot S)
    {
        for (int K = 1; K < Last; ++K) if (Same(Route[K], S)) return K;
        return 0;
    }
    static constexpr bool IsStep(EAction A) { return A == EAction::North || A == EAction::East || A == EAction::South || A == EAction::West; }
    // North is away from the garden gate and east is to the right.
    static constexpr FSpot Toward(EAction A)
    {
        return A == EAction::North ? FSpot{0, 1} : A == EAction::East ? FSpot{1, 0} : A == EAction::South ? FSpot{0, -1} : FSpot{-1, 0};
    }

    // The map lies open while Thirty-Six holds it flat, and in Forty-Five's own hands once the route is compared.
    bool Flat() const { return Split && Hold[0]; }
    bool MapOpen() const { return Flat() || (!Split && Compared); }
    bool IsOpen(FSpot S) const { return OnMap(S) && S.Y < Opened; }
    int OpenWindows() const { return Opened * Side; }
    // Open windows that show the trail.
    int TrailShowing() const
    {
        int Count = 0;
        for (int K = 1; K < Last; ++K) if (IsOpen(Route[K])) ++Count;
        return Count;
    }
    // Trail windows the walker has reached so far.
    int Walked() const { return Step < Last ? Step : TrailWindows; }
    bool Through() const { return Step == Last; }
    FSpot Where() const { return Route[Step]; }
    // Whether the walker can go on: the next window is open, or the next place is the far gate.
    bool WayOpen() const { return Step < Last && (Step + 1 == Last || IsOpen(Route[Step + 1])); }
    // Why the last step was not taken, for the hint; not saved.
    EMiss Missed() const { return Miss; }
    bool Complete() const { return Compared; }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        case EAction::HoldMap: case EAction::ToWindows: return Split;
        // The windows open over a flat map, a row of three at a time, with Nine at the cord.
        case EAction::OpenRow: return Split && Hold[0] && Hold[1] && Opened < Side;
        // The walker may try any way while the map lies flat.
        case EAction::North: case EAction::East: case EAction::South: case EAction::West: return Split && Hold[0];
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        Miss = EMiss::None;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        case EAction::Regroup:
            Split = !Split; Hold = {false, false};
            // Whole again with every window open and the route walked, Forty-Five compares route and map.
            if (!Split && Opened == Side && Step == Last) Compared = true;
            break;
        case EAction::HoldMap: Hold[0] = !Hold[0]; break;
        case EAction::ToWindows: Hold[1] = !Hold[1]; break;
        case EAction::OpenRow: ++Opened; break;
        case EAction::North: case EAction::East: case EAction::South: case EAction::West:
        {
            const FSpot To{Where().X + Toward(A).X, Where().Y + Toward(A).Y};
            if (Step < Last && Same(To, Route[Step + 1]))
            {
                // The way on: taken when its window is open, and the far gate is always open.
                if (WayOpen()) ++Step; else Miss = EMiss::Closed;
            }
            // The way back is always open: the walker has been there.
            else if (Step > 0 && Same(To, Route[Step - 1])) --Step;
            else Miss = !OnMap(To) ? EMiss::OffMap : !IsOpen(To) ? EMiss::Closed : EMiss::NoTrail;
            break;
        }
        case EAction::Back: Active = false; break;
        }
        return true;
    }

    FRecord Encode() const
    {
        return {'4', '5', 1,
            std::uint8_t(Active | (Split << 1) | (Hold[0] << 2) | (Hold[1] << 3) | (Compared << 4)),
            std::uint8_t(Opened), std::uint8_t(Step), 0, 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastFortyFivePuzzle& Out)
    {
        if (Bytes[0] != '4' || Bytes[1] != '5' || Bytes[2] != 1 || Bytes[3] > 31 || Bytes[4] > Side || Bytes[5] > Last ||
            Bytes[6] != 0 || Bytes[7] != 0) return false;
        FCoastFortyFivePuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.Hold = {(F & 4) != 0, (F & 8) != 0}; Read.Compared = F & 16;
        Read.Opened = Bytes[4]; Read.Step = Bytes[5];
        if (!Read.Split && (Read.Hold[0] || Read.Hold[1])) return false;
        // The walker stands only on an open window, and passes the far gate only once every window is open.
        if (Read.Step > 0 && Read.Step < Last && !Read.IsOpen(Route[Read.Step])) return false;
        if (Read.Step == Last && Read.Opened != Side) return false;
        // The comparison needs the whole map open, and a whole Forty-Five with a finished walk has always compared it.
        if (Read.Compared && Read.Opened != Side) return false;
        if (!Read.Split && Read.Step == Last && !Read.Compared) return false;
        Out = Read;
        return true;
    }

private:
    EMiss Miss = EMiss::None;
};
