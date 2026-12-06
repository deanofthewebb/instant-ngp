#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// Distances are centimeters. Road construction, chart and moving camera sample
// this same centerline. Lateral travel stays within the two physical curbs.
struct FCoastCabRoute
{
    enum class ERoad : uint8_t { Unchosen, Harbor, Market };
    enum class EStop : uint8_t { Driving, Lookout, MapRoom };
    static constexpr double Fork = 3000., Merge = 12100., Lookout = 14050., End = 17500.;
    static constexpr double HalfWidth = 415., LaneLimit = HalfWidth - 108.;
    using FRecord = std::array<uint8_t, 10>;

    ERoad Road = ERoad::Unchosen;
    EStop Stop = EStop::Driving;
    bool VisitedLookout = false;
    double X = 0., Lane = 0., Speed = 0., Steering = 0.;

    static double Center(double At, ERoad Branch)
    {
        const double T = std::clamp(At / End, 0., 1.);
        const double Common = 260.*std::sin(T*6.2831853) - 180.*std::sin(T*12.5663706);
        if (At <= Fork || At >= Merge || Branch == ERoad::Unchosen) return Common;
        const double S = (At-Fork)/(Merge-Fork), Arc = std::sin(S*3.14159265);
        return Common + (Branch == ERoad::Harbor ? -2180. : 1540.)*Arc*Arc;
    }

    static double Slope(double At, ERoad Branch)
    {
        return (Center(At+2., Branch)-Center(At-2., Branch))*.25;
    }

    static double Height(double At, ERoad Branch)
    {
        if (At <= Fork || At >= Merge || Branch != ERoad::Harbor) return 0.;
        const double A = std::sin((At-Fork)/(Merge-Fork)*3.14159265);
        return 165.*A*A;
    }

    bool NearFork() const { return Road == ERoad::Unchosen && X >= Fork-1075.; }
    bool Choose(ERoad Choice)
    {
        if (!NearFork() || Choice == ERoad::Unchosen || Stop != EStop::Driving) return false;
        Road = Choice;
        return true;
    }

    void Drive(double Dt, double Gas, double Brake, double Steer)
    {
        if (Stop != EStop::Driving || !std::isfinite(Dt) || Dt <= 0.) return;
        // Fixed-size integration steps keep a hitch from jumping the fork.
        double Remaining = std::min(Dt, .25);
        while (Remaining > .000001)
        {
            const double Step = std::min(Remaining, 1./60.); Remaining -= Step;
            Gas = std::clamp(Gas,0.,1.); Brake = std::clamp(Brake,0.,1.);
            Steer = std::clamp(Steer,-1.,1.);
            const double Target = Steer*.41;
            Steering += (Target-Steering)*(1.-std::exp(-5.2*Step));
            Speed = std::clamp(Speed+(Gas*315.-Brake*700.-(Gas>0. ? .10*Speed : 95.))*Step,0.,790.);
            const double SlopeHere = Slope(X,Road);
            X += Speed*std::cos(Steering)*Step/std::sqrt(1.+SlopeHere*SlopeHere);
            Lane += Speed*std::sin(Steering)*Step;
            if (std::abs(Lane) > LaneLimit)
            {
                Lane = std::clamp(Lane,-LaneLimit,LaneLimit);
                if (Lane*Steering > 0.) Speed *= std::exp(-1.1*Step);
            }
            if (NearFork() && std::abs(Steer)>.38 && X >= Fork-480.)
                Choose(Steer<0. ? ERoad::Harbor : ERoad::Market);
            if (Road==ERoad::Unchosen && X>=Fork) { X=Fork; Speed=0.; }
            if (X>=End) { X=End; Speed=0.; }
        }
    }

    bool CanVisitLookout() const { return Stop==EStop::Driving && std::abs(X-Lookout)<=475. && Speed<=65.; }
    bool CanPark() const { return Stop==EStop::Driving && X>=End-300. && Speed<=65.; }
    bool Park()
    {
        if (CanVisitLookout()) { Stop=EStop::Lookout; VisitedLookout=true; }
        else if (CanPark()) Stop=EStop::MapRoom;
        else return false;
        Speed=0.; Steering=0.;
        return true;
    }

    FRecord Encode() const
    {
        const auto At=uint16_t(std::lround(X)), Across=uint16_t(std::lround(Lane+512.));
        return {{'C','B',1,uint8_t(Road),uint8_t(Stop),uint8_t(VisitedLookout),
                 uint8_t(At),uint8_t(At>>8),uint8_t(Across),uint8_t(Across>>8)}};
    }
    static bool Decode(const FRecord& R, FCoastCabRoute& Out)
    {
        if (R[0]!='C' || R[1]!='B' || R[2]!=1 || R[3]>2 || R[4]>2 || R[5]>1) return false;
        FCoastCabRoute P;
        P.Road=ERoad(R[3]); P.Stop=EStop(R[4]); P.VisitedLookout=R[5]!=0;
        P.X=R[6]+256*R[7]; P.Lane=R[8]+256*R[9]-512.;
        if (P.X>End || std::abs(P.Lane)>LaneLimit || (P.Road==ERoad::Unchosen && P.X>Fork) ||
            (P.Road!=ERoad::Unchosen && P.X<Fork-1076.) ||
            (P.VisitedLookout && P.X<Lookout-476.) ||
            (P.Stop==EStop::Lookout && (!P.VisitedLookout || std::abs(P.X-Lookout)>476.)) ||
            (P.Stop==EStop::MapRoom && P.X<End-301.)) return false;
        Out=P;
        return true;
    }
};
