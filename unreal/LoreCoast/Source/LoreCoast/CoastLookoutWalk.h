#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// One promenade coordinate frame in centimeters. Along follows the road; Seaward
// points from its centerline through the accessible quay to the timber rail.
struct FCoastLookoutWalk
{
    struct FPlace { double Along=0., Seaward=0.; };
    using FRecord=std::array<uint8_t,15>;
    enum class EView : uint8_t { None, HarborLight, CabinBoat };
    static constexpr double Pi=3.141592653589793, MetresPerSecond=1.65;
    FPlace Door,Feet;
    double Yaw=90.,Pitch=-1.;
    uint8_t Observed=0;

    explicit FCoastLookoutWalk(double ParkOffset=0.,double Lane=0.)
    {
        Door={std::clamp(ParkOffset,-475.,475.),143.-std::clamp(Lane,-307.,307.)};
        Feet=Door;
    }
    bool AtCab() const { return Distance(Feet,Door)<92.; }
    bool AtRail() const { return Feet.Seaward>=778. && std::abs(Feet.Along)<=361.; }
    static double Distance(FPlace A,FPlace B) { return std::hypot(A.Along-B.Along,A.Seaward-B.Seaward); }
    static double Difference(double Target,double Actual) { return std::remainder(Target-Actual,360.); }
    static double Heading(FPlace From,FPlace To) { return std::atan2(To.Seaward-From.Seaward,To.Along-From.Along)*180./Pi; }
    void Look(double Across,double Up)
    {
        if (!std::isfinite(Across) || !std::isfinite(Up)) return;
        Yaw=std::remainder(Yaw+Across,360.); Pitch=std::clamp(Pitch+Up,-43.,39.);
    }
    bool Allowed(FPlace P) const
    {
        const bool Doorway=std::abs(P.Along-Door.Along)<=66. && P.Seaward>=Door.Seaward-12. && P.Seaward<=520.;
        const bool Footway=std::abs(P.Along)<=520. && P.Seaward>=462. && P.Seaward<=756.;
        const bool Deck=std::abs(P.Along)<=363. && P.Seaward>=636. && P.Seaward<=840.;
        if (!(Doorway || Footway || Deck)) return false;
        for (double B:{-150.,160.}) if (std::abs(P.Along-B)<110. && std::abs(P.Seaward-720.)<44.) return false;
        return true;
    }
    void Step(double Dt,double Forward,double Right)
    {
        if (!(Dt>0.) || !std::isfinite(Dt) || !std::isfinite(Forward) || !std::isfinite(Right)) return;
        const double Mag=std::max(1.,std::hypot(Forward,Right)), A=Yaw*Pi/180.;
        // Right-hand strafe turns away from the seaward axis.
        const double VX=(std::cos(A)*Forward+std::sin(A)*Right)*100.*MetresPerSecond/Mag;
        const double VY=(std::sin(A)*Forward-std::cos(A)*Right)*100.*MetresPerSecond/Mag;
        for (double Left=std::min(.25,Dt);Left>1e-6;)
        {
            const double H=std::min(1./60.,Left);Left-=H;
            FPlace Across{Feet.Along+VX*H,Feet.Seaward}; if (Allowed(Across)) Feet=Across;
            FPlace Deeper{Feet.Along,Feet.Seaward+VY*H}; if (Allowed(Deeper)) Feet=Deeper;
        }
    }
    EView InView(FPlace Light,FPlace Boat) const
    {
        if (!AtRail() || Pitch>14. || Pitch< -21.) return EView::None;
        if (std::abs(Difference(Heading(Feet,Light),Yaw))<=11.) return EView::HarborLight;
        if (std::abs(Difference(Heading(Feet,Boat),Yaw))<=11.) return EView::CabinBoat;
        return EView::None;
    }
    bool Notice(EView V)
    {
        if (V==EView::None) return false;
        Observed|=V==EView::HarborLight ? 1 : 2;
        return true;
    }
    FRecord Encode() const
    {
        FRecord R{{'L','K',1,Observed}};
        auto Put=[&](unsigned Index,double Value)
        {
            auto N=uint16_t(std::lround(Value)+8192);R[Index]=uint8_t(N);R[Index+1]=uint8_t(N>>8);
        };
        Put(4,Door.Along);Put(6,Door.Seaward);Put(8,Feet.Along);Put(10,Feet.Seaward);Put(12,Yaw);R[14]=uint8_t(std::lround(Pitch)+90);
        return R;
    }
    bool Restore(const FRecord& R)
    {
        if (R[0]!='L' || R[1]!='K' || R[2]!=1 || R[3]>3) return false;
        auto Get=[&](unsigned I){return double(R[I]+256*R[I+1]-8192);};
        if (Distance({Get(4),Get(6)},Door)>2.) return false;
        FPlace Restored{Get(8),Get(10)};const double Y=Get(12),P=int(R[14])-90;
        if (!Allowed(Restored) || std::abs(Y)>180. || P< -43. || P>39.) return false;
        Feet=Restored;Yaw=Y;Pitch=P;Observed=R[3];return true;
    }
};
