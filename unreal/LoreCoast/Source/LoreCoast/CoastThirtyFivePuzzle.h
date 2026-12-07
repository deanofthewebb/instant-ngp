#pragma once

#include <array>
#include <cstdint>

// Thirty-Five and the inlet's answer. The inlet's signal is kept on a strip of
// thirty marks in five runs: 6, 2, 10, 4 and 8. A blue scanning numeral, who
// has no cells of his own, carries its trace to three instrument ports with
// three, six and five lamps. Only the port with a lamp for every run matches;
// a port that does not is ruled out with a hint. Thirty-Five splits into
// Thirty, who has a cell for every mark and works the strip, and the returning
// Five, who has a cell for every reply lamp. Thirty lights a run, and Five
// answers it with the next lamp. The reply is accepted only from the shortest
// run to the longest, 2 + 4 + 6 + 8 + 10 = 30: a longer run is refused while a
// shorter one still waits, and the last lamp can be taken back. Rejoined,
// Thirty-Five plays the reply across the inlet.
struct FCoastThirtyFivePuzzle
{
    // Why the last try was turned down: a port with too few or too many lamps, a run lit while the
    // reply lamps are still dark, or a run that is longer than one still waiting.
    enum class ERefusal : std::uint8_t { None, Few, Many, Dark, Longer };
    enum class EAction { Begin, Regroup, PortTop, PortMiddle, PortBottom, RunA, RunB, RunC, RunD, RunE, TakeBack, Play, Back };
    using FRecord = std::array<std::uint8_t, 5>;
    static constexpr int Cells = 35, Columns = 7, Marks = 30, Runs = 5, Ports = 3;
    // The signal as the strip shows it, run by run from the left: thirty marks.
    static constexpr std::array<int, Runs> Length{6, 2, 10, 4, 8};
    // The lamps at each instrument port, from the top.
    static constexpr std::array<int, Ports> PortLamps{3, 6, 5};

    bool Active = false, Split = false, Found = false, Played = false;
    std::array<bool, Ports> Ruled{false, false, false};   // ports the scanner has ruled out
    int Answered = 0;                                     // reply lamps lit: lamp K answers the K-th shortest run

    // Thirty-Five stands seven columns wide and five tall. The left six columns leave as Thirty, in
    // Thirty's own reading order, and the right column as Five, who counts up her column.
    static constexpr int GroupForCell(int Id, bool Apart)
    {
        return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : Id % Columns == Columns - 1 ? 5 : 30;
    }
    static constexpr int IndexInGroup(int Id)
    {
        return Id < 0 || Id >= Cells ? -1 : Id % Columns == Columns - 1 ? Id / Columns : (Id / Columns) * (Columns - 1) + Id % Columns;
    }
    static constexpr bool IsPort(EAction A) { return A == EAction::PortTop || A == EAction::PortMiddle || A == EAction::PortBottom; }
    static constexpr int PortFor(EAction A) { return int(A) - int(EAction::PortTop); }
    static constexpr bool IsRun(EAction A) { return int(A) >= int(EAction::RunA) && int(A) <= int(EAction::RunE); }
    static constexpr int RunFor(EAction A) { return int(A) - int(EAction::RunA); }
    // A run's place in the reply: how many runs are shorter than it.
    static constexpr int Rank(int Run)
    {
        int Shorter = 0;
        for (int Other = 0; Other < Runs; ++Other) Shorter += Length[Other] < Length[Run] ? 1 : 0;
        return Shorter;
    }
    // The run that a reply lamp answers, lamps counted from 0.
    static constexpr int RunForLamp(int Lamp)
    {
        for (int Run = 0; Run < Runs; ++Run) if (Rank(Run) == Lamp) return Run;
        return -1;
    }
    // A run's first mark on the strip, marks counted from 0 at the left.
    static constexpr int FirstMark(int Run)
    {
        int At = 0;
        for (int Before = 0; Before < Run; ++Before) At += Length[Before];
        return At;
    }
    // The run a mark belongs to.
    static constexpr int RunOfMark(int Mark)
    {
        if (Mark < 0) return -1;
        for (int Run = 0; Run < Runs; ++Run) if (Mark < FirstMark(Run) + Length[Run]) return Run;
        return -1;
    }
    static constexpr int MatchingPort()
    {
        for (int Port = 0; Port < Ports; ++Port) if (PortLamps[Port] == Runs) return Port;
        return -1;
    }

    bool HasLamp(int Run) const { return Rank(Run) < Answered; }
    // Marks of the signal that the lit lamps answer.
    int MarksAnswered() const
    {
        int Sum = 0;
        for (int Lamp = 0; Lamp < Answered; ++Lamp) Sum += Length[RunForLamp(Lamp)];
        return Sum;
    }
    bool Accepted() const { return Found && Answered == Runs; }
    // Why the last try was refused, and the run Thirty lit last (or -1), for the hint; neither is saved.
    ERefusal Refused() const { return Why; }
    int Lit() const { return Shown; }
    bool Complete() const { return Accepted() && Played; }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        // The scanner looks at ports until it finds the match; a port it has ruled out is not asked again.
        case EAction::PortTop: case EAction::PortMiddle: case EAction::PortBottom: return !Found && !Ruled[PortFor(A)];
        // Thirty lights any run that has no lamp yet.
        case EAction::RunA: case EAction::RunB: case EAction::RunC: case EAction::RunD: case EAction::RunE:
            return Split && !HasLamp(RunFor(A));
        // Five takes her last lamp back until the reply has crossed the inlet.
        case EAction::TakeBack: return Split && Answered > 0 && !Played;
        case EAction::Play: return !Split && Accepted();
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        Why = ERefusal::None;
        Shown = -1;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        case EAction::Regroup: Split = !Split; break;
        case EAction::PortTop: case EAction::PortMiddle: case EAction::PortBottom:
        {
            // One lamp for every run: fewer leave runs unanswered, more leave lamps with nothing to answer.
            const int Port = PortFor(A);
            if (PortLamps[Port] == Runs) Found = true;
            else { Ruled[Port] = true; Why = PortLamps[Port] < Runs ? ERefusal::Few : ERefusal::Many; }
            break;
        }
        case EAction::RunA: case EAction::RunB: case EAction::RunC: case EAction::RunD: case EAction::RunE:
        {
            const int Run = RunFor(A);
            Shown = Run;
            // Five answers only at the port's lamps, and only the shortest run that still waits.
            if (!Found) Why = ERefusal::Dark;
            else if (Rank(Run) == Answered) ++Answered;
            else Why = ERefusal::Longer;
            break;
        }
        case EAction::TakeBack: --Answered; break;
        case EAction::Play: Played = true; break;
        case EAction::Back: Active = false; break;
        }
        return true;
    }

    FRecord Encode() const
    {
        return {'T', 'F', 1,
            std::uint8_t(Active | (Split << 1) | (Found << 2) | (Played << 3) | (Ruled[0] << 4) | (Ruled[1] << 5) | (Ruled[2] << 6)),
            std::uint8_t(Answered)};
    }
    static bool Decode(const FRecord& Bytes, FCoastThirtyFivePuzzle& Out)
    {
        if (Bytes[0] != 'T' || Bytes[1] != 'F' || Bytes[2] != 1 || Bytes[3] > 127 || Bytes[4] > Runs) return false;
        FCoastThirtyFivePuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.Found = F & 4; Read.Played = F & 8;
        Read.Ruled = {(F & 16) != 0, (F & 32) != 0, (F & 64) != 0};
        Read.Answered = Bytes[4];
        // The matching port is never ruled out, a lamp needs the found port, and the reply is played only whole.
        if (Read.Ruled[MatchingPort()]) return false;
        if ((Read.Answered > 0 && !Read.Found) || (Read.Played && !Read.Accepted())) return false;
        Out = Read;
        return true;
    }

private:
    ERefusal Why = ERefusal::None;
    int Shown = -1;
};
