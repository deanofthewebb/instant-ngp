#pragma once

#include <array>
#include <cmath>
#include <cstdint>

// A fixed lamp and cloth. The same broadside ferry slides on a sloping rail
// so the bow tips stay centered on the cloth as their separation changes.
struct FCoastSevenPuzzle
{
    enum class EAction { Begin, Regroup, HoldRail, BraceFeet, TowardLamp, TowardScreen, KeepOutline, Recall, Back };
    using FRecord = std::array<std::uint8_t, 8>;
    static constexpr int Stops = 5;
    static constexpr unsigned AllStops = (1u << Stops) - 1;
    static constexpr double LampY = -37., LampZ = 104., ClothFrontY = 123.45;
    static constexpr double FerryScale = .72, BowSpan = 46., BowHeight = 10.1;

    bool Active = false, Split = false, FiveHolding = false, TwoBracing = false;
    int Stop = 2, Favorite = -1;
    unsigned Seen = 0;

    static constexpr int GroupForCell(int Id, bool Apart)
    {
        return Id < 0 || Id >= 7 ? 0 : !Apart ? 7 : Id < 5 ? 5 : 2;
    }
    static constexpr double LampDistance(int Index) { return 42. + 19. * Index; }
    static constexpr double FerryY(int Index) { return LampY + LampDistance(Index); }
    static constexpr double FerryZ(int Index)
    {
        return LampZ + (154. - LampZ) * LampDistance(Index) / (ClothFrontY - LampY) - BowHeight * FerryScale;
    }
    static constexpr double ShadowWidth(int Index)
    {
        return BowSpan * FerryScale * (ClothFrontY - LampY) / LampDistance(Index);
    }
    bool Ready() const { return Split && FiveHolding && TwoBracing; }
    bool AtStop() const { return ObservedStop == Stop; }
    bool Can(EAction A, unsigned Beacons) const
    {
        if (A == EAction::Begin) return !Active && Beacons == 3;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        case EAction::HoldRail: case EAction::BraceFeet: return Split;
        case EAction::TowardLamp: return Ready() && Stop > 0;
        case EAction::TowardScreen: return Ready() && Stop + 1 < Stops;
        case EAction::Recall: return Ready() && Favorite >= 0 && Favorite != Stop;
        case EAction::KeepOutline: return Ready() && AtStop() && Seen == AllStops && Favorite != Stop;
        default: return false;
        }
    }
    bool Use(EAction A, unsigned Beacons)
    {
        if (!Can(A,Beacons)) return false;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        case EAction::Regroup:
            Split = !Split; FiveHolding = TwoBracing = false; Stop = 2; Seen = 0; break;
        case EAction::HoldRail: FiveHolding = !FiveHolding; break;
        case EAction::BraceFeet: TwoBracing = !TwoBracing; break;
        case EAction::TowardLamp: --Stop; break;
        case EAction::TowardScreen: ++Stop; break;
        case EAction::KeepOutline: Favorite = Stop; return true;
        case EAction::Recall: Stop = Favorite; break;
        case EAction::Back: Active = false; break;
        }
        ObservedStop = -1;
        return true;
    }
    // The native stage reads this width from the *projected mesh* after the
    // carriage reaches its detent. A button press alone cannot count a shadow.
    bool Observe(double MeasuredWidth)
    {
        if (!Active || !Ready() || !std::isfinite(MeasuredWidth) ||
            std::abs(MeasuredWidth - ShadowWidth(Stop)) > .65) return false;
        ObservedStop = Stop;
        const unsigned Mark = 1u << Stop;
        if (Seen & Mark) return false;
        Seen |= Mark;
        return true;
    }
    FRecord Encode() const
    {
        return {'S','R',1,std::uint8_t(Active | (Split<<1) | (FiveHolding<<2) | (TwoBracing<<3)),
            std::uint8_t(Stop),std::uint8_t(Seen),std::uint8_t(Favorite+1),0};
    }
    static bool Decode(const FRecord& Bytes,FCoastSevenPuzzle& Out)
    {
        if (Bytes[0]!='S' || Bytes[1]!='R' || Bytes[2]!=1 || Bytes[3]>15 ||
            Bytes[4]>=Stops || Bytes[5]>AllStops || Bytes[6]>Stops || Bytes[7]!=0) return false;
        FCoastSevenPuzzle Read;
        Read.Active = (Bytes[3]&1)!=0; Read.Split = (Bytes[3]&2)!=0;
        Read.FiveHolding = (Bytes[3]&4)!=0; Read.TwoBracing = (Bytes[3]&8)!=0;
        Read.Stop = Bytes[4]; Read.Seen = Bytes[5]; Read.Favorite = int(Bytes[6])-1;
        if (!Read.Split && (Read.FiveHolding || Read.TwoBracing || Read.Stop!=2 || Read.Seen)) return false;
        Out = Read;
        return true;
    }

private:
    int ObservedStop = -1;
};
