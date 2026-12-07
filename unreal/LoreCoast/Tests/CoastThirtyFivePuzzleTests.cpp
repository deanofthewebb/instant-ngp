#include "../Source/LoreCoast/CoastThirtyFivePuzzle.h"
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <set>
#include <tuple>
#include <vector>

int main()
{
    using P = FCoastThirtyFivePuzzle;
    using A = P::EAction;
    using R = P::ERefusal;

    // Thirty-five cells, every one accounted for: thirty leave as Thirty in Thirty's own reading order,
    // six columns of five, and the right column leaves as Five, counted up from the floor.
    static_assert(P::Cells == 35 && P::Columns == 7 && P::Marks == 30 && P::Runs == 5 && P::Ports == 3);
    bool AsThirty[30]{}, AsFive[5]{};
    for (int Id = 0; Id < P::Cells; ++Id)
    {
        assert(P::GroupForCell(Id, false) == 35);
        const int Group = P::GroupForCell(Id, true), Index = P::IndexInGroup(Id);
        const int Row = Id / 7, Column = Id % 7;
        if (Column == 6)
        {
            assert(Group == 5 && Index == Row && !AsFive[Index]);
            AsFive[Index] = true;
        }
        else
        {
            assert(Group == 30 && Index == Row * 6 + Column && !AsThirty[Index]);
            AsThirty[Index] = true;
        }
    }
    for (bool Seen : AsThirty) assert(Seen);
    for (bool Seen : AsFive) assert(Seen);
    assert(P::GroupForCell(-1, true) == -1 && P::GroupForCell(35, false) == -1 && P::IndexInGroup(35) == -1 && P::IndexInGroup(-1) == -1);

    // The signal: thirty marks in five runs of different lengths. In reply order the runs are 2, 4, 6, 8 and 10.
    int Sum = 0;
    bool Placed[5]{};
    for (int Run = 0; Run < P::Runs; ++Run)
    {
        assert(P::FirstMark(Run) == Sum);
        Sum += P::Length[Run];
        const int Place = P::Rank(Run);
        assert(Place >= 0 && Place < P::Runs && !Placed[Place] && P::RunForLamp(Place) == Run);
        Placed[Place] = true;
    }
    assert(Sum == P::Marks && P::RunForLamp(5) == -1);
    // Every mark belongs to one run, and the runs follow one another along the strip.
    int InRun[5]{};
    for (int Mark = 0; Mark < P::Marks; ++Mark)
    {
        const int Run = P::RunOfMark(Mark);
        assert(Run >= 0 && Run < P::Runs && Mark >= P::FirstMark(Run) && Mark < P::FirstMark(Run) + P::Length[Run]);
        ++InRun[Run];
    }
    for (int Run = 0; Run < P::Runs; ++Run) assert(InRun[Run] == P::Length[Run]);
    assert(P::RunOfMark(-1) == -1 && P::RunOfMark(30) == -1);
    for (int Lamp = 0; Lamp < P::Runs; ++Lamp) assert(P::Length[P::RunForLamp(Lamp)] == 2 * (Lamp + 1));
    // The strip does not show them in that order, or there would be nothing to choose.
    assert(P::Rank(0) != 0 && P::Rank(4) != 4);
    // Exactly one port has a lamp for every run; one has too few and one too many.
    int Matching = 0, Fewer = 0, More = 0;
    for (int Port = 0; Port < P::Ports; ++Port)
    {
        Matching += P::PortLamps[Port] == P::Runs;
        Fewer += P::PortLamps[Port] < P::Runs;
        More += P::PortLamps[Port] > P::Runs;
    }
    assert(Matching == 1 && Fewer == 1 && More == 1 && P::PortLamps[P::MatchingPort()] == 5);
    static_assert(P::PortFor(A::PortTop) == 0 && P::PortFor(A::PortBottom) == 2 && P::RunFor(A::RunA) == 0 && P::RunFor(A::RunE) == 4);
    static_assert(P::IsPort(A::PortMiddle) && !P::IsPort(A::RunA) && P::IsRun(A::RunC) && !P::IsRun(A::TakeBack) && !P::IsRun(A::PortBottom));

    const A PortActions[] = {A::PortTop, A::PortMiddle, A::PortBottom};
    const A RunActions[] = {A::RunA, A::RunB, A::RunC, A::RunD, A::RunE};

    {
        // Nothing moves before the chapter is unlocked and begun.
        P Locked;
        assert(!Locked.Can(A::Begin, false) && !Locked.Use(A::Begin, false) && !Locked.Use(A::Regroup, true) && !Locked.Use(A::PortBottom, true));
        assert(Locked.Use(A::Begin, true) && !Locked.Can(A::Begin, true) && Locked.Refused() == R::None && Locked.Lit() == -1);
    }

    // The port can be found before the split, as the roster tells it, or after it.
    for (int Order = 0; Order < 2; ++Order)
    {
        P Q;
        assert(Q.Use(A::Begin, true));
        // Whole, Thirty-Five lights no run, takes nothing back and has nothing to play.
        for (A Run : RunActions) assert(!Q.Can(Run, true));
        assert(!Q.Can(A::TakeBack, true) && !Q.Can(A::Play, true) && Q.MarksAnswered() == 0);
        if (Order == 1)
        {
            assert(Q.Use(A::Regroup, true) && Q.Split);
            // Thirty can light every run to count it, but Five's lamps are dark until the port is found.
            for (int Run = 0; Run < P::Runs; ++Run)
            {
                const auto Before = Q.Encode();
                assert(Q.Use(RunActions[Run], true) && Q.Refused() == R::Dark && Q.Lit() == Run && Q.Encode() == Before && Q.Answered == 0);
            }
        }
        // The port with three lamps is too few and the one with six too many; each is ruled out once.
        assert(Q.Use(A::PortTop, true) && Q.Refused() == R::Few && Q.Ruled[0] && !Q.Found && !Q.Can(A::PortTop, true));
        assert(Q.Use(A::PortMiddle, true) && Q.Refused() == R::Many && Q.Ruled[1] && !Q.Found && !Q.Can(A::PortMiddle, true));
        assert(Q.Can(A::PortBottom, true) && Q.Use(A::PortBottom, true) && Q.Found && Q.Refused() == R::None && !Q.Ruled[2]);
        for (A Port : PortActions) assert(!Q.Can(Port, true));
        if (Order == 0)
        {
            for (A Run : RunActions) assert(!Q.Can(Run, true));
            assert(Q.Use(A::Regroup, true) && Q.Split);
        }
        for (A Run : RunActions) assert(Q.Can(Run, true));
        // The longest run first: refused, and nothing changes.
        auto Before = Q.Encode();
        assert(Q.Use(A::RunC, true) && Q.Refused() == R::Longer && Q.Lit() == 2 && Q.Answered == 0 && Q.Encode() == Before);
        // The run of two is the shortest: the first lamp.
        assert(Q.Use(A::RunB, true) && Q.Refused() == R::None && Q.Lit() == 1 && Q.Answered == 1 && Q.HasLamp(1) && !Q.Can(A::RunB, true));
        assert(Q.MarksAnswered() == 2);
        // Six is not next while four still waits.
        Before = Q.Encode();
        assert(Q.Use(A::RunA, true) && Q.Refused() == R::Longer && Q.Encode() == Before);
        assert(Q.Use(A::RunD, true) && Q.Answered == 2 && Q.MarksAnswered() == 6);
        // The last lamp comes back, and its run waits again.
        assert(Q.Can(A::TakeBack, true) && Q.Use(A::TakeBack, true) && Q.Answered == 1 && Q.Can(A::RunD, true) && !Q.HasLamp(3) && Q.Lit() == -1);
        assert(Q.Use(A::RunD, true) && Q.Use(A::RunA, true) && Q.MarksAnswered() == 12 && Q.Use(A::RunE, true) && Q.MarksAnswered() == 20);
        // The reply is not accepted, and cannot be played, with a run still unanswered.
        assert(!Q.Accepted() && Q.Use(A::Regroup, true) && !Q.Can(A::Play, true) && Q.Use(A::Regroup, true));
        assert(Q.Use(A::RunC, true) && Q.Answered == 5 && Q.Accepted() && Q.MarksAnswered() == 30 && !Q.Complete());
        for (A Run : RunActions) assert(!Q.Can(Run, true));
        // Only Thirty-Five, whole again, plays the reply.
        assert(!Q.Can(A::Play, true) && Q.Can(A::TakeBack, true));
        assert(Q.Use(A::Regroup, true) && !Q.Split && !Q.Can(A::TakeBack, true) && Q.Can(A::Play, true));
        assert(Q.Use(A::Play, true) && Q.Played && Q.Complete());
        // The reply is kept: it can be played again, and no lamp comes back.
        assert(Q.Can(A::Play, true) && Q.Use(A::Play, true) && Q.Use(A::Regroup, true) && !Q.Can(A::TakeBack, true) && Q.Complete());
        for (A Run : RunActions) assert(!Q.Can(Run, true));
        P Read;
        assert(P::Decode(Q.Encode(), Read) && Read.Complete() && Read.Split && Read.Ruled[0] && Read.Ruled[1] && Read.Refused() == R::None);
    }

    {
        // The scripted review's fourteen beats, and the list that seeds a complete save for a later chapter's review,
        // are replayed here, so that a change to the rules cannot leave either of them behind.
        const A Review[] = {A::Regroup, A::RunA, A::PortTop, A::PortBottom, A::RunA, A::RunB, A::RunD, A::TakeBack, A::RunD, A::RunA,
            A::RunE, A::RunC, A::Regroup, A::Play};
        const R Expect[] = {R::None, R::Dark, R::Few, R::None, R::Longer, R::None, R::None, R::None, R::None, R::None,
            R::None, R::None, R::None, R::None};
        P T;
        assert(T.Use(A::Begin, true));
        int Beat = 0;
        for (const A Step : Review)
        {
            assert(T.Can(Step, true) && T.Use(Step, true) && T.Refused() == Expect[Beat]);
            ++Beat;
        }
        assert(Beat == 14 && T.Complete() && !T.Split && T.Ruled[0] && !T.Ruled[1] && T.MarksAnswered() == 30);
        const A Seed[] = {A::Begin, A::PortBottom, A::Regroup, A::RunB, A::RunD, A::RunA, A::RunE, A::RunC, A::Regroup, A::Play};
        P Seeded, Read;
        for (const A Step : Seed) assert(Seeded.Use(Step, true) && Seeded.Refused() == R::None);
        assert(Seeded.Complete() && !Seeded.Split && P::Decode(Seeded.Encode(), Read) && Read.Complete() && Read.Answered == 5);
    }

    // Every reachable state survives the save record. The refusal and the run Thirty lit are part of the
    // state but not of the save.
    std::set<std::tuple<P::FRecord, int, int>> Reached;
    std::set<P::FRecord> Saves;
    std::vector<P> Frontier{P{}};
    int Finished = 0, Refusals[5]{};
    while (!Frontier.empty())
    {
        const P State = Frontier.back();
        Frontier.pop_back();
        if (!Reached.insert({State.Encode(), int(State.Refused()), State.Lit()}).second) continue;
        Saves.insert(State.Encode());
        P Copy;
        assert(P::Decode(State.Encode(), Copy) && Copy.Encode() == State.Encode() && Copy.Refused() == R::None && Copy.Lit() == -1);
        // Lamps need the found port, the lit lamps always answer 2, 4, 6, 8, 10 in that order, and the
        // matching port is never ruled out.
        assert(State.Answered >= 0 && State.Answered <= P::Runs && (State.Answered == 0 || State.Found) && !State.Ruled[P::MatchingPort()]);
        assert(State.MarksAnswered() == State.Answered * (State.Answered + 1));
        for (int Run = 0; Run < P::Runs; ++Run) assert(State.HasLamp(Run) == (P::Length[Run] <= 2 * State.Answered));
        assert(!State.Played || State.Accepted());
        assert(State.Complete() == State.Played);
        Finished += State.Complete() ? 1 : 0;
        ++Refusals[int(State.Refused())];
        for (int Act = 0; Act <= int(A::Back); ++Act)
        {
            P Next = State;
            if (!Next.Use(A(Act), true))
            {
                assert(Next.Encode() == State.Encode() && Next.Refused() == State.Refused() && Next.Lit() == State.Lit());
                continue;
            }
            // The port is found only by the scanner at the port with five lamps, and stays found.
            if (Next.Found != State.Found) assert(Next.Found && A(Act) == A::PortBottom);
            // A port is ruled out only by trying it, with the reason that fits its lamps, and stays ruled out.
            for (int Port = 0; Port < P::Ports; ++Port)
                if (Next.Ruled[Port] != State.Ruled[Port])
                    assert(Next.Ruled[Port] && P::IsPort(A(Act)) && P::PortFor(A(Act)) == Port && !State.Found &&
                        Next.Refused() == (P::PortLamps[Port] < P::Runs ? R::Few : R::Many));
            // A lamp is lit only by Thirty and Five apart, for the shortest run still waiting; it comes back
            // only by taking it back, one at a time, before the reply is played.
            if (Next.Answered > State.Answered)
                assert(Next.Answered == State.Answered + 1 && P::IsRun(A(Act)) && State.Split && State.Found &&
                    P::Rank(P::RunFor(A(Act))) == State.Answered && Next.Refused() == R::None && Next.Lit() == P::RunFor(A(Act)));
            if (Next.Answered < State.Answered)
                assert(Next.Answered == State.Answered - 1 && A(Act) == A::TakeBack && State.Split && !State.Played);
            // A run lit in the dark, or one longer than a run still waiting, changes nothing that is saved.
            if (Next.Refused() == R::Dark || Next.Refused() == R::Longer)
                assert(Next.Encode() == State.Encode() && P::IsRun(A(Act)) && Next.Lit() == P::RunFor(A(Act)) &&
                    (Next.Refused() == R::Dark) == !State.Found);
            if (Next.Refused() == R::Longer) assert(P::Rank(Next.Lit()) > State.Answered);
            // Only the whole Thirty-Five plays, and only an accepted reply; a finished mission stays finished.
            if (Next.Played != State.Played) assert(Next.Played && A(Act) == A::Play && !State.Split && State.Accepted());
            if (State.Complete()) assert(Next.Complete());
            Frontier.push_back(Next);
        }
    }
    // Every kind of refusal is met somewhere, and the finished mission is reachable.
    for (int Why = 0; Why < 5; ++Why) assert(Refusals[Why] > 0);
    assert(Saves.size() == 128 && Reached.size() > Saves.size() && Finished > 0);
    // The loader accepts exactly the saves that play can reach: no record outside them decodes.
    std::size_t Accepted = 0;
    for (int Flags = 0; Flags < 256; ++Flags)
        for (int Lamps = 0; Lamps < 8; ++Lamps)
        {
            const P::FRecord Record{'T', 'F', 1, std::uint8_t(Flags), std::uint8_t(Lamps)};
            P Loaded;
            if (!P::Decode(Record, Loaded)) continue;
            assert(Saves.count(Record) == 1 && Loaded.Encode() == Record);
            ++Accepted;
        }
    assert(Accepted == Saves.size());
    P Fresh, Read;
    assert(P::Decode(Fresh.Encode(), Read) && !Read.Active && !Read.Split && !Read.Found && Read.Answered == 0);
    P::FRecord Wrong = Fresh.Encode();
    Wrong[2] = 2;
    assert(!P::Decode(Wrong, Read));
    std::printf("Thirty-Five signal: thirty marks in five runs, the five-lamp port alone matches, runs answered only from shortest to longest, last lamp taken back, review and seed replayed, %zu save states (%zu with refusals) passed.\n",
        Saves.size(), Reached.size());
    return 0;
}
