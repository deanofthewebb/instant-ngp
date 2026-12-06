#pragma once

#include <array>
#include <cstdint>

// Five keeps the five low cell identities; the One returning from the lantern
// keeps the sixth. The three invitations are letters and never count as cells.
struct FCoastCabPacking
{
    using Byte = std::uint8_t;
    enum class EStep : Byte { Shelters, BesideCase, Six, Lifted, Divided, Braced, Packed };
    enum class EAction : Byte { InviteC, InviteA, InviteB, FormCab, Join, Split, Lift, Lower, Brace, Release, Clip, Unclip };
    static constexpr Byte FiveCells = 0x1f, OneCell = 0x20;
    Byte Invited = 0;
    EStep Step = EStep::Shelters;
    bool EarnedSix = false;

    bool IsJoined() const { return Step == EStep::Six || Step == EStep::Lifted; }
    bool IsRaised() const { return Step >= EStep::Lifted && Step != EStep::Packed; }
    bool IsBraced() const { return Step == EStep::Braced || Step == EStep::Packed; }
    bool CanDrive() const { return Step == EStep::Packed; }
    std::array<Byte, 2> Groups() const
    {
        if (IsJoined()) return {Byte(FiveCells | OneCell), 0};
        return {FiveCells, OneCell};
    }
    bool Apply(EAction Action)
    {
        using A = EAction;
        using S = EStep;
        if (Action <= A::InviteB)
        {
            const auto Letter = Byte(1u << unsigned(Action));
            if (Step != S::Shelters || (Invited & Letter)) return false;
            Invited |= Letter;
            return true;
        }
        switch (Step)
        {
        case S::Shelters: if (Action == A::FormCab && Invited == 7) { Step = S::BesideCase; return true; } break;
        case S::BesideCase: if (Action == A::Join) { Step = S::Six; return true; } break;
        case S::Six:
            if (Action == A::Lift) { Step = S::Lifted; return true; }
            if (Action == A::Split) { Step = S::BesideCase; return true; }
            break;
        case S::Lifted:
            if (Action == A::Lower) { Step = S::Six; return true; }
            if (Action == A::Split) { Step = S::Divided; return true; }
            break;
        case S::Divided:
            if (Action == A::Join) { Step = S::Lifted; return true; }
            if (Action == A::Brace) { Step = S::Braced; return true; }
            break;
        case S::Braced:
            if (Action == A::Release) { Step = S::Divided; return true; }
            if (Action == A::Clip) { Step = S::Packed; EarnedSix = true; return true; }
            break;
        case S::Packed: if (Action == A::Unclip) { Step = S::Braced; return true; } break;
        }
        return false;
    }
    bool Can(EAction Action) const { auto Next = *this; return Next.Apply(Action); }

    using FRecord = std::array<Byte, 5>;
    FRecord Encode() const { return {'C', 'F', 2, Invited, Byte(Byte(Step) | (EarnedSix ? 0x80 : 0))}; }
    static bool Decode(const FRecord& Data, FCoastCabPacking& Out)
    {
        if (Data[0] != 'C' || Data[1] != 'F' || (Data[2] != 1 && Data[2] != 2) || Data[3] > 7) return false;
        const Byte Stage = Data[2] == 1 ? Data[4] : Byte(Data[4] & 0x7f);
        const bool Earned = Data[2] == 1 ? Stage == Byte(EStep::Packed) : (Data[4] & 0x80) != 0;
        if (Stage > Byte(EStep::Packed) || (Stage && Data[3] != 7) ||
            (Earned && (Stage == 0 || Data[3] != 7)) || (Stage == Byte(EStep::Packed) && !Earned)) return false;
        Out.Invited = Data[3];
        Out.Step = EStep(Stage);
        Out.EarnedSix = Earned;
        return true;
    }
};
