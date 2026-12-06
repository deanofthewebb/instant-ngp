// Standalone test of the state and sampled paths used by the Unreal actor.
#include "../Source/LoreCoast/CoastNumberPuzzle.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>

using Puzzle = FCoastNumberPuzzle;
using Cell = FCoastCellPosition;
constexpr float Tolerance = 0.001f;

bool SamePosition(Cell A, Cell B)
{
    return std::abs(A.X - B.X) < Tolerance && std::abs(A.Y - B.Y) < Tolerance &&
           std::abs(A.Z - B.Z) < Tolerance;
}

bool ClearsBox(Cell P, Cell Center, Cell HalfSize)
{
    constexpr float Half = Puzzle::CellSize / 2.0f;
    return std::abs(P.X - Center.X) >= Half + HalfSize.X - Tolerance ||
           std::abs(P.Y - Center.Y) >= Half + HalfSize.Y - Tolerance ||
           std::abs(P.Z - Center.Z) >= Half + HalfSize.Z - Tolerance;
}

struct Box
{
    Cell Low, High;
};

std::array<double, 2> SignalScreenRange(Box Bounds, Cell Camera)
{
    // ReturnToSignal faces (0, 0, 165). Project the eight corners onto the
    // horizontal screen axis, retaining perspective and the small upward pitch.
    const double Horizontal = std::hypot(Camera.X, Camera.Y);
    const double Rise = 165.0 - Camera.Z;
    const double Length = std::hypot(Horizontal, Rise);
    std::array<double, 8> ScreenX;
    std::size_t I = 0;
    for (float X : {Bounds.Low.X, Bounds.High.X})
        for (float Y : {Bounds.Low.Y, Bounds.High.Y})
            for (float Z : {Bounds.Low.Z, Bounds.High.Z})
            {
                const double DX = X - Camera.X, DY = Y - Camera.Y;
                const double Right = (Camera.Y * DX - Camera.X * DY) / Horizontal;
                const double Depth = (-Camera.X * DX - Camera.Y * DY + Rise * (Z - Camera.Z)) / Length;
                assert(Depth > 0);
                ScreenX[I++] = Right / Depth;
            }
    const auto Extent = std::minmax_element(ScreenX.begin(), ScreenX.end());
    return {*Extent.first, *Extent.second};
}

void VerifyOccupiedSquareVisible(Cell WaitingOne, Cell DoubleBase)
{
    const Box One{{WaitingOne.X-56.81f, WaitingOne.Y-48.51f, 0},
                  {WaitingOne.X+56.81f, WaitingOne.Y+40, 163}};
    const Box Square{{DoubleBase.X-67, DoubleBase.Y-61, 0},
                     {DoubleBase.X+67, DoubleBase.Y+61, 6.4f}};
    for (Cell Camera : {Cell{155,-540,150}, Cell{219,-778,143}})
    {
        const auto Mask = SignalScreenRange(One, Camera);
        const auto Pad = SignalScreenRange(Square, Camera);
        assert(Mask[1] + .01 < Pad[0] || Pad[1] + .01 < Mask[0]);
        assert(Mask[0] > -.637 && Mask[1] < .637); // Keep One inside the 65° view.
    }
}

bool Separate(Box A, Box B)
{
    return A.High.X <= B.Low.X + Tolerance || B.High.X <= A.Low.X + Tolerance ||
           A.High.Y <= B.Low.Y + Tolerance || B.High.Y <= A.Low.Y + Tolerance ||
           A.High.Z <= B.Low.Z + Tolerance || B.High.Z <= A.Low.Z + Tolerance;
}

void VerifyArtPose(const Puzzle& Before, const Puzzle& After, float Progress)
{
    // Conservative bounds in centimetres from the re-imported Face 03 geometry
    // with its face pointing down the aisle (-Y) and its pivot between the soles.
    std::array<std::array<Box, 2>, Puzzle::UnitCount> Units;
    constexpr Box Fixtures[] = {
        {{68,-94,210},{108,-82,246}}, {{88,-102,235},{116,-74,265}},
        {{98,-92,256},{106,84,264}}, {{Puzzle::SignalPostX-4.5f,75.5f,0},{Puzzle::SignalPostX+4.5f,84.5f,264}},
        {{Puzzle::DoubleContactX-67,31,0},{Puzzle::DoubleContactX+67,153,6}}, {{86,23,0},{234,161,6}}
    };
    for (int Id = 0; Id < Puzzle::UnitCount; ++Id)
    {
        const auto Pose = After.VisualPose(Before, Id, Progress);
        const auto P = Pose.Cell;
        const auto W = Pose.OneWeight;
        assert(W >= 0 && W <= 1);
        const float Floor = P.Z - 40;
        const float Bottom = Floor + Puzzle::OneBodyBase * W;
        assert(Floor >= -Tolerance);
        if (Progress == 0) assert(SamePosition(P, Before.GetCell(Id)) && W == float(Before.IsLooseOne(Id)));
        if (Progress == 1) assert(SamePosition(P, After.GetCell(Id)) && W == float(After.IsLooseOne(Id)));

        Units[Id] = {{
            {{P.X - 40, P.Y - 40, Bottom}, {P.X + 40, P.Y + 40, Bottom + 80}},
            {{P.X - 56.81f*W, P.Y - 48.51f*W, Floor}, {P.X + 56.81f*W, P.Y + 6.31f*W, Floor + 163*W}}
        }};
        for (auto Shape : Units[Id])
        {
            for (auto Fixture : Fixtures) assert(Separate(Shape, Fixture));
            for (int Other = 0; Other < Id; ++Other)
                for (auto Peer : Units[Other]) assert(Separate(Shape, Peer));
        }
    }
}

void VerifyTransferFaces(const Puzzle& Before, const Puzzle& After, float Progress,
                         const Puzzle::FStudyBlend& Blend)
{
    const bool Opening = Before.StackHeight + After.StackHeight == 3;
    const bool Tower = Before.StackHeight + After.StackHeight == 5;
    for (bool HasOpeningParts : {false, true})
        for (bool HasTowerParts : {false, true})
        {
            const auto Cast = After.TransferCast(Before, Blend, Progress, HasOpeningParts, HasTowerParts);
            const bool Active = Progress > 0 && Progress < 1 &&
                ((Opening && HasOpeningParts) || (Tower && HasTowerParts));
            if (!Active)
            {
                assert(Cast.TravelerId == -1 && !Cast.AnchorHeight && !Cast.JoinedHeight);
                continue;
            }
            const auto& Higher = Before.StackHeight > After.StackHeight ? Before : After;
            const int ExpectedTraveler = Opening ? Higher.PartnerId : 3 - Higher.PartnerId;
            const auto Top = After.VisualPose(Before, ExpectedTraveler, Blend.Motion).Cell;
            const auto Base = After.VisualPose(Before, 0, Blend.Motion).Cell;
            const bool Registered = Top.X == Base.X && Top.Y == Base.Y &&
                std::abs(Top.Z - Base.Z - Puzzle::CellSize * (Higher.StackHeight - 1)) < Tolerance;
            if (Cast.JoinedHeight)
            {
                assert(Cast.JoinedHeight == Higher.StackHeight && Cast.TravelerId == -1 && !Cast.AnchorHeight);
                assert(Registered);
            }
            else
            {
                // Cover both outer travelers and the anchored One. The remaining
                // third unit keeps its native face and stays outside these slots.
                assert(Cast.AnchorHeight == Higher.StackHeight - 1 && Cast.TravelerId == ExpectedTraveler);
                assert(Cast.TravelerId != 0);
                if (Opening)
                {
                    assert(!Registered);
                    const auto Bystander = After.VisualPose(Before, 3 - Cast.TravelerId, Blend.Motion);
                    assert(Bystander.OneWeight == 1.f);
                }
            }
        }
}

void VerifyTransition(const Puzzle& Before, const Puzzle& After)
{
    for (int Frame = 0; Frame <= 1000; ++Frame)
    {
        const float Progress = static_cast<float>(Frame) / 1000.0f;
        const auto Blend = After.StudyBlend(Before, Progress);
        VerifyTransferFaces(Before, After, Progress, Blend);
        const auto& Source = Blend.FromPrevious ? Before : After;
        assert(Blend.Weight >= -Tolerance && Blend.Weight <= 1.f + Tolerance);
        if (Before.StackHeight != After.StackHeight && Blend.Weight > 0)
            assert(Blend.Motion == 0.f || Blend.Motion == 1.f);
        VerifyArtPose(Before, After, Blend.Motion);
        std::array<Cell, Puzzle::UnitCount> Cells;
        for (int Id = 0; Id < Puzzle::UnitCount; ++Id)
        {
            const auto Pose = After.VisualPose(Before, Id, Blend.Motion);
            const int Height = Blend.CellHeight(Source.StackRank(Id));
            if (Blend.Weight > 0.f)
                assert(Height == (Source.IsLooseOne(Id) ? 1 : Source.StackHeight));
            else if (Before.StackHeight == 3 || After.StackHeight == 3)
                assert(Height == (Id == 0 || Id == After.PartnerId ? 2 : 1));
            else
                assert(Height == 1);
            Cells[Id] = Pose.Cell;
            if (Height > 1)
            {
                // Two's shoe sole is 3 mm above its import pivot. Three's is 2 mm.
                const float Sole = Height == 2 ? .3f : .2f;
                Cells[Id].Z += (42.f - Sole) * Blend.Weight;
                const auto Base = After.VisualPose(Before, 0, Blend.Motion).Cell;
                assert(std::abs(Pose.Cell.Z - Base.Z - Source.StackRank(Id)*80.f) < Tolerance || Blend.Weight == 0);
            }
            else Cells[Id].Z += Puzzle::OneBodyBase * Pose.OneWeight;
            assert(Cells[Id].Z >= Puzzle::CellSize / 2.0f);
            // The full sweep of the handle, its housing and lit globe, the
            // overhead return, and the post from the actual encounter actor.
            assert(ClearsBox(Cells[Id], {88,-88,228}, {20,6,18}));
            assert(ClearsBox(Cells[Id], {102,-88,250}, {14,14,15}));
            assert(ClearsBox(Cells[Id], {102,-4,260}, {4,88,4}));
            assert(ClearsBox(Cells[Id], {Puzzle::SignalPostX,80,132}, {4.5f,4.5f,132}));
            // Also check the raised stations, including travel after placement.
            assert(ClearsBox(Cells[Id], {Puzzle::DoubleContactX,92,3}, {67,61,3}));
            assert(ClearsBox(Cells[Id], {160,92,3}, {74,69,3}));
            if (Frame == 0) assert(SamePosition(Pose.Cell, Before.GetCell(Id)));
            if (Frame == 1000) assert(SamePosition(Pose.Cell, After.GetCell(Id)));
            for (int Earlier = 0; Earlier < Id; ++Earlier)
            {
                const auto A = Cells[Earlier];
                const auto B = Cells[Id];
                // Cubes may share a face. Their 80 cm solids must never overlap.
                assert(std::abs(A.X - B.X) >= Puzzle::CellSize - Tolerance ||
                       std::abs(A.Y - B.Y) >= Puzzle::CellSize - Tolerance ||
                       std::abs(A.Z - B.Z) >= Puzzle::CellSize - Tolerance);
            }
        }
    }
}

void Change(Puzzle& State, bool (Puzzle::*Action)())
{
    const Puzzle Before = State;
    assert((State.*Action)());
    VerifyTransition(Before, State);
}

void ExerciseSequence(bool OtherPair, bool OtherSplitSide, bool PlaceOneFirst)
{
    Puzzle State;
    assert(!State.Split() && !State.Reach() && !State.SwitchGroup() && !State.Place());
    for (int Id = 0; Id < Puzzle::UnitCount; ++Id)
        assert(State.GetCell(Id).Z == Puzzle::CellSize / 2.0f);

    if (OtherPair) Change(State, &Puzzle::ChooseOtherSide);
    assert(State.IsLeftChoice() == OtherPair);
    const int Partner = OtherPair ? 2 : 1;
    const int Loose = OtherPair ? 1 : 2;
    Change(State, &Puzzle::Join);
    assert(State.StackRank(0) == 0 && State.StackRank(Partner) == 1 && State.StackRank(Loose) == 2);
    assert(State.GetCell(Partner).X == 0 && State.GetCell(Loose).X != 0);
    assert(!State.ChooseOtherSide());
    assert(State.StackHeight == 2 && !State.Reach() && !State.Place());
    Change(State, &Puzzle::Split);
    Change(State, &Puzzle::Join);
    Change(State, &Puzzle::Join);
    assert(!State.Join() && !State.SwitchGroup() && !State.Place());
    assert(!State.bLanternReached && !State.bFerryCalled);
    Change(State, &Puzzle::Split);
    assert(!State.bLanternReached && !State.bFerryCalled && !State.Place());
    Change(State, &Puzzle::Join);
    Change(State, &Puzzle::Reach);
    assert(State.bLanternReached && !State.bFerryCalled && !State.Reach());
    if (OtherSplitSide) Change(State, &Puzzle::ChooseOtherSide);
    const bool LooseOnLeft = OtherPair == OtherSplitSide;
    assert(State.IsLeftChoice() == LooseOnLeft);
    Change(State, &Puzzle::Split);
    assert(!State.bDoublePlaced && !State.bSinglePlaced && !State.bFerryCalled);
    assert(State.GetCell(Loose).X == (LooseOnLeft ? Puzzle::ContactX : Puzzle::RightStagingX));
    assert(State.GetCell(Partner).Z == 1.5f * Puzzle::CellSize);

    if (PlaceOneFirst) Change(State, &Puzzle::SwitchGroup);
    Change(State, &Puzzle::Place);
    assert(!State.Place() && !State.bFerryCalled);
    assert(State.bSinglePlaced == PlaceOneFirst && State.bDoublePlaced != PlaceOneFirst);
    if (State.bDoublePlaced) VerifyOccupiedSquareVisible(State.GetCell(Loose), State.GetCell(0));
    for (int Id = 0; Id < Puzzle::UnitCount; ++Id)
    {
        const auto Pose = State.GetCell(Id);
        const bool OnPad = Id != Loose ? State.bDoublePlaced : State.bSinglePlaced;
        const float Floor = OnPad ? Puzzle::ContactHeight : 0.0f;
        const float ExpectedHeight = (Id == Partner ? 1.5f : 0.5f) * Puzzle::CellSize + Floor;
        assert(Pose.Z == ExpectedHeight);
        assert(Pose.Y == (OnPad ? Puzzle::ContactY : Puzzle::StagingY));
    }

    // Change your mind with either group already placed. IDs withdraw to
    // clear assembly positions before joining, including from both pads.
    for (auto Action : {&Puzzle::Join, &Puzzle::Split})
    {
        Puzzle Alt = State;
        Change(Alt, Action);
        assert(!Alt.bDoublePlaced && !Alt.bSinglePlaced && !Alt.bFerryCalled);
    }
    Change(State, &Puzzle::SwitchGroup);
    Change(State, &Puzzle::Place);
    assert(State.bFerryCalled && State.bDoublePlaced && State.bSinglePlaced);
    assert(State.GetCell(Loose).X == Puzzle::ContactX && State.GetCell(Partner).X == Puzzle::DoubleContactX);
    assert(!State.Place());
    for (auto Action : {&Puzzle::Join, &Puzzle::Split})
    {
        Puzzle Alt = State;
        Change(Alt, Action);
        assert(Alt.bFerryCalled && Alt.bLanternReached && !Alt.bDoublePlaced && !Alt.bSinglePlaced);
    }
    // Fully separate and choose the opposite adjacent partner on a replay.
    Change(State, &Puzzle::Split);
    Change(State, &Puzzle::ChooseOtherSide);
    Change(State, &Puzzle::Join);
    assert(State.StackRank(Loose) == 1 && State.StackRank(Partner) == 2);
}

void CheckRestoredLantern()
{
    Puzzle P;
    auto RoundTrip = [&P]()
    {
        Puzzle Restored;
        assert(Puzzle::Decode(P.Encode(), Restored));
        assert(P.Encode() == Restored.Encode());
        for (int I = 0; I < Puzzle::UnitCount; ++I)
            assert(SamePosition(P.GetCell(I), Restored.GetCell(I)));
    };
    P.ChooseOtherSide();
    P.Join(); RoundTrip();
    P.Join(); P.Reach(); P.ChooseOtherSide(); RoundTrip();
    P.Split(); P.SwitchGroup(); P.Place(); RoundTrip();
    P.SwitchGroup(); P.Place(); RoundTrip();
    P.Join(); RoundTrip(); // The ferry remains called after a new composition.
    auto Damaged = P.Encode();
    Damaged[4] = 0;
    assert(!Puzzle::Decode(Damaged, P));
    Damaged = P.Encode();
    Damaged[9] = 1;
    assert(!Puzzle::Decode(Damaged, P));
}

int main()
{
    CheckRestoredLantern();
    for (bool OtherPair : {false, true})
        for (bool OtherSplitSide : {false, true})
            for (bool PlaceOneFirst : {false, true})
                ExerciseSequence(OtherPair, OtherSplitSide, PlaceOneFirst);
}
