#pragma once

#include <array>
#include <cstdint>

struct FCoastCellPosition
{
    float X;
    float Y;
    float Z;
};

// Unit 0 starts in the center. Either outer One can join it first.
// The pier is seen facing +Y, so positive X is screen-left.
struct FCoastNumberPuzzle
{
    static constexpr int UnitCount = 3;
    static constexpr float CellSize = 80.0f;
    static constexpr float ContactHeight = 6.0f;
    static constexpr float ContactX = 160.0f;
    static constexpr float DoubleContactX = -130.0f;
    // Leave a sightline between the waiting One and Two's occupied square.
    static constexpr float RightStagingX = -240.0f;
    static constexpr float ContactY = 92.0f;
    static constexpr float SignalPostX = 228.0f;
    static constexpr float StagingY = -65.0f;

    int StackHeight = 1;
    bool bLanternReached = false;
    bool bFerryCalled = false;
    bool bSingleActive = false;
    bool bDoublePlaced = false;
    bool bSinglePlaced = false;
    int PartnerId = 1;
    int ScreenLeftId = 2;
    bool bSplitToLeft = true;

    using FRecord = std::array<std::uint8_t, 12>;

    FRecord Encode() const
    {
        return {'L', 'N', 1, static_cast<std::uint8_t>(StackHeight),
                static_cast<std::uint8_t>(PartnerId), static_cast<std::uint8_t>(ScreenLeftId),
                bLanternReached, bFerryCalled, bSingleActive, bDoublePlaced, bSinglePlaced, bSplitToLeft};
    }

    static bool Decode(const FRecord& R, FCoastNumberPuzzle& Out)
    {
        if (R[0] != 'L' || R[1] != 'N' || R[2] != 1 ||
            R[3] < 1 || R[3] > UnitCount || R[4] < 1 || R[4] > 2 || R[5] < 1 || R[5] > 2)
            return false;
        for (std::size_t I = 6; I < R.size(); ++I)
            if (R[I] > 1) return false;
        if ((!R[6] && (R[7] || R[9] || R[10])) ||
            (R[3] != 2 && (R[8] || R[9] || R[10])) || (R[9] && R[10] && !R[7]))
            return false;
        Out.StackHeight = R[3];
        Out.PartnerId = R[4];
        Out.ScreenLeftId = R[5];
        Out.bLanternReached = R[6];
        Out.bFerryCalled = R[7];
        Out.bSingleActive = R[8];
        Out.bDoublePlaced = R[9];
        Out.bSinglePlaced = R[10];
        Out.bSplitToLeft = R[11];
        return true;
    }

    // Centimetres in the exported Face 03 GLB, whose origin lies between the feet.
    static constexpr float OneBodyBase = 38.0f;

    bool IsLooseOne(int Id) const { return StackHeight == 1 || StackRank(Id) >= StackHeight; }
    int StackRank(int Id) const { return Id == 0 ? 0 : (Id == PartnerId ? 1 : 2); }
    bool CanChooseSide() const { return StackHeight == 1 || StackHeight == 3; }
    bool IsLeftChoice() const { return StackHeight == 1 ? PartnerId == ScreenLeftId : bSplitToLeft; }

    bool ChooseOtherSide()
    {
        if (!CanChooseSide()) return false;
        if (StackHeight == 1) PartnerId = 3 - PartnerId;
        else bSplitToLeft = !bSplitToLeft;
        return true;
    }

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
        const auto Staged = StagedCell(Id);
        const bool InStack = StackRank(Id) < StackHeight;
        if (!(InStack ? bDoublePlaced : bSinglePlaced)) return Staged;
        return {InStack ? DoubleContactX : ContactX, ContactY, Staged.Z + ContactHeight};
    }

    struct FVisualPose
    {
        FCoastCellPosition Cell;
        float OneWeight;
    };

    struct FStudyBlend
    {
        float Motion;
        float Weight;
        bool FromPrevious;
        int BodyHeight;

        int CellHeight(int Rank) const { return Rank < BodyHeight ? BodyHeight : 1; }
    };

    // Pack away the outgoing group's shoes, face and headwear while its cells
    // are stationary. Raise the new group only after the original unit path ends.
    FStudyBlend StudyBlend(const FCoastNumberPuzzle& Before, float Progress) const
    {
        if (StackHeight == Before.StackHeight) return {Progress, 1.f, false, StackHeight};
        constexpr float Settle = .16f;
        if (Progress < Settle) return {0.f, 1.f - Ease(Progress / Settle), true, Before.StackHeight};
        if (Progress > 1.f - Settle)
            return {1.f, Ease((Progress - 1.f + Settle) / Settle), false, StackHeight};
        // The smaller group keeps its colored cells while the loose red One travels.
        const int SmallerHeight = StackHeight < Before.StackHeight ? StackHeight : Before.StackHeight;
        return {(Progress - Settle) / (1.f - 2.f * Settle), 0.f, false, SmallerHeight};
    }

    struct FTransferCast
    {
        int TravelerId = -1;  // The selected outer One.
        int AnchorHeight = 0; // The individual(s) drawn at the base: One or Two.
        int JoinedHeight = 0; // The single joined character drawn at contact.
    };

    FTransferCast TransferCast(const FCoastNumberPuzzle& Before, const FStudyBlend& Blend,
                               float Progress, bool HasOpeningParts, bool HasTowerParts) const
    {
        if (Progress <= 0.f || Progress >= 1.f || StackHeight == Before.StackHeight) return {};
        const auto& Higher = StackHeight > Before.StackHeight ? *this : Before;
        const int Smaller = Higher.StackHeight - 1;
        if (!(Smaller == 1 ? HasOpeningParts : HasTowerParts)) return {};
        if (Blend.BodyHeight == Higher.StackHeight) return {-1, 0, Higher.StackHeight};
        const int Traveler = Smaller == 1 ? Higher.PartnerId : 3 - Higher.PartnerId;
        if (Smaller == 1)
        {
            // A reverse split may first withdraw a still-assembled Two from a pad.
            const auto Base = VisualPose(Before, 0, Blend.Motion).Cell;
            const auto Top = VisualPose(Before, Traveler, Blend.Motion).Cell;
            const float Lift = Top.Z - Base.Z;
            if (Top.X == Base.X && Top.Y == Base.Y && Lift > CellSize - .001f && Lift < CellSize + .001f)
                return {-1, 0, 2};
        }
        return {Traveler, Smaller, 0};
    }

    FVisualPose VisualPose(const FCoastNumberPuzzle& Before, int Id, float Progress) const
    {
        // Fold the authored face, limbs and numeral into their own persistent
        // cell while it is planted. Translate only after folding; reverse on split.
        constexpr float Fold = 0.28f;
        float T = Progress;
        float Weight = IsLooseOne(Id) ? 1.0f : 0.0f;
        if (StackHeight > Before.StackHeight)
        {
            if (Before.IsLooseOne(Id) != IsLooseOne(Id))
                Weight = 1.0f - Ease(Progress / Fold);
            T = Progress <= Fold ? 0.0f : (Progress - Fold) / (1.0f - Fold);
        }
        else if (StackHeight < Before.StackHeight)
        {
            if (Before.IsLooseOne(Id) != IsLooseOne(Id))
                Weight = Ease((Progress - (1.0f - Fold)) / Fold);
            T = Progress >= 1.0f - Fold ? 1.0f : Progress / (1.0f - Fold);
        }
        return {MovingCell(Before, Id, T), Weight};
    }

    FCoastCellPosition MovingCell(const FCoastNumberPuzzle& Before, int Id, float Progress) const
    {
        if (Before.StackHeight == StackHeight)
        {
            if (Before.GetCell(Id).Y == GetCell(Id).Y) return GetCell(Id);
            return ToContact(StagedCell(Id), GetCell(Id), Progress);
        }

        // Recover both independently placed groups to their clear assembly
        // marks before a new composition. Their paths occupy separate lanes.
        if (Before.bDoublePlaced || Before.bSinglePlaced)
        {
            if (Progress < 0.5f)
            {
                return ToContact(Before.StagedCell(Id), Before.GetCell(Id), 1.0f - 2.0f * Progress);
            }
            Progress = 2.0f * Progress - 1.0f;
        }

        const bool Joining = StackHeight > Before.StackHeight;
        const auto& Higher = Joining ? *this : Before;
        const auto& Lower = Joining ? Before : *this;
        if (Higher.StackRank(Id) != Higher.StackHeight - 1) return StagedCell(Id);
        const auto Loose = Lower.StagedCell(Id);
        const auto Joined = Higher.StagedCell(Id);
        const float T = Joining ? Progress : 1.0f - Progress;
        // Crossing from the positive-X side at the height of Three would cut
        // through the lever. Round the harbor side of it, then settle on top.
        if (Higher.StackHeight == 3 && Loose.X > 0.0f)
        {
            const float Bypass = Ease((T - 0.42f) / 0.15f) - Ease((T - 0.85f) / 0.15f);
            return {Loose.X * (1.0f - Ease((T - 0.57f) / 0.28f)), StagingY + 62.0f * Bypass,
                    Loose.Z + (Joined.Z - Loose.Z) * Ease(T / 0.42f)};
        }
        // Lift alongside the receiving stack, then slide over it. A split
        // reverses this path to the side selected by the player.
        return {Loose.X * (1.0f - Ease((T - 0.48f) / 0.52f)), StagingY,
                Loose.Z + (Joined.Z - Loose.Z) * Ease(T / 0.48f)};
    }

private:
    bool ChangeHeight(int Direction)
    {
        const int NewHeight = StackHeight + Direction;
        if (NewHeight < 1 || NewHeight > UnitCount) return false;
        if (NewHeight == 3) bSplitToLeft = ScreenLeftId != PartnerId;
        if (StackHeight == 3) ScreenLeftId = bSplitToLeft ? 3 - PartnerId : PartnerId;
        StackHeight = NewHeight;
        bSingleActive = false;
        bDoublePlaced = false;
        bSinglePlaced = false;
        return true;
    }

    FCoastCellPosition StagedCell(int Id) const
    {
        const int Rank = StackRank(Id);
        if (Rank < StackHeight) return {0.0f, StagingY, CellSize * (0.5f + Rank)};
        return {Id == ScreenLeftId ? ContactX : RightStagingX, StagingY, CellSize * 0.5f};
    }

    static float Ease(float T)
    {
        if (T <= 0.0f) return 0.0f;
        if (T >= 1.0f) return 1.0f;
        return T * T * (3.0f - 2.0f * T);
    }

    static FCoastCellPosition ToContact(FCoastCellPosition Staged, FCoastCellPosition Docked, float T)
    {
        if (Staged.Y == Docked.Y) return Staged;
        const float Z = Staged.Z + (Docked.Z - Staged.Z) * Ease(T / 0.12f);
        // Two first goes straight toward the harbor, then sideways onto its pad.
        if (Staged.X == 0.0f)
            return {Docked.X * Ease((T - 0.50f) * 2.0f),
                    Staged.Y + (Docked.Y - Staged.Y) * Ease(T * 2.0f), Z};
        if (Staged.X == Docked.X)
            return {Staged.X, Staged.Y + (Docked.Y - Staged.Y) * Ease(T), Z};
        // When One starts opposite the one-dot pad, travel in front of the
        // assembly footprints. Both groups can safely reverse to staging.
        constexpr float FrontLane = StagingY - CellSize - 12.0f;
        return {Staged.X + (Docked.X - Staged.X) * Ease((T - 0.20f) / 0.45f),
                Staged.Y + (FrontLane - Staged.Y) * Ease(T / 0.20f) +
                    (Docked.Y - FrontLane) * Ease((T - 0.65f) / 0.35f), Z};
    }
};
