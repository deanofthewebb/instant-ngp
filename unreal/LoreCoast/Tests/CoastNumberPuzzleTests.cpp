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

void ExerciseSequence(bool PlaceOneFirst)
{
    Puzzle State;
    assert(!State.Split() && !State.Reach() && !State.SwitchGroup() && !State.Place());
    for (int Id = 0; Id < Puzzle::UnitCount; ++Id)
        assert(State.GetCell(Id).Z == Puzzle::CellSize / 2.0f);

    Change(State, &Puzzle::Join);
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
    Change(State, &Puzzle::Split);
    assert(!State.bDoublePlaced && !State.bSinglePlaced && !State.bFerryCalled);

    if (PlaceOneFirst) Change(State, &Puzzle::SwitchGroup);
    Change(State, &Puzzle::Place);
    assert(!State.Place() && !State.bFerryCalled);
    assert(State.bSinglePlaced == PlaceOneFirst && State.bDoublePlaced != PlaceOneFirst);
    for (int Id = 0; Id < Puzzle::UnitCount; ++Id)
    {
        const auto Pose = State.GetCell(Id);
        const bool OnPad = Id < 2 ? State.bDoublePlaced : State.bSinglePlaced;
        const float Floor = OnPad ? Puzzle::ContactHeight : 0.0f;
        const float ExpectedHeight = (Id == 1 ? 1.5f : 0.5f) * Puzzle::CellSize + Floor;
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
    assert(!State.Place());
    for (auto Action : {&Puzzle::Join, &Puzzle::Split})
    {
        Puzzle Alt = State;
        Change(Alt, Action);
        assert(Alt.bFerryCalled && Alt.bLanternReached && !Alt.bDoublePlaced && !Alt.bSinglePlaced);
    }
}

int main()
{
    ExerciseSequence(false);
    ExerciseSequence(true);
}
