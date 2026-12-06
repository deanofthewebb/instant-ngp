#pragma once

#include <array>
#include <cmath>
#include <cstdint>

// Eight becomes two four-cell squares. Each square operates one independent awning.
struct FCoastEightPuzzle
{
    enum class EAction { Regroup, PortFour, StarboardFour, PortOut, PortIn, StarboardOut, StarboardIn, Keep };
    using FRecord = std::array<std::uint8_t, 8>;
    static constexpr std::array<double,5> DepthCm{8.,23.,42.,57.,75.};
    static constexpr double ScreenShadeDepth=37., HarborSightline=147.;
    bool Split=false, Locked=false;
    unsigned Crews=0;
    std::array<int,2> Stop{}, Kept{-1,-1};

    static constexpr int CrewForCell(int Id,bool Apart)
    {
        return Id<0 || Id>=8 ? -1 : !Apart ? 8 : Id/4;
    }
    static constexpr double HemBottom(double Depth)
    {
        // The deep detent draws the fabric valance down the sloping end of its track.
        return 171. - .24*Depth - (Depth>57. ? .88*(Depth-57.) : 0.);
    }
    bool HasKeepsake() const { return Kept[0]>=0 && Kept[1]>=0; }
    bool Can(EAction A) const
    {
        if (A==EAction::Regroup) return true;
        if (!Split || Locked) return false;
        if (A==EAction::PortFour || A==EAction::StarboardFour) return true;
        if (A==EAction::Keep) return Crews==3 && Observed==3 && Stop!=Kept;
        const int Side=(A==EAction::StarboardOut || A==EAction::StarboardIn);
        if (!(Crews&(1u<<Side))) return false;
        return A==EAction::PortOut || A==EAction::StarboardOut ? Stop[Side]<4 : Stop[Side]>0;
    }
    bool Use(EAction A)
    {
        if (!Can(A)) return false;
        if (A==EAction::Regroup)
        {
            const bool Joining=Split;
            Split=!Split; Crews=0; Locked=false;
            // The saved canopy stays deployed while Eight greets a returning explorer.
            // Beginning a practice opens both edges so the change in contrast is visible again.
            if (!Joining || !HasKeepsake()) Stop={0,0};
            else Stop=Kept;
        }
        else if (A==EAction::Keep) { Kept=Stop; Locked=true; return true; }
        else if (A==EAction::PortFour || A==EAction::StarboardFour)
            Crews^=1u<<(A==EAction::StarboardFour);
        else
        {
            const int Side=(A==EAction::StarboardOut || A==EAction::StarboardIn);
            Stop[Side]+=(A==EAction::PortOut || A==EAction::StarboardOut) ? 1 : -1;
        }
        Observed=0; return true;
    }
    void Observe(int Side,double ActualDepth,double ActualHem,bool FerryOnLinen)
    {
        if (Side<0 || Side>1) return;
        const unsigned Bit=1u<<Side;
        Observed &= ~Bit;
        if (!FerryOnLinen || !Split || !(Crews&Bit) || !std::isfinite(ActualDepth) || !std::isfinite(ActualHem)) return;
        if (std::abs(ActualDepth-DepthCm[Stop[Side]])<.25 && ActualDepth>=ScreenShadeDepth &&
            ActualHem>=HarborSightline && std::abs(ActualHem-HemBottom(ActualDepth))<.4)
            Observed|=Bit;
    }
    FRecord Encode() const
    {
        return {'C','Y',1,std::uint8_t(Split|(Crews<<1)|(Locked<<3)),
            std::uint8_t(Stop[0]),std::uint8_t(Stop[1]),std::uint8_t(Kept[0]+1),std::uint8_t(Kept[1]+1)};
    }
    static bool Decode(const FRecord& Bytes,FCoastEightPuzzle& Out)
    {
        if (Bytes[0]!='C' || Bytes[1]!='Y' || Bytes[2]!=1 || Bytes[3]>15 ||
            Bytes[4]>=DepthCm.size() || Bytes[5]>=DepthCm.size()) return false;
        FCoastEightPuzzle P;
        P.Split=Bytes[3]&1; P.Crews=(Bytes[3]>>1)&3; P.Locked=Bytes[3]&8;
        P.Stop={Bytes[4],Bytes[5]};P.Kept={int(Bytes[6])-1,int(Bytes[7])-1};
        if ((P.Kept[0]<0)!=(P.Kept[1]<0)) return false;
        for (int Val:P.Kept) if (Val!=-1 && Val!=2 && Val!=3) return false;
        if ((!P.Split && (P.Crews || P.Locked || (P.Stop!=std::array<int,2>{0,0} && P.Stop!=P.Kept))) ||
            (P.Locked && (P.Crews!=3 || !P.HasKeepsake() || P.Stop!=P.Kept))) return false;
        Out=P;return true;
    }
private:
    unsigned Observed=0;
};
