#pragma once

// Three unit blocks stay in play. StackHeight is the number currently joined
// into the main character. The other units remain on the pier as Ones.
struct FCoastNumberPuzzle
{
    static constexpr int UnitCount = 3;

    int StackHeight = 1;
    bool bLanternReached = false;
    bool bFerryCalled = false;

    bool Join()
    {
        if (StackHeight == UnitCount)
        {
            return false;
        }

        ++StackHeight;
        bLanternReached = bLanternReached || StackHeight == UnitCount;
        return true;
    }

    bool Split()
    {
        if (StackHeight == 1)
        {
            return false;
        }

        --StackHeight;
        if (bLanternReached && StackHeight == 2)
        {
            bFerryCalled = true;
        }
        return true;
    }
};
