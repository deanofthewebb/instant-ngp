#include "../Source/LoreCoast/CoastShadowPuzzle.h"
#include <cassert>

int main()
{
    using S=FCoastShadowPuzzle;
    for (int first : {0,1,2})
    {
        S p;
        assert(!p.ReachRing() && !p.LiftFold() && !p.LightBeacon(0) && !p.ReadPort());
        p.TurnDial(-1);
        assert(!p.ReadPort());
        p.TurnDial(-1);
        assert(p.ReadPort() && !p.ReadPort());
        assert(p.Regroup());
        assert(p.GroupForCell(0)==0 && p.GroupForCell(1)==0 && p.GroupForCell(2)==1);
        assert(!p.ReachRing() && p.ToggleCatch(1) && p.ToggleCatch(1) && !p.OneOnCatch);
        assert(p.ToggleCatch(2) && p.Regroup() && !p.TwoOnCatch);
        if (!first) assert(p.ReachRing());
        else
        {
            assert(p.Regroup() && p.ToggleCatch(first));
            S restored;
            assert(S::Decode(p.Encode(),restored) && restored.Encode()==p.Encode());
            p=restored;
            assert(p.ToggleCatch(3-first) && p.TwoOnCatch && p.OneOnCatch);
        }
        assert(p.Stage==S::EStage::Beam && !p.Regroup() && p.LiftFold() && !p.LiftFold());
        assert(p.LightBeacon(1) && !p.LightBeacon(1) && !p.LightBeacon(2) && p.LightBeacon(0));
        p.QuietCamera=true;
        S restored;
        assert(S::Decode(p.Encode(),restored) && restored.Encode()==p.Encode());
        auto damaged=p.Encode(); damaged[3]=1;
        assert(!S::Decode(damaged,restored) && restored.Encode()==p.Encode());
    }
}
