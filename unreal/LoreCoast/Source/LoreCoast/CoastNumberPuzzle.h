#pragma once

struct FCoastCellPosition
{
    float X;
    float Y;
    float Z;
};

// Stable unit IDs 0, 1 and 2 occupy the stack in that order. Ungrouped IDs
// keep their own staging footprints. Model space is in Unreal centimeters.
struct FCoastNumberPuzzle
{
    static constexpr int UnitCount = 3;
    static constexpr float CellSize = 80.0f;
    static constexpr float ContactHeight = 6.0f;
    static constexpr float ContactX = 160.0f;
    static constexpr float ContactY = 92.0f;
    static constexpr float StagingY = -65.0f;

    int StackHeight = 1;
    bool bLanternReached = false;
    bool bFerryCalled = false;
    bool bSingleActive = false;
    bool bDoublePlaced = false;
    bool bSinglePlaced = false;

    bool Join() { return ChangeHeight(1); }
    bool Split() { return ChangeHeight(-1); }
    bool CanReach() const { return StackHeight == UnitCount && !bLanternReached; }
    bool CanSwitchGroup() const { return StackHeight == 2; }
    bool CanPlace() const
    {
        return StackHeight == 2 && bLanternReached && !(bSingleActive ? bSinglePlaced : bDoublePlaced);
    }

    bool Reach()
    {
        if (!CanReach()) return false;
        bLanternReached = true;
        return true;
    }

    bool SwitchGroup()
    {
        if (!CanSwitchGroup()) return false;
        bSingleActive = !bSingleActive;
        return true;
    }

    bool Place()
    {
        if (!CanPlace()) return false;
        (bSingleActive ? bSinglePlaced : bDoublePlaced) = true;
        bFerryCalled = bFerryCalled || (bDoublePlaced && bSinglePlaced);
        return true;
    }

    FCoastCellPosition GetCell(int Id) const
    {
        const auto Staged = StagedCell(StackHeight, Id);
        const bool InStack = Id < StackHeight;
        if (!(InStack ? bDoublePlaced : bSinglePlaced)) return Staged;
        return {InStack ? -ContactX : ContactX, ContactY, Staged.Z + ContactHeight};
    }

    FCoastCellPosition MovingCell(const FCoastNumberPuzzle& Before, int Id, float Progress) const
    {
        if (Before.StackHeight == StackHeight)
        {
            if (Before.GetCell(Id).Y == GetCell(Id).Y) return GetCell(Id);
            return ToContact(StagedCell(StackHeight, Id), GetCell(Id), Progress);
        }

        // Recover both independently placed groups to their clear assembly
        // marks before a new composition. Their paths occupy separate lanes.
        if (Before.bDoublePlaced || Before.bSinglePlaced)
        {
            if (Progress < 0.5f)
            {
                return ToContact(StagedCell(Before.StackHeight, Id), Before.GetCell(Id), 1.0f - 2.0f * Progress);
            }
            Progress = 2.0f * Progress - 1.0f;
        }

        const int Higher = Before.StackHeight > StackHeight ? Before.StackHeight : StackHeight;
        if (Id != Higher - 1) return StagedCell(StackHeight, Id);
        const auto Loose = StagedCell(Higher - 1, Id);
        const auto Joined = StagedCell(Higher, Id);
        const float JoinProgress = StackHeight == Higher ? Progress : 1.0f - Progress;
        // Raise clear of the receiving stack, then move over it. Splitting
        // traverses precisely the reverse path, keeping all cells distinct.
        const float Lift = Ease(JoinProgress / 0.48f);
        const float Slide = Ease((JoinProgress - 0.48f) / 0.52f);
        return {Loose.X + (Joined.X - Loose.X) * Slide, StagingY, Loose.Z + (Joined.Z - Loose.Z) * Lift};
    }

private:
    bool ChangeHeight(int Direction)
    {
        const int NewHeight = StackHeight + Direction;
        if (NewHeight < 1 || NewHeight > UnitCount) return false;
        StackHeight = NewHeight;
        bSingleActive = false;
        bDoublePlaced = false;
        bSinglePlaced = false;
        return true;
    }

    static FCoastCellPosition StagedCell(int Height, int Id)
    {
        if (Id < Height) return {0.0f, StagingY, CellSize * (0.5f + Id)};
        return {Id == 1 ? -ContactX : ContactX, StagingY, CellSize * 0.5f};
    }

    static float Ease(float T)
    {
        if (T <= 0.0f) return 0.0f;
        if (T >= 1.0f) return 1.0f;
        return T * T * (3.0f - 2.0f * T);
    }

    static FCoastCellPosition ToContact(FCoastCellPosition Staged, FCoastCellPosition Docked, float T)
    {
        const float Lift = Ease(T / 0.12f);
        const float Slide = Ease((T - 0.12f) / 0.88f);
        return {Staged.X + (Docked.X - Staged.X) * Slide, Staged.Y + (Docked.Y - Staged.Y) * Slide,
                Staged.Z + (Docked.Z - Staged.Z) * Lift};
    }
};
