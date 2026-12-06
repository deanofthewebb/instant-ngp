#include "../Source/LoreCoast/CoastThirtyPuzzle.h"
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <set>
#include <utility>
#include <vector>

int main()
{
    using P = FCoastThirtyPuzzle;
    using A = P::EAction;
    using S = P::ESpot;
    using R = P::ERefusal;

    // Thirty's thirty cells: the left and right three columns each leave as one Fifteen, every cell accounted for.
    unsigned Seen[2]{};
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 30);
        const int G = P::GroupForCell(Id, true), K = P::IndexInGroup(Id);
        assert((G == 0 || G == 1) && K >= 0 && K < 15 && !(Seen[G] & (1u << K)));
        Seen[G] |= 1u << K;
        // A cell keeps its row, and its column within its own half.
        assert(K / 3 == Id / 6 && K % 3 == (Id % 6) % 3 && G == (Id % 6 >= 3 ? 1 : 0));
    }
    assert(Seen[0] == 32767 && Seen[1] == 32767 && P::GroupForCell(30, true) == -1 && P::GroupForCell(-1, false) == -1);
    assert(P::IndexInGroup(30) == -1 && P::Marks == 15 && 2 * P::Marks == P::Cells && P::Group == 15);
    assert(P::SpotFor(A::ScreenLeft) == S::Left && P::SpotFor(A::TrayCentre) == S::Centre && P::SpotFor(A::TrayRight) == S::Right);
    assert(P::MovesScreen(A::ScreenCentre) && !P::MovesScreen(A::TrayLeft) && !P::Placed(S::Waiting) && !P::Placed(S::Centre));

    for (int Order = 0; Order < 2; ++Order)
    {
        // Either wheel can be turned first.
        P T;
        assert(!T.Use(A::Begin, false) && T.Use(A::Begin, true));
        assert(!T.Can(A::RaiseLeft, true) && !T.Can(A::Latch, true) && !T.Can(A::Rehearse, true) && !T.Can(A::ScreenLeft, true));
        assert(T.Use(A::Regroup, true) && T.Split && !T.Can(A::RaiseLeft, true) && !T.Can(A::RaiseRight, true));
        const A Near = Order ? A::RightWheel : A::LeftWheel, Far = Order ? A::LeftWheel : A::RightWheel;
        const A Up = Order ? A::RaiseRight : A::RaiseLeft, Down = Order ? A::LowerRight : A::LowerLeft;
        const A OtherUp = Order ? A::RaiseLeft : A::RaiseRight, OtherDown = Order ? A::LowerLeft : A::LowerRight;
        const int First = Order, Second = 1 - Order;
        // A Fifteen on the other wheel does not move this half.
        assert(T.Use(Far, true) && !T.Can(Up, true) && T.Use(Far, true) && T.Use(Near, true) && !T.Can(OtherUp, true));
        // Three turns of five marks raise a half to fifteen, and a turn can be taken back.
        assert(T.Use(Up, true) && T.MarksUp(First) == 5 && T.Use(Up, true) && T.Use(Down, true) && T.MarksUp() == 5);
        assert(T.Use(Up, true) && T.Use(Up, true) && T.MarksUp(First) == 15 && !T.Can(Up, true) && !T.AtRidge());
        // The roofline is inspected with both Fifteens holding it taut.
        assert(!T.Can(A::Latch, true) && T.Use(Far, true) && T.Can(A::Latch, true));
        // An uneven roofline is refused: fifteen against nothing, five and ten.
        for (int Turn = 0; Turn < 3; ++Turn)
        {
            assert(T.Use(A::Latch, true) && !T.Joined && T.Refused() == R::Uneven && T.MarksUp(Second) == 5 * Turn);
            assert(T.Use(OtherUp, true) && T.Refused() == R::None);
        }
        // Level but low is refused too: the latch sits at mark fifteen.
        assert(T.AtRidge() && T.Use(Down, true) && T.Use(OtherDown, true) && T.Even() && T.MarksUp() == 20);
        assert(T.Use(A::Latch, true) && !T.Joined && T.Refused() == R::Low);
        assert(T.Use(Up, true) && T.Refused() == R::None && T.Use(OtherUp, true) && T.AtRidge() && !T.Joined);
        // The raised halves stay up when Thirty rejoins, but only the two Fifteens can latch the ridge.
        assert(T.Use(A::Regroup, true) && !T.Can(A::Latch, true) && !T.Can(A::Rehearse, true) && T.MarksUp() == 30);
        assert(T.Use(A::Regroup, true) && !T.Can(A::Latch, true) && T.Use(A::LeftWheel, true) && T.Use(A::RightWheel, true));
        assert(T.Use(A::Latch, true) && T.Joined && T.Refused() == R::None && T.MarksUp() == 30);
        // The latched ridge holds both halves where they are.
        assert(!T.Can(A::LowerLeft, true) && !T.Can(A::LowerRight, true) && !T.Can(A::RaiseLeft, true) && !T.Can(A::Latch, true));
        assert(!T.Can(A::Rehearse, true) && !T.Can(A::ScreenLeft, true) && T.Use(A::Regroup, true) && !T.Split && !T.Hold[0] && !T.Hold[1]);
        // The props wait until Thirty has rehearsed beneath the canopy.
        assert(!T.Can(A::ScreenLeft, true) && !T.Can(A::TrayRight, true) && T.Use(A::Rehearse, true) && T.Rehearsed && !T.Complete());
        // The centre spot stands between the stage and the inlet.
        assert(T.Use(A::ScreenCentre, true) && T.Screen == S::Waiting && T.Refused() == R::Blocks);
        assert(T.Use(A::TrayCentre, true) && T.Tray == S::Waiting && T.Refused() == R::Blocks);
        const A ScreenSide = Order ? A::ScreenRight : A::ScreenLeft, TraySame = Order ? A::TrayRight : A::TrayLeft;
        const A TrayOther = Order ? A::TrayLeft : A::TrayRight, ScreenOther = Order ? A::ScreenLeft : A::ScreenRight;
        const S Side = Order ? S::Right : S::Left, Opposite = Order ? S::Left : S::Right;
        assert(T.Use(ScreenSide, true) && T.Screen == Side && T.Refused() == R::None && !T.Can(ScreenSide, true) && !T.Complete());
        // One spot holds one prop.
        assert(T.Use(TraySame, true) && T.Tray == S::Waiting && T.Refused() == R::Taken && !T.Complete());
        assert(T.Use(TrayOther, true) && T.Tray == Opposite && T.Refused() == R::None && T.Furnished() && T.Complete());
        // Two placed props can trade sides, the centre stays refused, and the pavilion stays open.
        assert(T.Use(ScreenOther, true) && T.Screen == Opposite && T.Tray == Side && T.Refused() == R::None && T.Complete());
        assert(T.Use(A::TrayCentre, true) && T.Tray == Side && T.Refused() == R::Blocks && T.Complete());
        assert(T.Can(A::Rehearse, true) && T.Use(A::Regroup, true) && T.Complete() && !T.Can(A::TrayLeft, true) && T.Use(A::Regroup, true));
        assert(T.Refused() == R::None);

        P Read;
        assert(P::Decode(T.Encode(), Read) && Read.Encode() == T.Encode() && Read.Complete() && Read.Refused() == R::None);
        assert(Read.Screen == Opposite && Read.Tray == Side && Read.MarksUp() == 30);
        auto Bad = T.Encode(); Bad[2] = 2; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[1] = 'B'; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[4] = 4; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[5] = 2; assert(!P::Decode(Bad, Read));       // a latched ridge with a half at ten
        Bad = T.Encode(); Bad[3] |= 16; assert(!P::Decode(Bad, Read));     // a held wheel without a split
        Bad = T.Encode(); Bad[3] |= 64; assert(!P::Decode(Bad, Read));
        Bad = T.Encode(); Bad[3] &= ~4; assert(!P::Decode(Bad, Read));     // rehearsed without a latched ridge
        Bad = T.Encode(); Bad[3] &= ~8; assert(!P::Decode(Bad, Read));     // props placed without a rehearsal
        Bad = T.Encode(); Bad[6] = 2; assert(!P::Decode(Bad, Read));       // the screen on the centre spot
        Bad = T.Encode(); Bad[7] = 2; assert(!P::Decode(Bad, Read));       // the tray on the centre spot
        Bad = T.Encode(); Bad[7] = Bad[6]; assert(!P::Decode(Bad, Read));  // both props on one spot
        Bad = T.Encode(); Bad[7] = 4; assert(!P::Decode(Bad, Read));
    }

    {
        // The scripted review's sixteen beats, and the list that seeds a complete save for a later chapter's review,
        // are replayed here, so that a change to the rules cannot leave either of them behind.
        const A Review[] = {A::Regroup, A::LeftWheel, A::RaiseLeft, A::RaiseLeft, A::RaiseLeft, A::RightWheel, A::RaiseRight, A::RaiseRight,
            A::Latch, A::RaiseRight, A::Latch, A::Regroup, A::Rehearse, A::ScreenCentre, A::ScreenLeft, A::TrayRight};
        P T;
        assert(T.Use(A::Begin, true));
        int Beat = 0;
        for (const A Step : Review)
        {
            assert(T.Can(Step, true) && T.Use(Step, true));
            // Beat 8 is the uneven latch and beat 13 the centre spot: both are refused and change nothing.
            assert((T.Refused() == R::Uneven) == (Beat == 8) && (T.Refused() == R::Blocks) == (Beat == 13));
            ++Beat;
        }
        assert(Beat == 16 && T.Complete() && !T.Split && T.MarksUp() == 30 && T.Screen == S::Left && T.Tray == S::Right);
        const A Seed[] = {A::Begin, A::Regroup, A::LeftWheel, A::RaiseLeft, A::RaiseLeft, A::RaiseLeft, A::RightWheel, A::RaiseRight,
            A::RaiseRight, A::RaiseRight, A::Latch, A::Regroup, A::Rehearse, A::ScreenLeft, A::TrayRight};
        P Seeded, Read;
        for (const A Step : Seed) assert(Seeded.Use(Step, true) && Seeded.Refused() == R::None);
        assert(Seeded.Complete() && P::Decode(Seeded.Encode(), Read) && Read.Complete() && Read.Encode() == T.Encode());
    }

    // Every reachable state survives the save record. A refusal is part of the state but not of the save.
    std::set<std::pair<P::FRecord, int>> Reached;
    std::set<P::FRecord> Saves;
    std::vector<P> Frontier{P{}};
    int Finished = 0, Refusals[5]{};
    while (!Frontier.empty())
    {
        const P State = Frontier.back();
        Frontier.pop_back();
        if (!Reached.insert({State.Encode(), int(State.Refused())}).second) continue;
        Saves.insert(State.Encode());
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode() && Copy.Refused() == R::None);
        assert(State.Screen != S::Centre && State.Tray != S::Centre && (!State.Joined || State.AtRidge()));
        Finished += State.Complete() ? 1 : 0;
        ++Refusals[int(State.Refused())];
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true)) { assert(Next.Encode() == State.Encode() && Next.Refused() == State.Refused()); continue; }
            // The roofline joins only at fifteen and fifteen, with both Fifteens at their wheels.
            if (Next.Joined && !State.Joined) assert(A(Act) == A::Latch && State.AtRidge() && State.Split && State.Hold[0] && State.Hold[1]);
            // A refused try changes nothing that is saved.
            if (Next.Refused() != R::None) assert(Next.Encode() == State.Encode());
            // A half moves only with its own Fifteen at the wheel, five marks at a time.
            for (int Side = 0; Side < 2; ++Side)
                if (Next.Half[Side] != State.Half[Side])
                    assert(State.Split && State.Hold[Side] && !State.Joined && Next.Half[1 - Side] == State.Half[1 - Side] &&
                        (Next.MarksUp(Side) - State.MarksUp(Side) == 5 || State.MarksUp(Side) - Next.MarksUp(Side) == 5));
            // Props move only for Thirty, whole and rehearsed; a finished pavilion stays finished.
            if (Next.Screen != State.Screen || Next.Tray != State.Tray) assert(!State.Split && State.Rehearsed && A(Act) >= A::ScreenLeft);
            if (State.Complete()) assert(Next.Complete());
            Frontier.push_back(Next);
        }
    }
    // Every kind of refusal is met somewhere, and both finished layouts are reachable.
    for (int Why = 0; Why < 5; ++Why) assert(Refusals[Why] > 0);
    assert(Saves.size() > 200 && Reached.size() > Saves.size() && Finished > 0);
    P Fresh, Read;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.Joined && !Read.Split && Read.Screen == S::Waiting);
    // The loader accepts exactly the saves that play can reach: no record outside them decodes.
    std::size_t Accepted = 0;
    for (int Flags = 0; Flags < 256; ++Flags)
        for (int Left = 0; Left < 5; ++Left)
            for (int Right = 0; Right < 5; ++Right)
                for (int Screen = 0; Screen < 5; ++Screen)
                    for (int Tray = 0; Tray < 5; ++Tray)
                    {
                        const P::FRecord Record{'T', 'C', 1, std::uint8_t(Flags), std::uint8_t(Left), std::uint8_t(Right),
                            std::uint8_t(Screen), std::uint8_t(Tray)};
                        P Loaded;
                        if (!P::Decode(Record, Loaded)) continue;
                        assert(Saves.count(Record) == 1 && Loaded.Encode() == Record);
                        ++Accepted;
                    }
    assert(Accepted == Saves.size());
    P::FRecord Wrong = Fresh.Encode();
    Wrong[2] = 2;
    assert(!P::Decode(Wrong, Read));
    std::printf("Thirty big top: either wheel first, three turns of five, uneven and low rooflines refused, centre spot refused, props trade sides, review and seed replayed, %zu save states (%zu with refusals) passed.\n",
        Saves.size(), Reached.size());
    return 0;
}
