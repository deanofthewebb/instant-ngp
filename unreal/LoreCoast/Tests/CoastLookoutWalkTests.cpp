#include "../Source/LoreCoast/CoastLookoutWalk.h"
#include <cassert>

int main()
{
    using Walk=FCoastLookoutWalk;
    for (double Park:{-470.,0.,470.}) for (double Lane:{-307.,0.,307.})
    {
        Walk W(Park,Lane);assert(W.AtCab() && W.Allowed(W.Feet));
        for(int I=0;I<900 && W.Feet.Seaward<610.;++I) W.Step(1./60.,1.,0.);
        assert(W.Feet.Seaward>=610.);
        for(int I=0;I<900 && std::abs(W.Feet.Along)>2.;++I) W.Step(1./60.,0.,W.Feet.Along>0.?-1.:1.);
        for(int I=0;I<200;++I) W.Step(1./60.,1.,0.);
        assert(W.AtRail() && W.Feet.Seaward<=840. && !W.AtCab());
        Walk::FPlace Light{-1200,2410},Boat{180,2340};
        W.Look(W.Difference(W.Heading(W.Feet,Light),W.Yaw),0.);
        assert(W.InView(Light,Boat)==Walk::EView::HarborLight && W.Notice(W.InView(Light,Boat)));
        W.Look(W.Difference(W.Heading(W.Feet,Boat),W.Yaw),0.);
        assert(W.InView(Light,Boat)==Walk::EView::CabinBoat && W.Notice(W.InView(Light,Boat)));
        const auto Record=W.Encode();Walk Resume(Park,Lane);assert(Resume.Restore(Record) && Resume.Observed==3 && Resume.AtRail());
        auto Bad=Record;Bad[10]=0;Bad[11]=0;assert(!Resume.Restore(Bad));
        Walk Other(Park+10.,Lane+10.);assert(!Other.Restore(Record));
        W.Look(90.-W.Yaw,0.);
        for(int I=0;I<200 && W.Feet.Seaward>611.;++I) W.Step(1./60.,-1.,0.);
        for(int I=0;I<900 && std::abs(W.Feet.Along-W.Door.Along)>3.;++I) W.Step(1./60.,0.,W.Feet.Along<W.Door.Along?1.:-1.);
        for(int I=0;I<900 && !W.AtCab();++I) W.Step(1./60.,-1.,0.);
        assert(W.AtCab() && W.Allowed(W.Feet));
    }
    Walk W;W.Feet={-150.,665.};for(int I=0;I<200;++I) W.Step(.11,1.,0.);assert(W.Feet.Seaward<677.);
}
