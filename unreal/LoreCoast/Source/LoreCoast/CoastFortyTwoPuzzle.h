#pragma once

#include <array>
#include <cstdint>

// Forty-Two and the festival-cart depot. Two roads lead from the depot to the
// pavilion, the west road and the east road, each with twenty-one markers.
// Forty-Two splits into two Twenty-Ones, and each scouts one road seven markers
// at a time: three sevens make twenty-one. Scouting finds the road's bumps and
// its gates, so each road ends with two numbers: how many bumps it has and how
// wide its narrowest gate is. The paper screen is fragile and takes the road
// with fewer bumps. The sound cart is four planks wide and takes the road it
// fits through. A cargo sent down a road that does not suit it is refused, and
// nothing is lost. Both carts are then steered along their roads seven markers
// at a time, with no timer, and Forty-Two rejoins on the arrival mat.
struct FCoastFortyTwoPuzzle
{
    enum class EAction { Begin, Regroup, ScoutWest, ScoutEast, PaperWest, PaperEast, SoundWest, SoundEast, SteerPaper, SteerSound, Back };
    using FRecord = std::array<std::uint8_t, 8>;
    static constexpr int Cells = 42, Group = 21, Sevens = 3, PerSeven = 7, Markers = Sevens * PerSeven;
    static constexpr int West = 0, East = 1, Paper = 0, Sound = 1;

    bool Active = false, Split = false, Arrived = false;
    std::array<int, 2> Scouted{0, 0};    // sevens of markers scouted on the west (0) and east (1) roads, 0 to 3
    std::array<int, 2> RoadOf{-1, -1};   // the road each cargo takes, paper screen (0) and sound cart (1); -1 while it waits at the depot
    std::array<int, 2> Moved{0, 0};      // sevens of markers each cargo has been steered along its road, 0 to 3

    // Forty-Two stands seven cells wide and six tall: forty white cells row by row from the floor, then its
    // two ones at the end of the top row. A Twenty-One is twenty cells, four wide and five tall, with one
    // more above its first column. The left four columns of the lower five rows leave as the west scout's
    // twenty. The other three columns keep their places as the east scout's second, third and fourth
    // columns, and the top row's five white cells come down as its first column. The two ones part, one
    // to each scout, so the cells regroup and every one of the forty-two is still there.
    static constexpr int GroupForCell(int Id, bool Apart)
    {
        if (Id < 0 || Id >= Cells) return -1;
        if (!Apart) return Cells;
        if (Id >= 40) return Id - 40;
        if (Id >= 35) return 1;
        return Id % 7 < 4 ? 0 : 1;
    }
    // A Twenty-One's cells count along its rows from the floor, 0 to 19, and its one is 20.
    static constexpr int IndexInGroup(int Id)
    {
        if (Id < 0 || Id >= Cells) return -1;
        if (Id >= 40) return 20;
        if (Id >= 35) return (Id - 35) * 4;
        return Id % 7 < 4 ? (Id / 7) * 4 + Id % 7 : (Id / 7) * 4 + Id % 7 - 3;
    }
    // The cell that becomes the first cell of each Twenty-One.
    static constexpr int FirstOfGroup(int G) { return G == 0 ? 0 : 35; }

    // A bump lies beside these markers, counted from 0 at the depot: two on the west road, five on the east road.
    static constexpr bool Bump(int Road, int Marker)
    {
        return Road == West ? Marker == 5 || Marker == 18 : Marker == 1 || Marker == 5 || Marker == 8 || Marker == 15 || Marker == 19;
    }
    // Each seven of markers has one gate, at its middle marker. Its width is counted in planks.
    static constexpr int Gate(int Road, int Seven)
    {
        constexpr int Wide[2][Sevens] = {{5, 3, 4}, {6, 5, 6}};
        return Wide[Road][Seven];
    }
    static constexpr int GateMarker(int Seven) { return Seven * PerSeven + 3; }
    // What a scout knows after so many markers: the bumps counted, and the narrowest gate found (0 before the first gate).
    static constexpr int BumpsTo(int Road, int Count)
    {
        int Found = 0;
        for (int K = 0; K < Count; ++K) Found += Bump(Road, K) ? 1 : 0;
        return Found;
    }
    static constexpr int NarrowestTo(int Road, int Count)
    {
        int Least = 0;
        for (int S = 0; S < Sevens; ++S)
            if (GateMarker(S) < Count && (Least == 0 || Gate(Road, S) < Least)) Least = Gate(Road, S);
        return Least;
    }
    static constexpr int Bumps(int Road) { return BumpsTo(Road, Markers); }
    static constexpr int Narrowest(int Road) { return NarrowestTo(Road, Markers); }
    // The paper screen's cart is two planks wide and the sound cart four.
    static constexpr int Width(int Cargo) { return Cargo == Paper ? 2 : 4; }
    // The paper screen is fragile: it takes the road with fewer bumps. The sound cart is wide: it takes a
    // road whose narrowest gate still lets it through.
    static constexpr bool Suits(int Cargo, int Road)
    {
        return Cargo == Paper ? Bumps(Road) < Bumps(1 - Road) && Narrowest(Road) >= Width(Paper) : Narrowest(Road) >= Width(Sound);
    }

    int MarkersScouted(int Road) const { return Scouted[Road] * PerSeven; }
    bool BothScouted() const { return Scouted[West] == Sevens && Scouted[East] == Sevens; }
    bool Chosen(int Cargo) const { return RoadOf[Cargo] >= 0; }
    int MarkersMoved(int Cargo) const { return Moved[Cargo] * PerSeven; }
    bool Delivered(int Cargo) const { return Chosen(Cargo) && Moved[Cargo] == Sevens; }
    bool BothDelivered() const { return Delivered(Paper) && Delivered(Sound); }
    // The cargo that has arrived at the end of this road, or -1.
    int ArrivedBy(int Road) const { return Delivered(Paper) && RoadOf[Paper] == Road ? Paper : Delivered(Sound) && RoadOf[Sound] == Road ? Sound : -1; }
    bool Complete() const { return Arrived; }
    // The last choice that was refused, for the hint: the cargo and the road it was offered, or -1. Not saved.
    int RefusedCargo() const { return RefusedLoad; }
    int RefusedRoad() const { return RefusedWay; }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        // A road is scouted by its own Twenty-One, seven markers at a time.
        case EAction::ScoutWest: return Split && Scouted[West] < Sevens;
        case EAction::ScoutEast: return Split && Scouted[East] < Sevens;
        // A cargo is offered a road once both roads are known to the end. A road that does not suit it is refused.
        case EAction::PaperWest: case EAction::PaperEast: return Split && BothScouted() && !Chosen(Paper);
        case EAction::SoundWest: case EAction::SoundEast: return Split && BothScouted() && !Chosen(Sound);
        // A cart is steered along its road, seven markers at a time, while the Twenty-Ones wait at the roads' ends.
        case EAction::SteerPaper: return Split && Chosen(Paper) && Moved[Paper] < Sevens;
        case EAction::SteerSound: return Split && Chosen(Sound) && Moved[Sound] < Sevens;
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        RefusedLoad = RefusedWay = -1;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        // Forty-Two arrives when it rejoins with both carts at the pavilion.
        case EAction::Regroup: if (Split && BothDelivered()) Arrived = true; Split = !Split; break;
        case EAction::ScoutWest: ++Scouted[West]; break;
        case EAction::ScoutEast: ++Scouted[East]; break;
        case EAction::PaperWest: Offer(Paper, West); break;
        case EAction::PaperEast: Offer(Paper, East); break;
        case EAction::SoundWest: Offer(Sound, West); break;
        case EAction::SoundEast: Offer(Sound, East); break;
        case EAction::SteerPaper: ++Moved[Paper]; break;
        case EAction::SteerSound: ++Moved[Sound]; break;
        case EAction::Back: Active = false; break;
        }
        return true;
    }

    FRecord Encode() const
    {
        return {'F', 'R', 1, std::uint8_t(Active | (Split << 1) | (Arrived << 2)), std::uint8_t(Scouted[0] | (Scouted[1] << 2)),
            std::uint8_t((RoadOf[0] + 1) | ((RoadOf[1] + 1) << 2)), std::uint8_t(Moved[0] | (Moved[1] << 2)), 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastFortyTwoPuzzle& Out)
    {
        if (Bytes[0] != 'F' || Bytes[1] != 'R' || Bytes[2] != 1 || Bytes[3] > 7 || Bytes[4] > 15 || Bytes[5] > 15 || Bytes[6] > 15 ||
            Bytes[7] != 0) return false;
        FCoastFortyTwoPuzzle Read;
        Read.Active = Bytes[3] & 1; Read.Split = Bytes[3] & 2; Read.Arrived = Bytes[3] & 4;
        Read.Scouted = {Bytes[4] & 3, (Bytes[4] >> 2) & 3};
        Read.RoadOf = {(Bytes[5] & 3) - 1, ((Bytes[5] >> 2) & 3) - 1};
        Read.Moved = {Bytes[6] & 3, (Bytes[6] >> 2) & 3};
        for (int Cargo = 0; Cargo < 2; ++Cargo)
        {
            if (Read.RoadOf[Cargo] > East) return false;
            // A cargo has a road only once both roads are scouted, and only a road that suits it. It moves only along a road.
            if (Read.Chosen(Cargo) && (!Read.BothScouted() || !Suits(Cargo, Read.RoadOf[Cargo]))) return false;
            if (Read.Moved[Cargo] > 0 && !Read.Chosen(Cargo)) return false;
        }
        // Forty-Two arrives by rejoining once both carts are delivered, so a whole Forty-Two with both delivered has arrived.
        if (Read.Arrived && !Read.BothDelivered()) return false;
        if (!Read.Split && Read.BothDelivered() && !Read.Arrived) return false;
        Out = Read;
        return true;
    }

private:
    void Offer(int Cargo, int Road)
    {
        if (Suits(Cargo, Road)) RoadOf[Cargo] = Road;
        else { RefusedLoad = Cargo; RefusedWay = Road; }
    }
    int RefusedLoad = -1, RefusedWay = -1;
};
