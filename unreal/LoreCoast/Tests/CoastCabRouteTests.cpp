#include "../Source/LoreCoast/CoastCabRoute.h"
#include <cassert>

using Route=FCoastCabRoute;
using Road=Route::ERoad;
void Move(Route& R, double Distance, double Steer=0.)
{
    for (int I=0; I<9000 && R.X<Distance; ++I) R.Drive(1./60.,1.,0.,Steer);
}
int main()
{
    for (auto Branch : {Road::Harbor,Road::Market})
    {
        Route R; assert(!R.Choose(Branch)); assert(!R.Park());
        Move(R,Route::Fork);
        assert(R.NearFork() && R.Speed==0. && R.X==Route::Fork);
        for (int I=0; I<90; ++I) R.Drive(1./60.,1.,0., Branch==Road::Harbor ? -1. : 1.);
        assert(R.Road==Branch && !R.Choose(Branch)); assert(std::abs(R.Lane)>1.);
        Move(R,7100.);
        assert(Road::Harbor==Branch ? Route::Center(R.X,Branch)<-1200. : Route::Center(R.X,Branch)>800.);
        auto Mid=R.Encode(); Route Restored; assert(Route::Decode(Mid,Restored) && Restored.Speed==0.);
        Move(Restored,Route::Lookout-260.); assert(!Restored.CanVisitLookout());
        while (Restored.Speed>0.) Restored.Drive(1./60.,0.,1.,0.);
        assert(Restored.Park() && Restored.VisitedLookout);
        const auto At=Restored.X; Restored.Drive(.25,1.,0.,-1.); assert(Restored.X==At);
        assert(Route::Decode(Restored.Encode(),R) && R.Stop==Route::EStop::Lookout);
        R.Stop=Route::EStop::Driving; Move(R,Route::End);
        assert(R.Park() && R.Stop==Route::EStop::MapRoom);
        assert(Route::Decode(R.Encode(),Restored) && Restored.Stop==Route::EStop::MapRoom);
        auto Bad=R.Encode(); Bad[3]=0; assert(!Route::Decode(Bad,Restored));
    }
    Route Direct; Move(Direct,2000.); assert(Direct.Choose(Road::Market)); Move(Direct,Route::End);
    assert(Direct.Park() && !Direct.VisitedLookout);
    assert(std::abs(Route::Center(Route::Fork,Road::Harbor)-Route::Center(Route::Fork,Road::Market))<.01);
    assert(std::abs(Route::Slope(Route::Merge,Road::Harbor)-Route::Slope(Route::Merge,Road::Market))<.01);
}
