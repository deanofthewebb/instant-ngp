#include "../Source/LoreCoast/CoastSevenPuzzle.h"
#include <cassert>
#include <limits>

int main()
{
    using P = FCoastSevenPuzzle;
    using A = P::EAction;
    for (int First=0; First<2; ++First)
    {
        P S;
        for (unsigned Flags : {0u,1u,2u}) assert(!S.Use(A::Begin,Flags));
        assert(S.Use(A::Begin,3) && !S.Use(A::TowardLamp,3) && !S.Use(A::HoldRail,3));
        unsigned Counts[8]{};
        for (int Id=0; Id<7; ++Id)
        {
            assert(P::GroupForCell(Id,false)==7);
            ++Counts[P::GroupForCell(Id,true)];
        }
        assert(Counts[5]==5 && Counts[2]==2 && !P::GroupForCell(7,true));
        assert(S.Use(A::Regroup,3));
        const auto One = First ? A::BraceFeet : A::HoldRail;
        const auto Other = First ? A::HoldRail : A::BraceFeet;
        assert(S.Use(One,3) && !S.Ready() && S.Use(One,3) && !S.Ready());
        assert(S.Use(Other,3) && !S.Use(A::TowardScreen,3) && S.Use(One,3) && S.Ready());
        assert(!S.Observe(0) && !S.Observe(std::numeric_limits<double>::quiet_NaN()));
        assert(!S.Observe(P::ShadowWidth(1)) && !S.Use(A::KeepOutline,3));
        assert(S.Observe(P::ShadowWidth(2)) && !S.Observe(P::ShadowWidth(2)));
        for (int I=1; I>=0; --I)
        {
            assert(S.Use(A::TowardLamp,3) && S.Stop==I);
            assert(!S.AtStop() && S.Observe(P::ShadowWidth(I)));
        }
        assert(!S.Use(A::TowardLamp,3));
        for (int I=1; I<5; ++I)
        {
            assert(S.Use(A::TowardScreen,3));
            assert(S.Observe(P::ShadowWidth(I))==(I>2));
            assert(P::ShadowWidth(I)<P::ShadowWidth(I-1));
            // Independently intersect rays from the lamp through both authored bow tips
            // with the front surface of the cloth. Their midpoint stays on the same line.
            const double T=(P::ClothFrontY-P::LampY)/(P::FerryY(I)-P::LampY);
            const double L=-23.*P::FerryScale*T,R=23.*P::FerryScale*T;
            assert(std::abs((R-L)-P::ShadowWidth(I))<1.e-10);
            assert(std::abs(P::LampZ+((P::FerryZ(I)+10.1*P::FerryScale)-P::LampZ)*T-154.)<1.e-10);
        }
        assert(!S.Use(A::TowardScreen,3) && S.Use(A::KeepOutline,3) && S.Favorite==4);
        assert(S.Use(A::TowardLamp,3) && !S.Use(A::KeepOutline,3));
        assert(!S.Observe(P::ShadowWidth(3)) && S.Use(A::KeepOutline,3) && S.Favorite==3);
        assert(S.Use(A::TowardScreen,3) && S.Can(A::Recall,3) && S.Use(A::Recall,3));
        assert(S.Stop==3 && !S.AtStop() && !S.Observe(P::ShadowWidth(3)) && S.AtStop());
        assert(S.Use(A::BraceFeet,3) && !S.Ready() && !S.Use(A::TowardLamp,3));
        assert(S.Use(A::Back,3) && !S.Active && S.Seen==31);
        P Restored; assert(P::Decode(S.Encode(),Restored) && Restored.Encode()==S.Encode());
        assert(Restored.Use(A::Begin,3) && Restored.Use(A::Regroup,3));
        assert(!Restored.Split && !Restored.Seen && Restored.Stop==2 && Restored.Favorite==3);
        for (int Field : {2,3,4,5,6,7})
        {
            auto Bad=Restored.Encode();Bad[Field]=255;
            const auto Was=Restored.Encode();assert(!P::Decode(Bad,Restored) && Was==Restored.Encode());
        }
        auto Bad=Restored.Encode();Bad[3]|=4;assert(!P::Decode(Bad,Restored));
    }
}
