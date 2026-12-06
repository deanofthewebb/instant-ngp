#include "../Source/LoreCoast/CoastFortyTwoPuzzle.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <utility>
#include <vector>

int main()
{
    using P = FCoastFortyTwoPuzzle;
    using A = P::EAction;

    // Forty-Two's forty-two cells regroup into two Twenty-Ones, and every cell is one cell of exactly one of them.
    unsigned Seen[2]{};
    int Kept = 0;
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 42);
        const int G = P::GroupForCell(Id, true), K = P::IndexInGroup(Id);
        assert((G == 0 || G == 1) && K >= 0 && K < P::Group && !(Seen[G] & (1u << K)));
        Seen[G] |= 1u << K;
        // The two ones, the last two cells of the top row, become the two Twenty-Ones' ones.
        assert((K == 20) == (Id >= 40));
        // In the lower five rows a cell keeps its row, and the west scout's twenty keep their columns too.
        if (Id < 35) { assert(K / 4 == Id / 7 && (G == 0 ? K % 4 == Id % 7 : K % 4 == Id % 7 - 3)); ++Kept; }
        // The top row's five white cells come down as the east scout's first column.
        else if (Id < 40) assert(G == 1 && K % 4 == 0 && K / 4 == Id - 35);
    }
    assert(Seen[0] == (1u << 21) - 1 && Seen[1] == (1u << 21) - 1 && Kept == 35 && 2 * P::Group == P::Cells);
    assert(P::GroupForCell(42, true) == -1 && P::IndexInGroup(-1) == -1);
    for (int G = 0; G < 2; ++G) assert(P::GroupForCell(P::FirstOfGroup(G), true) == G && P::IndexInGroup(P::FirstOfGroup(G)) == 0);

    // Three sevens make twenty-one, one marker for each cell of a Twenty-One.
    static_assert(P::Sevens * P::PerSeven == P::Markers && P::Markers == P::Group);
    // The two roads' numbers: the west road is smoother and the east road is wider.
    static_assert(P::Bumps(P::West) == 2 && P::Bumps(P::East) == 5 && P::Narrowest(P::West) == 3 && P::Narrowest(P::East) == 5);
    static_assert(P::Width(P::Paper) == 2 && P::Width(P::Sound) == 4);
    // So each cargo has exactly one road: the fragile screen the smoother one, the wide cart the one it fits through.
    static_assert(P::Suits(P::Paper, P::West) && !P::Suits(P::Paper, P::East) && P::Suits(P::Sound, P::East) && !P::Suits(P::Sound, P::West));
    for (int Road = 0; Road < 2; ++Road)
    {
        // A scout's numbers grow with the markers: bumps are counted up and the narrowest gate only narrows.
        int Bumps = 0, Narrowest = 0;
        assert(P::BumpsTo(Road, 0) == 0 && P::NarrowestTo(Road, 0) == 0);
        for (int Seven = 0; Seven < P::Sevens; ++Seven)
        {
            const int To = (Seven + 1) * P::PerSeven, Gate = P::Gate(Road, Seven);
            assert(P::GateMarker(Seven) >= Seven * P::PerSeven && P::GateMarker(Seven) < To && Gate >= P::Width(P::Paper) && Gate <= 6);
            // A bump never lies under a gate.
            assert(!P::Bump(Road, P::GateMarker(Seven)));
            assert(P::BumpsTo(Road, To) >= Bumps && (Narrowest == 0 || P::NarrowestTo(Road, To) <= Narrowest));
            Bumps = P::BumpsTo(Road, To); Narrowest = P::NarrowestTo(Road, To);
            assert(Narrowest > 0 && Narrowest <= Gate);
        }
        assert(Bumps == P::Bumps(Road) && Narrowest == P::Narrowest(Road));
    }

    const A Scout[2] = {A::ScoutWest, A::ScoutEast}, Steer[2] = {A::SteerPaper, A::SteerSound};
    const A Take[2][2] = {{A::PaperWest, A::PaperEast}, {A::SoundWest, A::SoundEast}};
    for (int Order = 0; Order < 2; ++Order)
    {
        // Either road can be scouted first, and either cargo chosen and steered first.
        const int First = Order, Second = 1 - Order;
        P T;
        assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true) && !T.Split && !T.Complete());
        // Only the Twenty-Ones scout.
        assert(!T.Can(Scout[First], true) && T.Use(A::Regroup, true) && T.Split);
        for (int Seven = 1; Seven <= P::Sevens; ++Seven)
        {
            // No cargo is offered a road before both roads are known to the end.
            assert(!T.Can(Take[P::Paper][P::West], true) && !T.Can(Take[P::Sound][P::East], true));
            assert(T.Use(Scout[First], true) && T.MarkersScouted(First) == 7 * Seven);
        }
        assert(!T.Can(Scout[First], true) && !T.BothScouted() && !T.Can(Take[P::Paper][P::West], true));
        for (int Seven = 1; Seven <= P::Sevens; ++Seven) assert(T.Use(Scout[Second], true) && T.MarkersScouted(Second) == 7 * Seven);
        assert(T.BothScouted() && T.MarkersScouted(0) + T.MarkersScouted(1) == 42 && !T.Can(Steer[First], true));
        // A road that does not suit a cargo is refused, and nothing that is saved changes.
        const auto Before = T.Encode();
        assert(T.Use(Take[P::Paper][P::East], true) && T.RefusedCargo() == P::Paper && T.RefusedRoad() == P::East && !T.Chosen(P::Paper));
        assert(T.Encode() == Before && T.Use(Take[P::Sound][P::West], true) && T.RefusedCargo() == P::Sound && T.RefusedRoad() == P::West);
        assert(T.Encode() == Before && !T.Chosen(P::Sound));
        // Rejoining early keeps what the scouts found, and nothing arrives.
        assert(T.Use(A::Regroup, true) && T.RefusedCargo() == -1 && !T.Arrived && !T.Can(Take[P::Paper][P::West], true));
        assert(T.Use(A::Regroup, true) && T.BothScouted());
        const int Right[2] = {P::West, P::East};
        assert(T.Use(Take[First][Right[First]], true) && T.RefusedCargo() == -1 && T.RoadOf[First] == Right[First]);
        // A chosen cargo keeps its road, and the other cargo is still free.
        assert(!T.Can(Take[First][0], true) && !T.Can(Take[First][1], true) && T.Can(Steer[First], true) && !T.Can(Steer[Second], true));
        assert(T.Use(Steer[First], true) && T.MarkersMoved(First) == 7 && T.Use(Take[Second][Right[Second]], true));
        assert(T.RoadOf[P::Paper] == P::West && T.RoadOf[P::Sound] == P::East);
        // Seven markers a press, in any order, with no timer.
        assert(T.Use(Steer[Second], true) && T.Use(Steer[First], true) && T.Use(Steer[First], true) && T.Delivered(First));
        assert(!T.Can(Steer[First], true) && T.ArrivedBy(Right[First]) == First && T.ArrivedBy(Right[Second]) == -1 && !T.BothDelivered());
        // Rejoining with one cart still on the road is not an arrival.
        assert(T.Use(A::Regroup, true) && !T.Arrived && !T.Can(Steer[Second], true) && T.Use(A::Regroup, true));
        assert(T.Use(Steer[Second], true) && T.Use(Steer[Second], true) && T.BothDelivered() && !T.Complete());
        // Forty-Two arrives by rejoining, and stays arrived.
        assert(T.Use(A::Regroup, true) && !T.Split && T.Arrived && T.Complete());
        assert(T.Use(A::Regroup, true) && T.Split && T.Complete() && !T.Can(Scout[0], true) && !T.Can(Steer[0], true) && T.Use(A::Regroup, true));

        P Read;
        assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Complete() && Read.BothDelivered());
        auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] = 8; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] &= ~4; assert(!P::Decode(Bad, Read));           // whole, both delivered, yet not arrived
        Bad = T.Encode(); Bad[4] = 11; assert(!P::Decode(Bad, Read));            // a road chosen before both were scouted
        Bad = T.Encode(); Bad[5] = 1 | (1 << 2); assert(!P::Decode(Bad, Read));  // the sound cart on the west road
        Bad = T.Encode(); Bad[5] = 2 | (2 << 2); assert(!P::Decode(Bad, Read));  // the paper screen on the east road
        Bad = T.Encode(); Bad[5] = 3 | (2 << 2); assert(!P::Decode(Bad, Read));  // no such road
        Bad = T.Encode(); Bad[6] = 3; assert(!P::Decode(Bad, Read));             // arrived with a cart still on its road
        Bad = T.Encode(); Bad[7] = 1; assert(!P::Decode(Bad, Read));
    }

    // Every reachable state survives the save record. A refused choice is part of the state but not of the save.
    std::set<std::pair<P::FRecord, int>> Reached;
    std::set<P::FRecord> Saves;
    std::vector<P> Frontier{P{}};
    while (!Frontier.empty())
    {
        const P State = Frontier.back();
        Frontier.pop_back();
        const int Refusal = State.RefusedCargo() < 0 ? 0 : 1 + 2 * State.RefusedCargo() + State.RefusedRoad();
        if (!Reached.insert({State.Encode(), Refusal}).second) continue;
        Saves.insert(State.Encode());
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode() && Copy.RefusedCargo() == -1 && Copy.RefusedRoad() == -1);
        // Forty-Two can always regroup or leave.
        if (State.Active) assert(State.Can(A::Regroup, true) && State.Can(A::Back, true));
        // A cargo is only ever on the one road that suits it, and has moved only along a road.
        for (int Cargo = 0; Cargo < 2; ++Cargo)
        {
            if (State.Chosen(Cargo)) assert(State.BothScouted() && P::Suits(Cargo, State.RoadOf[Cargo]));
            else assert(State.Moved[Cargo] == 0);
        }
        assert(!State.Chosen(P::Paper) || !State.Chosen(P::Sound) || State.RoadOf[P::Paper] != State.RoadOf[P::Sound]);
        assert(!State.Arrived || State.BothDelivered());
        assert((State.RefusedCargo() < 0) == (State.RefusedRoad() < 0));
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == State.Encode()); continue; }
            // Nothing found, chosen, moved or arrived is ever lost.
            for (int K = 0; K < 2; ++K)
            {
                assert(Next.Scouted[K] >= State.Scouted[K] && Next.Moved[K] >= State.Moved[K]);
                if (State.Chosen(K)) assert(Next.RoadOf[K] == State.RoadOf[K]);
                // Scouting and steering need the two Twenty-Ones, and go seven markers at a time.
                if (Next.Scouted[K] != State.Scouted[K]) assert(State.Split && A(Act) == Scout[K] && Next.Scouted[K] == State.Scouted[K] + 1);
                if (Next.Moved[K] != State.Moved[K]) assert(State.Split && A(Act) == Steer[K] && Next.Moved[K] == State.Moved[K] + 1);
            }
            assert(Next.Arrived || !State.Arrived);
            // Forty-Two arrives only by rejoining with both carts delivered.
            if (Next.Arrived != State.Arrived) assert(A(Act) == A::Regroup && State.Split && !Next.Split && State.BothDelivered());
            // A refused choice changes nothing that is saved, and names a road that does not suit that cargo.
            if (Next.RefusedCargo() >= 0)
                assert(Next.Encode() == State.Encode() && !P::Suits(Next.RefusedCargo(), Next.RefusedRoad()) &&
                    A(Act) == Take[Next.RefusedCargo()][Next.RefusedRoad()]);
            Frontier.push_back(Next);
        }
    }
    assert(Reached.size() > 100);
    // The loader accepts exactly the saves that play can reach: every other record of the same shape is refused.
    int Accepted = 0;
    for (int Flags = 0; Flags < 16; ++Flags)
        for (int Scouted = 0; Scouted < 32; ++Scouted)
            for (int Roads = 0; Roads < 32; ++Roads)
                for (int Moved = 0; Moved < 32; ++Moved)
                {
                    const P::FRecord Record{'F', 'R', 1, std::uint8_t(Flags), std::uint8_t(Scouted), std::uint8_t(Roads), std::uint8_t(Moved), 0};
                    P Read;
                    const bool Loads = P::Decode(Record, Read);
                    assert(Loads == (Saves.count(Record) == 1));
                    if (Loads) { assert(Read.Encode() == Record); ++Accepted; }
                }
    assert(Accepted == int(Saves.size()));
    // The steps the game uses to write a complete save for a later review are all accepted, and they finish the mission.
    P Seeded;
    for (A Step : {A::Begin, A::Regroup, A::ScoutWest, A::ScoutWest, A::ScoutWest, A::ScoutEast, A::ScoutEast, A::ScoutEast, A::PaperWest,
             A::SoundEast, A::SteerPaper, A::SteerPaper, A::SteerPaper, A::SteerSound, A::SteerSound, A::SteerSound, A::Regroup})
        assert(Seeded.Use(Step, true));
    assert(Seeded.Complete() && !Seeded.Split && Saves.count(Seeded.Encode()) == 1);
    P Fresh, Read;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.Split && !Read.BothScouted() && !Read.Chosen(P::Paper) && !Read.Complete());
    std::printf("Forty-Two routes: two Twenty-Ones, three sevens to twenty-one on each road, a fragile screen on the smoother road and a wide cart on the wider one, wrong roads refused, %zu reachable states in %zu saves passed.\n",
        Reached.size(), Saves.size());
    return 0;
}
