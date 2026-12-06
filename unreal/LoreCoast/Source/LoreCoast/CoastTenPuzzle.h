#pragma once

#include "CoastNinePuzzle.h"
#include <array>
#include <cstdint>

// Ten splits into two Fives at the paired listening windows across the quay.
// Each Five lies along her own five-slot tray. The player writes a verse at
// one window, calls across the quay and writes the reply at the other. Both
// verses use Nine's sounds and rules. Rejoined, Ten plays the first verse and
// then the reply: five slots and five more, ten in all.
struct FCoastTenPuzzle
{
    using ESound = FCoastNinePuzzle::ESound;
    using FPhrase = FCoastNinePuzzle::FPhrase;
    enum class EAction { Begin, Regroup, NearFive, FarFive, Call, Previous, Next, Knock, Slap, Reply, Rest, Listen, Keep, Back };
    using FRecord = std::array<std::uint8_t, 14>;
    static constexpr int Slots = 5, Beats = 2 * Slots;

    bool Active = false, Split = false, HasKept = false;
    std::array<bool, 2> AtWindow{false, false};
    int Window = 0, Cursor = 0;
    std::array<FPhrase, 2> Verse{}, Kept{};

    // Ten's cells count left to right from the bottom row: each column of five leaves as one Five.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= 10 ? -1 : !Apart ? 10 : Id % 2; }
    static constexpr int IndexInGroup(int Id) { return Id < 0 || Id >= 10 ? -1 : Id / 2; }
    static constexpr ESound SoundFor(EAction A)
    {
        return A == EAction::Knock ? ESound::Knock : A == EAction::Slap ? ESound::Slap :
            A == EAction::Reply ? ESound::Reply : ESound::Rest;
    }
    bool BothWindows() const { return Split && AtWindow[0] && AtWindow[1]; }
    // Two verses, each complete by Nine's rule, and the reply is not an echo of the first.
    bool Duet() const
    {
        return FCoastNinePuzzle::Complete(Verse[0]) && FCoastNinePuzzle::Complete(Verse[1]) && Verse[0] != Verse[1];
    }
    bool HeardVerses() const { return Heard; }
    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        case EAction::NearFive: case EAction::FarFive: return Split;
        case EAction::Call: return BothWindows() && FCoastNinePuzzle::Complete(Verse[Window]);
        case EAction::Previous: return Split && AtWindow[Window] && Cursor > 0;
        case EAction::Next: return Split && AtWindow[Window] && Cursor + 1 < Slots;
        case EAction::Knock: case EAction::Slap: case EAction::Reply: case EAction::Rest:
            return Split && AtWindow[Window] && Verse[Window][Cursor] != SoundFor(A);
        case EAction::Listen: return BothWindows();
        case EAction::Keep: return BothWindows() && Heard && Duet() && !(HasKept && Kept == Verse);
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
            AtWindow = {false, false};
            Window = Cursor = 0;
            // Rejoining keeps both kept verses on the trays for Ten to play.
            if (!Split && HasKept) Verse = Kept;
            break;
        case EAction::NearFive: AtWindow[0] = !AtWindow[0]; break;
        case EAction::FarFive: AtWindow[1] = !AtWindow[1]; break;
        case EAction::Call: Window ^= 1; Cursor = 0; break;
        case EAction::Previous: --Cursor; break;
        case EAction::Next: ++Cursor; break;
        case EAction::Knock: case EAction::Slap: case EAction::Reply: case EAction::Rest:
            Verse[Window][Cursor] = SoundFor(A);
            if (Cursor + 1 < Slots) ++Cursor;
            break;
        case EAction::Listen: Heard = true; return true;
        case EAction::Keep: Kept = Verse; HasKept = true; return true;
        case EAction::Back: Active = false; break;
        }
        Heard = false;
        return true;
    }
    // Beat B of the duet: the first verse's five slots, then the reply's five.
    static constexpr ESound BeatSound(const std::array<FPhrase, 2>& V, int Beat)
    {
        return Beat < 0 || Beat >= Beats ? ESound::Rest : V[Beat / Slots][Beat % Slots];
    }
    FRecord Encode() const
    {
        using N = FCoastNinePuzzle;
        return {'T', 'V', 1,
            std::uint8_t(Active | (Split << 1) | (HasKept << 2) | (AtWindow[0] << 3) | (AtWindow[1] << 4) | (Window << 5)),
            std::uint8_t(Cursor), N::Pack(Verse[0], 0), N::Pack(Verse[0], 1), N::Pack(Verse[1], 0), N::Pack(Verse[1], 1),
            N::Pack(Kept[0], 0), N::Pack(Kept[0], 1), N::Pack(Kept[1], 0), N::Pack(Kept[1], 1), 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastTenPuzzle& Out)
    {
        using N = FCoastNinePuzzle;
        if (Bytes[0] != 'T' || Bytes[1] != 'V' || Bytes[2] != 1 || Bytes[3] > 63 ||
            Bytes[4] >= Slots || Bytes[13] != 0) return false;
        FCoastTenPuzzle Read;
        Read.Active = (Bytes[3] & 1) != 0; Read.Split = (Bytes[3] & 2) != 0; Read.HasKept = (Bytes[3] & 4) != 0;
        Read.AtWindow = {(Bytes[3] & 8) != 0, (Bytes[3] & 16) != 0}; Read.Window = (Bytes[3] >> 5) & 1;
        Read.Cursor = Bytes[4];
        for (int I = 0; I < 2; ++I)
            if (!N::Unpack(Bytes[5 + 2 * I], Bytes[6 + 2 * I], Read.Verse[I]) ||
                !N::Unpack(Bytes[9 + 2 * I], Bytes[10 + 2 * I], Read.Kept[I])) return false;
        if (!Read.Split && (Read.AtWindow[0] || Read.AtWindow[1] || Read.Window || Read.Cursor)) return false;
        if (Read.HasKept ? !(N::Complete(Read.Kept[0]) && N::Complete(Read.Kept[1]) && Read.Kept[0] != Read.Kept[1])
                         : Read.Kept != std::array<FPhrase, 2>{}) return false;
        Out = Read;
        return true;
    }

private:
    bool Heard = false;
};
