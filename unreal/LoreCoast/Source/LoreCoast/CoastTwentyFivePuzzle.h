#pragma once

#include "CoastNinePuzzle.h"
#include <array>
#include <cstdint>

// Twenty-Five and the square that holds a story. At the inlet chart table
// Twenty-Five splits into Twenty and the returning Five. The story panel is
// five places wide and five tall, and one place in every row is a reserved
// window: the five windows run down the diagonal. Twenty lays the twenty story
// tiles around them five at a time, one tile in every row: 5, 10, 15, 20.
// Then Five visits the windows from the top. In each one the Explorer chooses
// a shadow and the Navigator attaches a sound cue, the matching slot of Nine's
// kept harbor phrase. Rejoined, Twenty-Five is a five-by-five reading frame
// and plays the panel window by window: 20 + 5 = 25.
struct FCoastTwentyFivePuzzle
{
    using ESound = FCoastNinePuzzle::ESound;
    using FPhrase = FCoastNinePuzzle::FPhrase;
    enum class EDetail : std::uint8_t { None, Ferry, Lantern, Gull };
    enum class EAction { Begin, Regroup, Lay, Lift, PreviousWindow, NextWindow, Ferry, Lantern, Gull, Attach, Play, Back };
    using FRecord = std::array<std::uint8_t, 12>;
    static constexpr int Cells = 25, Side = 5, Windows = 5, Tiles = 20, Lots = 4, PerLot = 5;

    bool Active = false, Split = false, Played = false;
    int Laid = 0;                             // lots of five tiles on the panel, 0 to 4
    int Cursor = 0;                           // the window Five is visiting, counted from the top
    std::array<EDetail, Windows> Detail{};    // the Explorer's shadow in each window
    FPhrase Cue{};                            // the panel's own copy of each attached cue
    std::array<bool, Windows> Attached{};     // a rest is a cue too, so the attaching is kept apart
    // Nine's kept phrase as offered this visit; it comes from Nine's bench and is not saved here.
    FPhrase Offered = Fallback();

    // Twenty-Five stands five columns wide and five tall: the left four columns leave as Twenty,
    // the right column as Five. Twenty keeps its reading order; Five counts up her column.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : Id % Side == 4 ? 5 : 20; }
    static constexpr int IndexInGroup(int Id) { return Id < 0 || Id >= Cells ? -1 : Id % Side == 4 ? Id / Side : (Id / Side) * 4 + Id % Side; }
    // The panel's rows count from the top and its columns from the left. Every row keeps its window
    // on the diagonal; a lot lays one tile in every row, in the row's next place that is not a window.
    static constexpr int WindowColumn(int Row) { return Row; }
    static constexpr int TileColumn(int Lot, int Row) { return Lot < Row ? Lot : Lot + 1; }
    // The phrase the windows use when Nine's bench has kept none.
    static constexpr FPhrase Fallback() { return {ESound::Knock, ESound::Rest, ESound::Slap, ESound::Rest, ESound::Reply}; }
    static constexpr EDetail DetailFor(EAction A)
    {
        return A == EAction::Ferry ? EDetail::Ferry : A == EAction::Lantern ? EDetail::Lantern :
            A == EAction::Gull ? EDetail::Gull : EDetail::None;
    }

    int TilesLaid() const { return Laid * PerLot; }
    bool Tiled() const { return Laid == Lots; }
    bool Dressed(int W) const { return Detail[W] != EDetail::None && Attached[W]; }
    // Windows are finished in order from the top: the number of finished windows.
    int DressedCount() const
    {
        int W = 0;
        while (W < Windows && Dressed(W)) ++W;
        return W;
    }
    bool Bare() const
    {
        for (int W = 0; W < Windows; ++W) if (Detail[W] != EDetail::None || Attached[W]) return false;
        return true;
    }
    // Places of the twenty-five that are finished: tiles laid and windows with a shadow and a cue.
    int Filled() const { return TilesLaid() + DressedCount(); }
    bool Ready() const { return Tiled() && DressedCount() == Windows; }
    bool Complete() const { return Played; }
    void Offer(const FPhrase& P) { if (FCoastNinePuzzle::Complete(P)) Offered = P; }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        case EAction::Lay: return Split && Laid < Lots;
        // Tiles come off again only while every window is still empty.
        case EAction::Lift: return Split && Laid > 0 && Bare();
        case EAction::PreviousWindow: return Split && Cursor > 0;
        // Five steps on once the window she is visiting has its shadow and its cue.
        case EAction::NextWindow: return Split && Tiled() && Cursor + 1 < Windows && Dressed(Cursor);
        // A window is dressed only with the whole story around it: all twenty tiles.
        case EAction::Ferry: case EAction::Lantern: case EAction::Gull: return Split && Tiled() && Detail[Cursor] != DetailFor(A);
        // The cue is the window's own slot of the offered phrase; it can be refreshed when that phrase has changed.
        case EAction::Attach: return Split && Tiled() && !(Attached[Cursor] && Cue[Cursor] == Offered[Cursor]);
        // Only the whole Twenty-Five reads the finished panel.
        case EAction::Play: return !Split && Ready();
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
        {
            Split = !Split;
            // Apart, Five starts at the first window that still needs something.
            const int Done = DressedCount();
            Cursor = !Split ? 0 : Done < Windows ? Done : Windows - 1;
            // Rejoined around a finished panel, Twenty-Five reads it through.
            if (!Split && Ready()) Played = true;
            break;
        }
        case EAction::Lay: ++Laid; break;
        case EAction::Lift: --Laid; break;
        case EAction::PreviousWindow: --Cursor; break;
        case EAction::NextWindow: ++Cursor; break;
        case EAction::Ferry: case EAction::Lantern: case EAction::Gull: case EAction::Attach:
        {
            const bool Was = Dressed(Cursor);
            if (A == EAction::Attach) { Cue[Cursor] = Offered[Cursor]; Attached[Cursor] = true; }
            else Detail[Cursor] = DetailFor(A);
            // The choice that finishes a window sends Five on to the next one.
            if (!Was && Dressed(Cursor) && Cursor + 1 < Windows) ++Cursor;
            break;
        }
        case EAction::Play: Played = true; break;
        case EAction::Back: Active = false; break;
        }
        return true;
    }

    FRecord Encode() const
    {
        using N = FCoastNinePuzzle;
        std::uint16_t Shades = 0;
        std::uint8_t Pins = 0;
        for (int W = 0; W < Windows; ++W)
        {
            Shades |= std::uint16_t(static_cast<int>(Detail[W]) << (2 * W));
            Pins |= std::uint8_t(Attached[W] << W);
        }
        return {'T', 'P', 1, std::uint8_t(Active | (Split << 1) | (Played << 2)), std::uint8_t(Laid), std::uint8_t(Cursor),
            std::uint8_t(Shades & 255), std::uint8_t(Shades >> 8), N::Pack(Cue, 0), N::Pack(Cue, 1), Pins, 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastTwentyFivePuzzle& Out)
    {
        using N = FCoastNinePuzzle;
        if (Bytes[0] != 'T' || Bytes[1] != 'P' || Bytes[2] != 1 || Bytes[3] > 7 || Bytes[4] > Lots || Bytes[5] >= Windows ||
            Bytes[7] > 3 || Bytes[10] > 31 || Bytes[11] != 0) return false;
        FCoastTwentyFivePuzzle Read;
        const int F = Bytes[3], Shades = Bytes[6] | (Bytes[7] << 8);
        Read.Active = F & 1; Read.Split = F & 2; Read.Played = F & 4;
        Read.Laid = Bytes[4]; Read.Cursor = Bytes[5];
        if (!N::Unpack(Bytes[8], Bytes[9], Read.Cue)) return false;
        for (int W = 0; W < Windows; ++W)
        {
            Read.Detail[W] = static_cast<EDetail>((Shades >> (2 * W)) & 3);
            Read.Attached[W] = ((Bytes[10] >> W) & 1) != 0;
            // A window without a cue keeps none.
            if (!Read.Attached[W] && Read.Cue[W] != ESound::Rest) return false;
        }
        // Windows are finished in order from the top, and nothing lies beyond the one in hand.
        const int Done = Read.DressedCount();
        for (int W = Done + 1; W < Windows; ++W) if (Read.Detail[W] != EDetail::None || Read.Attached[W]) return false;
        // Shadows and cues need all twenty tiles; Five stands no further than the first unfinished window.
        if (!Read.Tiled() && !Read.Bare()) return false;
        if (Read.Cursor > Done || (!Read.Split && Read.Cursor != 0)) return false;
        // The panel has been played exactly when Twenty-Five has rejoined around a finished one.
        if (Read.Played ? !Read.Ready() : (!Read.Split && Read.Ready())) return false;
        Out = Read;
        return true;
    }
};
