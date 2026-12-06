// Standalone C++ test; also runs on a Mac without the Unreal Editor installed.
#include "../Source/LoreCoast/CoastNumberPuzzle.h"
#include <cassert>

int main()
{
    FCoastNumberPuzzle coast;
    assert(!coast.Split() && coast.StackHeight == 1);
    assert(coast.Join() && coast.StackHeight == 2);
    assert(coast.Split() && coast.StackHeight == 1);
    assert(!coast.bLanternReached && !coast.bFerryCalled);

    assert(coast.Join() && coast.Join() && coast.StackHeight == 3);
    assert(coast.bLanternReached && !coast.bFerryCalled);
    assert(!coast.Join() && coast.StackHeight == 3);
    assert(coast.Split() && coast.StackHeight == 2 && coast.bFerryCalled);
    assert(coast.Split() && coast.StackHeight == 1);
    assert(coast.bLanternReached && coast.bFerryCalled);
    assert(!coast.Split());

    // Every grouping of these three units can be unwound after completion.
    for (int height = 1; height <= FCoastNumberPuzzle::UnitCount; ++height)
    {
        assert(coast.StackHeight == height);
        if (height < FCoastNumberPuzzle::UnitCount)
        {
            assert(coast.Join());
        }
    }
}
