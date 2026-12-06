#pragma once

#include <array>
#include <cstdint>

// Twenty and the garden sound path. Twenty splits into two Tens, one for each
// end of a path of ten stepping stones. The Navigator records the wind leaves
// at one end and the water rill at the other, and each Ten lays its ten-mark
// strip along the path. The wind's pattern repeats every two stones and the
// rill's every five, so their strong beats meet on exactly one stone in ten.
// Sliding a strip moves that meeting. With both patterns starting on the first
// stone the trail can be kept. Rejoined, Twenty walks it there and back:
// ten beats and ten more, twenty in all.
struct FCoastTwentyPuzzle
{
    enum class ESound : std::uint8_t { Rest, Rustle, Splash, Drip };
    enum class EAction { Begin, Regroup, LeavesEnd, RillEnd, RecordWind, RecordWater, SlideWind, SlideWaterEarlier, SlideWaterLater, Listen, Keep, Walk, Back };
    using FRecord = std::array<std::uint8_t, 8>;
    static constexpr int Cells = 20, Group = 10, Stones = 10, WindPeriod = 2, WaterPeriod = 5, Beats = 2 * Stones;
    // Where each recording happens to begin, counted in stones past its strong beat.
    static constexpr int WindFound = 1, WaterFound = 3;

    bool Active = false, Split = false, HasKept = false, Walked = false;
    std::array<bool, 2> AtEnd{false, false};      // a Ten stands at the leaves end (0) or the rill end (1)
    std::array<bool, 2> Recorded{false, false};
    std::array<int, 2> Shift{0, 0};               // stones each pattern is slid along its strip

    // Twenty stands four cells wide and five tall. The left two columns leave as the
    // leaves-end Ten and the right two as the rill-end Ten, each in Ten's reading order.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : (Id % 4) / 2; }
    static constexpr int IndexInGroup(int Id) { return Id < 0 || Id >= Cells ? -1 : (Id / 4) * 2 + Id % 2; }

    // The wind rustles and rests; the rill splashes, drips, rests, drips and rests.
    static constexpr ESound Wind(int Stone, int Slide)
    {
        return ((Stone - Slide) % WindPeriod + WindPeriod) % WindPeriod == 0 ? ESound::Rustle : ESound::Rest;
    }
    static constexpr ESound Water(int Stone, int Slide)
    {
        constexpr ESound Pattern[WaterPeriod] = {ESound::Splash, ESound::Drip, ESound::Rest, ESound::Drip, ESound::Rest};
        return Pattern[((Stone - Slide) % WaterPeriod + WaterPeriod) % WaterPeriod];
    }
    // The one stone in ten, counted from 0, where the rustle and the splash fall together.
    static constexpr int Meeting(int WindSlide, int WaterSlide)
    {
        for (int Stone = 0; Stone < Stones; ++Stone)
            if (Wind(Stone, WindSlide) == ESound::Rustle && Water(Stone, WaterSlide) == ESound::Splash) return Stone;
        return -1;
    }
    bool BothRecorded() const { return Recorded[0] && Recorded[1]; }
    int Meeting() const { return BothRecorded() ? Meeting(Shift[0], Shift[1]) : -1; }
    bool Aligned() const { return BothRecorded() && Shift[0] == 0 && Shift[1] == 0; }
    bool HeardTrail() const { return Heard; }
    bool Complete() const { return HasKept && Walked; }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        case EAction::LeavesEnd: case EAction::RillEnd: return Split;
        // Each voice is recorded where it lives, with a Ten there to hold the strip.
        case EAction::RecordWind: return Split && AtEnd[0] && !Recorded[0];
        case EAction::RecordWater: return Split && AtEnd[1] && !Recorded[1];
        case EAction::SlideWind: return Split && AtEnd[0] && Recorded[0];
        case EAction::SlideWaterEarlier: case EAction::SlideWaterLater: return Split && AtEnd[1] && Recorded[1];
        case EAction::Listen: return Split && AtEnd[0] && AtEnd[1] && BothRecorded();
        case EAction::Keep: return Split && AtEnd[0] && AtEnd[1] && Heard && Aligned() && !HasKept;
        case EAction::Walk: return !Split && HasKept;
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
            AtEnd = {false, false};
            // Rejoined, Twenty carries the kept trail: both patterns back on the first stone.
            if (!Split && HasKept) Shift = {0, 0};
            break;
        case EAction::LeavesEnd: AtEnd[0] = !AtEnd[0]; break;
        case EAction::RillEnd: AtEnd[1] = !AtEnd[1]; break;
        case EAction::RecordWind: Recorded[0] = true; Shift[0] = WindFound; break;
        case EAction::RecordWater: Recorded[1] = true; Shift[1] = WaterFound; break;
        case EAction::SlideWind: Shift[0] = (Shift[0] + 1) % WindPeriod; break;
        case EAction::SlideWaterEarlier: Shift[1] = (Shift[1] + WaterPeriod - 1) % WaterPeriod; break;
        case EAction::SlideWaterLater: Shift[1] = (Shift[1] + 1) % WaterPeriod; break;
        case EAction::Listen: Heard = true; return true;
        case EAction::Keep: HasKept = true; return true;
        case EAction::Walk: Walked = true; return true;
        case EAction::Back: Active = false; break;
        }
        Heard = false;
        return true;
    }

    FRecord Encode() const
    {
        return {'T', 'G', 1,
            std::uint8_t(Active | (Split << 1) | (AtEnd[0] << 2) | (AtEnd[1] << 3) | (Recorded[0] << 4) | (Recorded[1] << 5) | (HasKept << 6) | (Walked << 7)),
            std::uint8_t(Shift[0]), std::uint8_t(Shift[1]), 0, 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastTwentyPuzzle& Out)
    {
        if (Bytes[0] != 'T' || Bytes[1] != 'G' || Bytes[2] != 1 || Bytes[4] >= WindPeriod || Bytes[5] >= WaterPeriod ||
            Bytes[6] != 0 || Bytes[7] != 0) return false;
        FCoastTwentyPuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.AtEnd = {(F & 4) != 0, (F & 8) != 0};
        Read.Recorded = {(F & 16) != 0, (F & 32) != 0}; Read.HasKept = F & 64; Read.Walked = F & 128;
        Read.Shift = {Bytes[4], Bytes[5]};
        if (!Read.Split && (Read.AtEnd[0] || Read.AtEnd[1])) return false;
        for (int S = 0; S < 2; ++S) if (!Read.Recorded[S] && Read.Shift[S] != 0) return false;
        if ((Read.HasKept && !Read.BothRecorded()) || (Read.Walked && !Read.HasKept)) return false;
        if (!Read.Split && Read.HasKept && !Read.Aligned()) return false;
        Out = Read;
        return true;
    }

private:
    bool Heard = false;
};
