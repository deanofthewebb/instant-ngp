#pragma once

#include <array>
#include <cstdint>

// The returning crew from the shore lantern. The blue scanner belongs to the letter
// story and supplies no cells. One keeps cell 2 when Three becomes Two and One.
struct FCoastShadowPuzzle
{
    enum class EStage : std::uint8_t { Scan, Shutter, Beam, Sailing };
    enum class EPort : std::uint8_t { Shell, Ferry, Star };
    using FRecord = std::array<std::uint8_t, 10>;

    EStage Stage = EStage::Scan;
    EPort Port = EPort::Shell;
    bool Split = false;
    bool TwoOnCatch = false;
    bool OneOnCatch = false;
    unsigned Beacons = 0;
    bool QuietCamera = false;

    int GroupForCell(int Id) const { return Split && Id == 2 ? 1 : 0; }
    void TurnDial(int Direction)
    {
        if (Stage == EStage::Scan)
            Port = EPort((static_cast<int>(Port) + (Direction < 0 ? 2 : 1)) % 3);
    }
    bool ReadPort()
    {
        if (Stage != EStage::Scan || Port != EPort::Ferry) return false;
        Stage = EStage::Shutter;
        return true;
    }
    bool Regroup()
    {
        if (Stage != EStage::Shutter) return false;
        Split = !Split;
        TwoOnCatch = OneOnCatch = false;
        return true;
    }
    bool ReachRing()
    {
        if (Stage != EStage::Shutter || Split) return false;
        Stage = EStage::Beam;
        return true;
    }
    bool ToggleCatch(int Crew)
    {
        if (Stage != EStage::Shutter || !Split || (Crew != 1 && Crew != 2)) return false;
        bool& Catch = Crew == 1 ? OneOnCatch : TwoOnCatch;
        Catch = !Catch;
        if (OneOnCatch && TwoOnCatch) Stage = EStage::Beam;
        return true;
    }
    bool LiftFold()
    {
        if (Stage != EStage::Beam) return false;
        Stage = EStage::Sailing;
        return true;
    }
    bool LightBeacon(unsigned Id)
    {
        if (Stage != EStage::Sailing || Id > 1 || (Beacons & (1u << Id))) return false;
        Beacons |= 1u << Id;
        return true;
    }
    FRecord Encode() const
    {
        return {'L','S',1,static_cast<std::uint8_t>(Stage),static_cast<std::uint8_t>(Port),
            std::uint8_t(Split),std::uint8_t(TwoOnCatch | (OneOnCatch << 1)),std::uint8_t(Beacons),
            std::uint8_t(QuietCamera),0};
    }
    static bool Decode(const FRecord& Data,FCoastShadowPuzzle& Out)
    {
        if (Data[0]!='L' || Data[1]!='S' || Data[2]!=1 || Data[3]>3 || Data[4]>2 ||
            Data[5]>1 || Data[6]>3 || Data[7]>3 || Data[8]>1 || Data[9]) return false;
        FCoastShadowPuzzle S;
        S.Stage=EStage(Data[3]); S.Port=EPort(Data[4]); S.Split=Data[5]!=0;
        S.TwoOnCatch=(Data[6]&1)!=0; S.OneOnCatch=(Data[6]&2)!=0;
        S.Beacons=Data[7]; S.QuietCamera=Data[8]!=0;
        if ((S.Stage==EStage::Scan && S.Split) || (S.Stage!=EStage::Scan && S.Port!=EPort::Ferry) ||
            (!S.Split && Data[6]) || (S.Split && (Data[6]==3)!=(S.Stage>=EStage::Beam)) ||
            (S.Stage!=EStage::Sailing && S.Beacons)) return false;
        Out=S;
        return true;
    }
};
