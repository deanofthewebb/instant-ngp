// Standalone test of the state and sampled paths used by the Unreal actor.
#include "../Source/LoreCoast/CoastNumberPuzzle.h"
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

void VerifyTransition(const Puzzle& Before, const Puzzle& After)
{
    for (int Frame = 0; Frame <= 1000; ++Frame)
    {
        const float Progress = static_cast<float>(Frame) / 1000.0f;
        std::array<Cell, Puzzle::UnitCount> Cells;
        for (int Id = 0; Id < Puzzle::UnitCount; ++Id)
        {
            Cells[Id] = After.MovingCell(Before, Id, Progress);
            assert(Cells[Id].Z >= Puzzle::CellSize / 2.0f);
            // The full sweep of the handle, its housing and lit globe, the
            // overhead return, and the post from the actual encounter actor.
            assert(ClearsBox(Cells[Id], {88,-88,228}, {20,6,18}));
            assert(ClearsBox(Cells[Id], {102,-88,250}, {14,14,15}));
            assert(ClearsBox(Cells[Id], {102,-4,260}, {4,88,4}));
            assert(ClearsBox(Cells[Id], {210,80,132}, {4.5f,4.5f,132}));
            // Also check the raised stations, including travel after placement.
            assert(ClearsBox(Cells[Id], {-160,92,3}, {67,61,3}));
            assert(ClearsBox(Cells[Id], {160,92,3}, {74,69,3}));
            if (Frame == 0) assert(SamePosition(Cells[Id], Before.GetCell(Id)));
            if (Frame == 1000) assert(SamePosition(Cells[Id], After.GetCell(Id)));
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
    assert(State.GetCell(Loose).X == (LooseOnLeft ? Puzzle::ContactX : -Puzzle::ContactX));
    assert(State.GetCell(Partner).Z == 1.5f * Puzzle::CellSize);

    if (PlaceOneFirst) Change(State, &Puzzle::SwitchGroup);
    Change(State, &Puzzle::Place);
    assert(!State.Place() && !State.bFerryCalled);
    assert(State.bSinglePlaced == PlaceOneFirst && State.bDoublePlaced != PlaceOneFirst);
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
    assert(State.GetCell(Loose).X == Puzzle::ContactX && State.GetCell(Partner).X == -Puzzle::ContactX);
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

int main()
{
    for (bool OtherPair : {false, true})
        for (bool OtherSplitSide : {false, true})
            for (bool PlaceOneFirst : {false, true})
                ExerciseSequence(OtherPair, OtherSplitSide, PlaceOneFirst);
}
