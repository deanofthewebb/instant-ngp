#pragma once

#include <array>
#include <cstdint>

// Forty-Eight and the final cart lift below Moon Deck. Two lifts stand side by
// side, each with a platform, a board of twenty-four marks and a wheel. The
// paper-theatre case waits on one platform and the sound kit on the other.
// One friend cannot hold two wheels, so Forty-Eight splits into two
// Twenty-Fours and each holds one. The case lift is geared six marks a turn:
// 6, 12, 18, 24, four sixes. The kit lift is geared eight marks a turn: 8, 16,
// 24, three eights. Every turn can be wound back, and the lifts can be worked
// in either order. A platform unloads only at the top, level with the deck. An
// early try is refused and nothing is lost. Unloaded, a project stays at its
// station on the deck. Forty-Eight rejoins once both platforms are unloaded,
// and then both projects have reached Moon Deck.
struct FCoastFortyEightPuzzle
{
    enum class EAction { Begin, Regroup, CaseWheel, KitWheel, RaiseCase, LowerCase, UnloadCase, RaiseKit, LowerKit, UnloadKit, Back };
    using FRecord = std::array<std::uint8_t, 8>;
    static constexpr int Cells = 48, Group = 24, Lifts = 2, Marks = 24;
    // The marks a platform rises for one turn of its wheel: six on the case lift (0) and eight on the kit lift (1).
    static constexpr int Step(int Lift) { return Lift == 0 ? 6 : 8; }
    // The turns that bring a platform level with the deck: four sixes, or three eights.
    static constexpr int Turns(int Lift) { return Marks / Step(Lift); }

    bool Active = false, Split = false;
    std::array<bool, Lifts> Hold{false, false};       // a Twenty-Four holds the wheel of the case lift (0) or the kit lift (1)
    std::array<int, Lifts> Turned{0, 0};              // the whole turns each wheel has made
    std::array<bool, Lifts> Unloaded{false, false};   // the project has rolled onto its station on the deck
    bool Reached = false;                             // Forty-Eight has rejoined with both projects on the deck

    // Forty-Eight stands eight cells wide and six tall, counted along the rows from the floor. The left four
    // columns leave as one Twenty-Four and the right four as the other, each in Twenty-Four's own reading order.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : (Id % 8) / 4; }
    static constexpr int IndexInGroup(int Id) { return Id < 0 || Id >= Cells ? -1 : (Id / 8) * 4 + Id % 4; }
    // The lift an action belongs to: 0 the case lift, 1 the kit lift, -1 neither.
    static constexpr int LiftFor(EAction A)
    {
        switch (A)
        {
        case EAction::CaseWheel: case EAction::RaiseCase: case EAction::LowerCase: case EAction::UnloadCase: return 0;
        case EAction::KitWheel: case EAction::RaiseKit: case EAction::LowerKit: case EAction::UnloadKit: return 1;
        default: return -1;
        }
    }

    int MarksUp(int Lift) const { return Turned[Lift] * Step(Lift); }
    bool AtDeck(int Lift) const { return Turned[Lift] == Turns(Lift); }
    int Delivered() const { return int(Unloaded[0]) + int(Unloaded[1]); }
    bool Complete() const { return Unloaded[0] && Unloaded[1] && Reached; }
    // The lift whose unloading was just refused below the deck (-1 for none), for the hint; not saved.
    int RefusedLift() const { return Refused; }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        const int L = LiftFor(A);
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        // Each Twenty-Four has one wheel to go to.
        case EAction::CaseWheel: case EAction::KitWheel: return Split && !Hold[L];
        // A wheel turns only in its Twenty-Four's hands: up as far as the deck, and back down as far as the quay.
        case EAction::RaiseCase: case EAction::RaiseKit: return Split && Hold[L] && Turned[L] < Turns(L);
        case EAction::LowerCase: case EAction::LowerKit: return Split && Hold[L] && Turned[L] > 0;
        // Unloading may be tried at any height. It works only at the top.
        case EAction::UnloadCase: case EAction::UnloadKit: return Split && Hold[L] && !Unloaded[L];
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        Refused = -1;
        const int L = LiftFor(A);
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        // Rejoining lets go of both wheels. The platforms stay where their pawls hold them.
        case EAction::Regroup:
            Split = !Split; Hold = {false, false};
            if (!Split && Unloaded[0] && Unloaded[1]) Reached = true;
            break;
        case EAction::CaseWheel: case EAction::KitWheel: Hold[L] = true; break;
        case EAction::RaiseCase: case EAction::RaiseKit: ++Turned[L]; break;
        case EAction::LowerCase: case EAction::LowerKit: --Turned[L]; break;
        case EAction::UnloadCase: case EAction::UnloadKit:
            if (AtDeck(L)) Unloaded[L] = true;
            else Refused = L;
            break;
        case EAction::Back: Active = false; break;
        }
        return true;
    }

    FRecord Encode() const
    {
        return {'F', 'E', 1,
            std::uint8_t(Active | (Split << 1) | (Hold[0] << 2) | (Hold[1] << 3) | (Unloaded[0] << 4) | (Unloaded[1] << 5) | (Reached << 6)),
            std::uint8_t(Turned[0]), std::uint8_t(Turned[1]), 0, 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastFortyEightPuzzle& Out)
    {
        if (Bytes[0] != 'F' || Bytes[1] != 'E' || Bytes[2] != 1 || Bytes[3] > 127 || Bytes[4] > Turns(0) || Bytes[5] > Turns(1) ||
            Bytes[6] != 0 || Bytes[7] != 0) return false;
        FCoastFortyEightPuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.Hold = {(F & 4) != 0, (F & 8) != 0};
        Read.Unloaded = {(F & 16) != 0, (F & 32) != 0}; Read.Reached = F & 64;
        Read.Turned = {Bytes[4], Bytes[5]};
        // Only a Twenty-Four holds a wheel. Moon Deck is reached with both projects on it. With both there and
        // the deck not yet reached, a Twenty-Four still stands at the wheel it unloaded from.
        const bool Both = Read.Unloaded[0] && Read.Unloaded[1];
        if (!Read.Split && (Read.Hold[0] || Read.Hold[1])) return false;
        if (Read.Reached ? !Both : Both && !Read.Hold[0] && !Read.Hold[1]) return false;
        Out = Read;
        return true;
    }

private:
    int Refused = -1;
};
