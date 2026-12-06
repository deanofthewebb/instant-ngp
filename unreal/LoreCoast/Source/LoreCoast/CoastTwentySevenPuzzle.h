#pragma once

#include <array>
#include <cstdint>
#include <utility>

// Twenty-Seven and the inlet model on the chart table. Twenty-Seven splits into
// Eighteen and Nine, and Eighteen into two Nines: 9 + 9 + 9 = 27. Each Nine
// holds one nine-cell layer of the model, a three-by-three plate whose cells
// are land, water or path: the seabed, the shore and the hilltops. A Nine lifts
// its layer to be looked at before it slides onto the model. Three layers make
// a cube three cells wide, three deep and three high, twenty-seven cells and no
// more, and from above only the top nine show. Rejoined, Twenty-Seven reverses
// the stack: the bottom layer comes to the top, and a low route that lay
// beneath the top view is found. The top layer can always be pulled off again.
struct FCoastTwentySevenPuzzle
{
    enum class ECell : std::uint8_t { Water, Land, Path };
    enum class EAction { Begin, Regroup, Divide, LiftBed, LiftShore, LiftHill, SlideBed, SlideShore, SlideHill, Reverse, Back };
    using FRecord = std::array<std::uint8_t, 8>;
    static constexpr int Cells = 27, Group = 9, Layers = 3, Wide = 3;
    // The layers, named for their place in the inlet. The seabed carries the low route.
    static constexpr int Bed = 0, Shore = 1, Hill = 2, Route = Bed;

    bool Active = false, Assembled = false, Revealed = false;
    int Parts = 1;                                // 1 Twenty-Seven, 2 Eighteen and Nine, 3 three Nines
    int Lifted = -1;                              // the layer its Nine holds up to be looked at, or -1
    unsigned Seen = 0;                            // one bit for each layer that has been looked at
    int Height = 0;                               // layers on the model
    std::array<int, Layers> Stack{-1, -1, -1};    // the layers on the model, from the bottom up

    // Twenty-Seven stands three cells wide and nine tall. The upper three rows leave as Nine and
    // the lower six as Eighteen; Eighteen's lower and upper halves then leave as two more Nines.
    // Stage is the number of friends: 1, 2 or 3. The answer is the number the cell's friend stands for.
    static constexpr int GroupForCell(int Id, int Stage)
    {
        return Id < 0 || Id >= Cells || Stage < 1 || Stage > 3 ? -1 : Stage == 1 ? Cells : Stage == 2 && Id < 2 * Group ? 2 * Group : Group;
    }
    static constexpr int IndexInGroup(int Id, int Stage)
    {
        return GroupForCell(Id, Stage) < 0 ? -1 : Stage == 1 ? Id : Stage == 2 && Id < 2 * Group ? Id : Id % Group;
    }
    // The Nine a cell ends in, counted from the floor: it holds the layer of the same number.
    static constexpr int NineForCell(int Id) { return Id < 0 || Id >= Cells ? -1 : Id / Group; }

    // A plate's nine cells count along the rows from the front edge, as a Nine's cells count from the floor.
    static constexpr ECell CellAt(int Layer, int K)
    {
        constexpr ECell W = ECell::Water, L = ECell::Land, P = ECell::Path;
        constexpr ECell Plates[Layers][Group] = {
            {W, W, W, P, P, P, W, W, W},      // the seabed: a path of three from bank to bank
            {L, W, L, W, W, W, L, W, L},      // the shore: land at the four corners
            {L, W, L, L, W, L, L, W, L}};     // the hilltops: two banks and the channel between them
        return Plates[Layer][K];
    }
    static constexpr int Count(int Layer, ECell Kind)
    {
        int Found = 0;
        for (int K = 0; K < Group; ++K) Found += CellAt(Layer, K) == Kind;
        return Found;
    }
    static constexpr int LayerFor(EAction A)
    {
        return A == EAction::LiftBed || A == EAction::SlideBed ? Bed : A == EAction::LiftShore || A == EAction::SlideShore ? Shore : Hill;
    }

    bool HasSeen(int Layer) const { return (Seen >> Layer) & 1u; }
    int LevelOf(int Layer) const
    {
        for (int I = 0; I < Height; ++I) if (Stack[I] == Layer) return I;
        return -1;
    }
    bool OnModel(int Layer) const { return LevelOf(Layer) >= 0; }
    int Top() const { return Height > 0 ? Stack[Height - 1] : -1; }
    bool Cube() const { return Height == Layers; }
    int CellsOn() const { return Height * Group; }
    // From above only the top layer shows: nine cells at most, and the rest lie beneath.
    int Beneath() const { return Height > 0 ? (Height - 1) * Group : 0; }
    // What the chart shows at plate cell K: the top layer's cell, or -1 on an empty model.
    int TopView(int K) const { return Height > 0 ? int(CellAt(Top(), K)) : -1; }
    bool RouteShows() const { return Cube() && Top() == Route; }
    bool Complete() const { return Seen == 7u && Assembled && Revealed; }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Back: return true;
        // Twenty-Seven parts into Eighteen and Nine; only Eighteen can part again.
        case EAction::Regroup: return Parts <= 2;
        case EAction::Divide: return Parts >= 2;
        // A Nine lifts its own layer to be looked at while the layer is off the model.
        case EAction::LiftBed: case EAction::LiftShore: case EAction::LiftHill:
            return Parts == 3 && !OnModel(LayerFor(A));
        // A layer that has been looked at slides onto the top of the model; only the top layer pulls off.
        case EAction::SlideBed: case EAction::SlideShore: case EAction::SlideHill:
            return Parts == 3 && (OnModel(LayerFor(A)) ? Top() == LayerFor(A) : HasSeen(LayerFor(A)));
        // Turning the whole cube over takes all twenty-seven.
        case EAction::Reverse: return Parts == 1 && Cube();
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        case EAction::Regroup: Parts = Parts == 1 ? 2 : 1; break;
        case EAction::Divide: Parts = Parts == 2 ? 3 : 2; Lifted = -1; break;
        case EAction::LiftBed: case EAction::LiftShore: case EAction::LiftHill:
            Lifted = Lifted == LayerFor(A) ? -1 : LayerFor(A);
            Seen |= 1u << LayerFor(A);
            break;
        case EAction::SlideBed: case EAction::SlideShore: case EAction::SlideHill:
            if (OnModel(LayerFor(A))) { Stack[--Height] = -1; break; }
            Stack[Height++] = LayerFor(A);
            if (Lifted == LayerFor(A)) Lifted = -1;
            if (Cube()) Assembled = true;
            break;
        case EAction::Reverse:
            // The bottom layer comes to the top; the middle one stays in the middle.
            std::swap(Stack[0], Stack[Layers - 1]);
            if (RouteShows()) Revealed = true;
            break;
        case EAction::Back: Active = false; break;
        }
        return true;
    }

    FRecord Encode() const
    {
        return {'T', 'C', 1, std::uint8_t(Active | (Assembled << 1) | (Revealed << 2)), std::uint8_t(Parts), std::uint8_t(Lifted + 1),
            std::uint8_t(Seen), std::uint8_t((Stack[0] + 1) | ((Stack[1] + 1) << 2) | ((Stack[2] + 1) << 4))};
    }
    static bool Decode(const FRecord& Bytes, FCoastTwentySevenPuzzle& Out)
    {
        if (Bytes[0] != 'T' || Bytes[1] != 'C' || Bytes[2] != 1 || Bytes[3] > 7 || Bytes[4] < 1 || Bytes[4] > 3 ||
            Bytes[5] > Layers || Bytes[6] > 7 || Bytes[7] > 63) return false;
        FCoastTwentySevenPuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Assembled = F & 2; Read.Revealed = F & 4;
        Read.Parts = Bytes[4]; Read.Lifted = int(Bytes[5]) - 1; Read.Seen = Bytes[6];
        for (int I = 0; I < Layers; ++I)
        {
            const int Layer = int((Bytes[7] >> (2 * I)) & 3) - 1;
            if (Layer < 0) continue;
            // The stack has no gaps, holds a layer once, and holds only layers that were looked at first.
            if (I != Read.Height || Read.OnModel(Layer) || !Read.HasSeen(Layer)) return false;
            Read.Stack[Read.Height++] = Layer;
        }
        // Only one of three Nines holds a layer up, and never one that is on the model.
        if (Read.Lifted >= 0 && (Read.Parts != 3 || Read.OnModel(Read.Lifted) || !Read.HasSeen(Read.Lifted))) return false;
        if ((Read.Cube() && !Read.Assembled) || (Read.Assembled && Read.Seen != 7u) || (Read.Revealed && !Read.Assembled)) return false;
        Out = Read;
        return true;
    }
};
