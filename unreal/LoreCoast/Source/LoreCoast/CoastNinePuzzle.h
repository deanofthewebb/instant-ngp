#pragma once

#include <array>
#include <cstdint>

// Nine splits into the returning Five and a Four at the listening bench.
// Five lies along the phrase tray and lights its five slots. Four turns the
// four-spoke pulse wheel that counts the phrase in. The player places a rope
// knock, a water slap and the saved ferry reply, leaving rests between them.
// Joined, Nine plays the whole phrase: four counted pulses, then the five
// slots, nine beats in all.
struct FCoastNinePuzzle
{
    enum class ESound : std::uint8_t { Rest, Knock, Slap, Reply };
    enum class EAction { Begin, Regroup, FiveToTray, FourToWheel, Previous, Next, Knock, Slap, Reply, Rest, Listen, Keep, Back };
    using FPhrase = std::array<ESound, 5>;
    using FRecord = std::array<std::uint8_t, 10>;
    static constexpr int Slots = 5, CountIn = 4, Beats = CountIn + Slots;

    bool Active = false, Split = false, FiveOnTray = false, FourOnWheel = false, HasKept = false;
    int Cursor = 0;
    FPhrase Draft{}, Kept{};

    // Nine's cells count left to right from the bottom row. Four leaves as the
    // upper square (4, 5, 7, 8). Five is the L of the other five: a square grows
    // into the next square by an odd number, 4 + 5 = 9.
    static constexpr bool InFour(int Id) { return Id == 4 || Id == 5 || Id == 7 || Id == 8; }
    static constexpr int GroupForCell(int Id, bool Apart)
    {
        return Id < 0 || Id >= 9 ? 0 : !Apart ? 9 : InFour(Id) ? 4 : 5;
    }
    // Position within the departing group: Five's L from the top of its column to
    // the end of the floor row; Four's square in reading order from its lower left.
    static constexpr int IndexInGroup(int Id)
    {
        constexpr int Order[9] = {2, 3, 4, 1, 0, 1, 0, 2, 3};
        return Id < 0 || Id >= 9 ? -1 : Order[Id];
    }
    static constexpr ESound SoundFor(EAction A)
    {
        return A == EAction::Knock ? ESound::Knock : A == EAction::Slap ? ESound::Slap :
            A == EAction::Reply ? ESound::Reply : ESound::Rest;
    }
    // A rest counts when a sound comes before it and another follows it.
    static constexpr bool HasInnerRest(const FPhrase& P)
    {
        for (int I = 1; I + 1 < Slots; ++I)
        {
            if (P[I] != ESound::Rest) continue;
            bool Before = false, After = false;
            for (int J = 0; J < I; ++J) Before |= P[J] != ESound::Rest;
            for (int J = I + 1; J < Slots; ++J) After |= P[J] != ESound::Rest;
            if (Before && After) return true;
        }
        return false;
    }
    static constexpr bool Complete(const FPhrase& P)
    {
        unsigned Used = 0;
        for (ESound S : P) Used |= 1u << static_cast<int>(S);
        return (Used & 14u) == 14u && HasInnerRest(P);
    }
    bool Ready() const { return Split && FiveOnTray && FourOnWheel; }
    bool HeardDraft() const { return Heard; }
    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        case EAction::FiveToTray: case EAction::FourToWheel: return Split;
        case EAction::Previous: return Split && FiveOnTray && Cursor > 0;
        case EAction::Next: return Split && FiveOnTray && Cursor + 1 < Slots;
        case EAction::Knock: case EAction::Slap: case EAction::Reply: case EAction::Rest:
            return Split && FiveOnTray && Draft[Cursor] != SoundFor(A);
        case EAction::Listen: return Ready();
        case EAction::Keep: return Ready() && Heard && Complete(Draft) && !(HasKept && Kept == Draft);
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
            FiveOnTray = FourOnWheel = false;
            Cursor = 0;
            // Rejoining keeps Navigator's saved phrase on the tray for Nine to play.
            if (!Split && HasKept) Draft = Kept;
            break;
        case EAction::FiveToTray: FiveOnTray = !FiveOnTray; break;
        case EAction::FourToWheel: FourOnWheel = !FourOnWheel; break;
        case EAction::Previous: --Cursor; break;
        case EAction::Next: ++Cursor; break;
        case EAction::Knock: case EAction::Slap: case EAction::Reply: case EAction::Rest:
            Draft[Cursor] = SoundFor(A);
            if (Cursor + 1 < Slots) ++Cursor;
            break;
        case EAction::Listen: Heard = true; return true;
        case EAction::Keep: Kept = Draft; HasKept = true; return true;
        case EAction::Back: Active = false; break;
        }
        Heard = false;
        return true;
    }
    // The pulse strip: four count-in lamps, then one lamp for each slot.
    static constexpr ESound BeatSound(const FPhrase& P, int Beat)
    {
        return Beat < CountIn || Beat >= Beats ? ESound::Rest : P[Beat - CountIn];
    }
    static constexpr std::uint8_t Pack(const FPhrase& P, int Byte)
    {
        std::uint16_t Bits = 0;
        for (int I = 0; I < Slots; ++I) Bits |= std::uint16_t(static_cast<int>(P[I]) << (2 * I));
        return std::uint8_t(Byte ? Bits >> 8 : Bits & 255);
    }
    static constexpr bool Unpack(std::uint8_t Low, std::uint8_t High, FPhrase& Out)
    {
        if (High > 3) return false;
        const std::uint16_t Bits = std::uint16_t(Low | (High << 8));
        for (int I = 0; I < Slots; ++I) Out[I] = static_cast<ESound>((Bits >> (2 * I)) & 3);
        return true;
    }
    FRecord Encode() const
    {
        return {'N', 'B', 1,
            std::uint8_t(Active | (Split << 1) | (FiveOnTray << 2) | (FourOnWheel << 3) | (HasKept << 4)),
            std::uint8_t(Cursor), Pack(Draft, 0), Pack(Draft, 1), Pack(Kept, 0), Pack(Kept, 1), 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastNinePuzzle& Out)
    {
        if (Bytes[0] != 'N' || Bytes[1] != 'B' || Bytes[2] != 1 || Bytes[3] > 31 ||
            Bytes[4] >= Slots || Bytes[9] != 0) return false;
        FCoastNinePuzzle Read;
        Read.Active = (Bytes[3] & 1) != 0; Read.Split = (Bytes[3] & 2) != 0;
        Read.FiveOnTray = (Bytes[3] & 4) != 0; Read.FourOnWheel = (Bytes[3] & 8) != 0;
        Read.HasKept = (Bytes[3] & 16) != 0; Read.Cursor = Bytes[4];
        if (!Unpack(Bytes[5], Bytes[6], Read.Draft) || !Unpack(Bytes[7], Bytes[8], Read.Kept)) return false;
        if (!Read.Split && (Read.FiveOnTray || Read.FourOnWheel || Read.Cursor != 0)) return false;
        if (Read.HasKept ? !Complete(Read.Kept) : Read.Kept != FPhrase{}) return false;
        Out = Read;
        return true;
    }

private:
    bool Heard = false;
};
