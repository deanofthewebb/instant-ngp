#pragma once

#include <array>
#include <cstdint>

// Thirty and the little harbor big top. A small outdoor canopy lies slack in two
// halves beside the inlet, each half with a handwheel at the foot of its mast.
// Thirty splits into two Fifteens, one for each wheel. One turn raises a half
// five marks up its mast, and three turns make fifteen: 5, 10, 15. The
// ridge latch closes only when both halves stand at fifteen, 15 + 15 = 30. An
// uneven roofline, or a level one that is still low, is refused with a hint.
// Rejoined, Thirty rehearses beneath the canopy and then brings the portable
// paper screen and the sound tray to the front of the stage, left or right. The
// centre spot stands between the stage and the inlet, so it is always refused.
struct FCoastThirtyPuzzle
{
    enum class ESpot : std::uint8_t { Waiting, Left, Centre, Right };
    enum class ERefusal : std::uint8_t { None, Uneven, Low, Blocks, Taken };
    enum class EAction { Begin, Regroup, LeftWheel, RightWheel, RaiseLeft, LowerLeft, RaiseRight, LowerRight, Latch, Rehearse,
        ScreenLeft, ScreenCentre, ScreenRight, TrayLeft, TrayCentre, TrayRight, Back };
    using FRecord = std::array<std::uint8_t, 8>;
    static constexpr int Cells = 30, Group = 15, Turns = 3, MarksPerTurn = 5, Marks = Turns * MarksPerTurn;

    bool Active = false, Split = false, Joined = false, Rehearsed = false;
    std::array<bool, 2> Hold{false, false};   // a Fifteen holds the left (0) or right (1) handwheel
    std::array<int, 2> Half{0, 0};            // turns on each wheel, 0 slack to 3 at the ridge
    // Where each prop stands: waiting on the terrace by the step, or on a front spot. Never the centre.
    ESpot Screen = ESpot::Waiting, Tray = ESpot::Waiting;

    // Thirty stands six cells wide and five tall. The left three columns leave as the left wheel's
    // Fifteen and the right three as the right wheel's, each in Fifteen's own reading order.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : (Id % 6) / 3; }
    static constexpr int IndexInGroup(int Id) { return Id < 0 || Id >= Cells ? -1 : (Id / 6) * 3 + Id % 3; }
    static constexpr bool Placed(ESpot Spot) { return Spot == ESpot::Left || Spot == ESpot::Right; }
    static constexpr bool MovesScreen(EAction A)
    {
        return A == EAction::ScreenLeft || A == EAction::ScreenCentre || A == EAction::ScreenRight;
    }
    static constexpr ESpot SpotFor(EAction A)
    {
        return A == EAction::ScreenLeft || A == EAction::TrayLeft ? ESpot::Left :
            A == EAction::ScreenCentre || A == EAction::TrayCentre ? ESpot::Centre : ESpot::Right;
    }

    int MarksUp(int Side) const { return Half[Side] * MarksPerTurn; }
    int MarksUp() const { return MarksUp(0) + MarksUp(1); }
    bool Even() const { return Half[0] == Half[1]; }
    bool AtRidge() const { return Half[0] == Turns && Half[1] == Turns; }
    bool Furnished() const { return Placed(Screen) && Placed(Tray); }
    // Why the last try was refused, for the hint; not saved.
    ERefusal Refused() const { return Why; }
    bool Complete() const { return Joined && Rehearsed && Furnished(); }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        case EAction::LeftWheel: case EAction::RightWheel: return Split;
        // A half moves only with a Fifteen at its own wheel, and stays once the ridge is latched.
        case EAction::RaiseLeft: return Split && Hold[0] && !Joined && Half[0] < Turns;
        case EAction::LowerLeft: return Split && Hold[0] && !Joined && Half[0] > 0;
        case EAction::RaiseRight: return Split && Hold[1] && !Joined && Half[1] < Turns;
        case EAction::LowerRight: return Split && Hold[1] && !Joined && Half[1] > 0;
        // Both Fifteens hold the roof taut while the roofline is inspected at the ridge latch.
        case EAction::Latch: return Split && Hold[0] && Hold[1] && !Joined && MarksUp() > 0;
        case EAction::Rehearse: return !Split && Joined;
        // Thirty furnishes the stage after the rehearsal; a prop is not asked to go where it stands.
        case EAction::ScreenLeft: case EAction::ScreenCentre: case EAction::ScreenRight:
            return !Split && Rehearsed && Screen != SpotFor(A);
        case EAction::TrayLeft: case EAction::TrayCentre: case EAction::TrayRight:
            return !Split && Rehearsed && Tray != SpotFor(A);
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        Why = ERefusal::None;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        case EAction::Regroup: Split = !Split; Hold = {false, false}; break;
        case EAction::LeftWheel: Hold[0] = !Hold[0]; break;
        case EAction::RightWheel: Hold[1] = !Hold[1]; break;
        case EAction::RaiseLeft: ++Half[0]; break;
        case EAction::LowerLeft: --Half[0]; break;
        case EAction::RaiseRight: ++Half[1]; break;
        case EAction::LowerRight: --Half[1]; break;
        case EAction::Latch:
            // The roofline joins only at fifteen and fifteen.
            if (AtRidge()) Joined = true;
            else Why = Even() ? ERefusal::Low : ERefusal::Uneven;
            break;
        case EAction::Rehearse: Rehearsed = true; break;
        case EAction::ScreenLeft: case EAction::ScreenCentre: case EAction::ScreenRight:
        case EAction::TrayLeft: case EAction::TrayCentre: case EAction::TrayRight:
        {
            const ESpot To = SpotFor(A);
            ESpot& Mine = MovesScreen(A) ? Screen : Tray;
            ESpot& Other = MovesScreen(A) ? Tray : Screen;
            if (To == ESpot::Centre) Why = ERefusal::Blocks;
            else if (Other != To) Mine = To;
            // Two placed props trade sides; a prop still waiting needs a free spot.
            else if (Placed(Mine)) { Other = Mine; Mine = To; }
            else Why = ERefusal::Taken;
            break;
        }
        case EAction::Back: Active = false; break;
        }
        return true;
    }

    FRecord Encode() const
    {
        return {'T', 'C', 1,
            std::uint8_t(Active | (Split << 1) | (Joined << 2) | (Rehearsed << 3) | (Hold[0] << 4) | (Hold[1] << 5)),
            std::uint8_t(Half[0]), std::uint8_t(Half[1]), std::uint8_t(Screen), std::uint8_t(Tray)};
    }
    static bool Decode(const FRecord& Bytes, FCoastThirtyPuzzle& Out)
    {
        if (Bytes[0] != 'T' || Bytes[1] != 'C' || Bytes[2] != 1 || Bytes[3] > 63 || Bytes[4] > Turns || Bytes[5] > Turns ||
            Bytes[6] > 3 || Bytes[7] > 3) return false;
        FCoastThirtyPuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.Joined = F & 4; Read.Rehearsed = F & 8;
        Read.Hold = {(F & 16) != 0, (F & 32) != 0};
        Read.Half = {Bytes[4], Bytes[5]};
        Read.Screen = ESpot(Bytes[6]); Read.Tray = ESpot(Bytes[7]);
        if (!Read.Split && (Read.Hold[0] || Read.Hold[1])) return false;
        // The latch needs both halves at fifteen, the rehearsal a latched ridge, and a placed prop a rehearsal.
        if ((Read.Joined && !Read.AtRidge()) || (Read.Rehearsed && !Read.Joined)) return false;
        if (Read.Screen == ESpot::Centre || Read.Tray == ESpot::Centre) return false;
        if ((Placed(Read.Screen) || Placed(Read.Tray)) && !Read.Rehearsed) return false;
        if (Placed(Read.Screen) && Read.Screen == Read.Tray) return false;
        Out = Read;
        return true;
    }

private:
    ERefusal Why = ERefusal::None;
};
