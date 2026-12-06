#pragma once

#include "CoastCrewPuzzle.h"
#include <cmath>

namespace CoastFerryBench
{
constexpr double CellWidth = 19.;
constexpr double PartyGap = 3.2;
constexpr double SeatHeight = 15.;
constexpr double Surface = SeatHeight - CellWidth * .5;

struct FSeat
{
    double X, Y;
    int Place, Run;
};

inline FSeat ForId(const FCoastCrewPuzzle& Crew, int Id)
{
    const auto Groups = Crew.SeatGroups();
    const auto Ids = Crew.SeatIds();
    const int Gaps = Groups[2] ? 2 : 1;
    double X = (4. * CellWidth + Gaps * PartyGap) * .5;
    int Place = 0;
    for (int Run = 0; Run < 3 && Groups[Run]; ++Run)
    {
        const int Count = FCoastCrewPuzzle::Count(Groups[Run]);
        for (int Rank = 0; Rank < Count; ++Rank, ++Place)
        {
            // A shallow swept bench. Neighbours share an X face even on the curve.
            if (Ids[Place] == Id) return {X, 2. + .0015 * X * X, Place, Run};
            X -= CellWidth;
        }
        X -= PartyGap;
    }
    return {};
}
}

namespace CoastFerryBench
{
struct FPivot { double X, Y, Z; };

inline FPivot PivotPoint(double T, FPivot From, FPivot To, FPivot StartOffset, FPivot EndOffset)
{
    constexpr double Pi = 3.14159265358979323846;
    const double Angle = Pi * .5 * T;
    // Clear the waiting stack in depth first. Finish crossing before coming
    // down onto the deck so the second passenger cannot clip the first.
    double Slide = (T - .14) / .57;
    Slide = Slide < 0. ? 0. : Slide > 1. ? 1. : Slide;
    Slide = Slide * Slide * (3. - 2. * Slide);
    const double Arch = std::sin(Pi*T);
    return {From.X+(To.X-From.X)*Slide+EndOffset.X*std::sin(Angle),
        From.Y+(To.Y-From.Y)*T+StartOffset.Y+(EndOffset.Y-StartOffset.Y)*T+36.*Arch,
        From.Z+(To.Z-From.Z)*T+StartOffset.Z*std::cos(Angle)+15.*Arch};
}
}
