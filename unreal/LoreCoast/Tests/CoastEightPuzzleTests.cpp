#include "../Source/LoreCoast/CoastEightPuzzle.h"
#include <cassert>
#include <limits>

int main()
{
    using Puzzle=FCoastEightPuzzle;
    using A=Puzzle::EAction;
    Puzzle p;
    for (int i=0;i<8;++i) assert(Puzzle::CrewForCell(i,true)==i/4 && Puzzle::CrewForCell(i,false)==8);
    assert(Puzzle::CrewForCell(-1,true)==-1 && Puzzle::CrewForCell(8,true)==-1);
    assert(!p.Use(A::PortOut) && p.Use(A::Regroup));
    assert(p.Use(A::PortFour) && !p.Use(A::StarboardOut));
    assert(p.Use(A::StarboardFour));
    auto observe=[&]{for(int s=0;s<2;++s) {double d=Puzzle::DepthCm[p.Stop[s]]; p.Observe(s,d,Puzzle::HemBottom(d),true);}};
    for (int i=0;i<4;++i) assert(p.Use(A::PortOut));
    for (int i=0;i<3;++i) assert(p.Use(A::StarboardOut));
    observe();assert(!p.Can(A::Keep)); // the lowered valance hides the harbor.
    assert(p.Use(A::PortIn) && p.Use(A::PortIn));
    observe();p.Observe(1,57.,Puzzle::HemBottom(57.),false);assert(!p.Can(A::Keep));
    p.Observe(1,std::numeric_limits<double>::quiet_NaN(),160.,true);assert(!p.Can(A::Keep));
    observe();assert(p.Use(A::Keep) && p.HasKeepsake() && !p.Can(A::PortOut));
    auto saved=p.Encode();Puzzle copy;assert(Puzzle::Decode(saved,copy));assert(copy.Encode()==saved);
    assert(copy.Use(A::Regroup) && !copy.Split && copy.Stop==copy.Kept && copy.Kept[0]==2 && copy.Kept[1]==3);
    assert(copy.Use(A::Regroup) && copy.Stop[0]==0 && copy.Stop[1]==0);
    saved[7]=5;assert(!Puzzle::Decode(saved,copy));
    saved=p.Encode();saved[4]=0;assert(!Puzzle::Decode(saved,copy));
}
