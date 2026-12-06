#pragma once

#include <array>
#include <cstdint>

// Twelve and the little hand-crane in the dry loading bay. Twelve splits into
// two Sixes, one riding each arm of the crane's balance beam. Each arm has six
// marks counted out from the mast, and a Six on mark M turns the beam with
// 6 x M. The crane rolls only when both arms are crewed and the beam is level.
// Its handwheel carries two empty display crates across the bay. Released on
// their plinths they become exhibit cases. After the release Twelve regroups,
// and then any uneven placement can be tried: it tips the beam toward the
// Six who sits farther out. There is no timer, and the crates stay delivered.
struct FCoastTwelvePuzzle
{
    enum class EAction { Begin, Regroup, LeftArm, RightArm, LeftOut, LeftIn, RightIn, RightOut, Crank, Release, Back };
    using FRecord = std::array<std::uint8_t, 12>;
    static constexpr int Cells = 12, Group = 6, Marks = 6, Home = 3;

    bool Active = false, Split = false, Far = false, Delivered = false, Regrouped = false;
    std::array<bool, 2> Seated{false, false};
    std::array<int, 2> Mark{Home, Home};
    // One bit for each uneven placement (left mark, right mark) watched after the release and regroup.
    std::uint64_t Tried = 0;

    // Twelve stands two cells wide and six tall. The lower three rows leave as the left arm's Six,
    // the upper three rows as the right arm's Six; each keeps its cells in the same order.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : Id / Group; }
    static constexpr int IndexInGroup(int Id) { return Id < 0 || Id >= Cells ? -1 : Id % Group; }
    static constexpr int Bit(int Left, int Right) { return (Left - 1) * Marks + (Right - 1); }

    // An arm's turning push: its rider's cells times her mark. Positive tips the left arm down.
    int Push(int Arm) const { return Split && Seated[Arm] ? Group * Mark[Arm] : 0; }
    int Torque() const { return Push(0) - Push(1); }
    bool Crewed() const { return Split && Seated[0] && Seated[1]; }
    bool CanRoll() const { return Crewed() && Torque() == 0; }
    bool Uneven() const { return Crewed() && Mark[0] != Mark[1]; }
    bool Testing() const { return Delivered && Regrouped; }
    bool Complete() const { return Delivered && Tried != 0; }
    int TriedCount() const
    {
        int Count = 0;
        for (std::uint64_t Bits = Tried; Bits; Bits &= Bits - 1) ++Count;
        return Count;
    }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Back: return true;
        // The Sixes board and leave the crane only at the near apron's ladder.
        case EAction::Regroup: return !Far && !Seated[0] && !Seated[1];
        case EAction::LeftArm: return Split && !Far;
        case EAction::RightArm: return Split && !Far;
        case EAction::LeftOut: return Split && Seated[0] && Mark[0] < Marks;
        case EAction::LeftIn: return Split && Seated[0] && Mark[0] > 1;
        case EAction::RightIn: return Split && Seated[1] && Mark[1] > 1;
        case EAction::RightOut: return Split && Seated[1] && Mark[1] < Marks;
        case EAction::Crank: return CanRoll();
        case EAction::Release: return Far && !Delivered && CanRoll();
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        case EAction::Regroup:
            Split = !Split;
            Mark = {Home, Home};
            if (!Split && Delivered) Regrouped = true;
            break;
        case EAction::LeftArm: Seated[0] = !Seated[0]; break;
        case EAction::RightArm: Seated[1] = !Seated[1]; break;
        case EAction::LeftOut: ++Mark[0]; break;
        case EAction::LeftIn: --Mark[0]; break;
        case EAction::RightIn: --Mark[1]; break;
        case EAction::RightOut: ++Mark[1]; break;
        case EAction::Crank: Far = !Far; break;
        case EAction::Release: Delivered = true; break;
        case EAction::Back: Active = false; break;
        }
        if (Testing() && Uneven()) Tried |= std::uint64_t(1) << Bit(Mark[0], Mark[1]);
        return true;
    }

    FRecord Encode() const
    {
        FRecord R{'T', 'W', 1,
            std::uint8_t(Active | (Split << 1) | (Far << 2) | (Delivered << 3) | (Regrouped << 4) | (Seated[0] << 5) | (Seated[1] << 6)),
            std::uint8_t(Mark[0]), std::uint8_t(Mark[1])};
        for (int I = 0; I < 5; ++I) R[6 + I] = std::uint8_t(Tried >> (8 * I));
        return R;
    }
    static bool Decode(const FRecord& Bytes, FCoastTwelvePuzzle& Out)
    {
        if (Bytes[0] != 'T' || Bytes[1] != 'W' || Bytes[2] != 1 || Bytes[3] > 127 || Bytes[11] != 0) return false;
        FCoastTwelvePuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.Far = F & 4; Read.Delivered = F & 8; Read.Regrouped = F & 16;
        Read.Seated = {(F & 32) != 0, (F & 64) != 0};
        Read.Mark = {Bytes[4], Bytes[5]};
        for (int I = 0; I < 5; ++I) Read.Tried |= std::uint64_t(Bytes[6 + I]) << (8 * I);
        for (int M : Read.Mark) if (M < 1 || M > Marks) return false;
        if (Read.Tried >> (Marks * Marks)) return false;
        for (int M = 1; M <= Marks; ++M) if (Read.Tried >> Bit(M, M) & 1) return false;
        if (!Read.Split && (Read.Seated[0] || Read.Seated[1] || Read.Mark != std::array<int, 2>{Home, Home})) return false;
        if (Read.Far && !Read.Crewed()) return false;
        if ((Read.Regrouped && !Read.Delivered) || (Read.Tried && !Read.Regrouped)) return false;
        Out = Read;
        return true;
    }
};
