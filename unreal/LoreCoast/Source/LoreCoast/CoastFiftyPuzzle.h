#pragma once

#include <array>
#include <cstdint>

// Fifty and the postcard you can walk through, the last main mission of the
// coast story. Fifty splits into two Twenty-Fives, one for the paper-screen
// mark and one for the listening-platform mark. At the paper screen the
// Explorer performs the fold-and-shadow sequence in five counted steps. On
// the listening platform the Navigator arranges the harbor reply: five cues,
// each used once, in any order. Neither project touches the other, and both
// stay open to change. Rejoined around both finished projects, Fifty plays the
// closing phrase on guitar, ten notes for ten columns of five: 25 + 25 = 50.
struct FCoastFiftyPuzzle
{
    // The Navigator's five cues for the harbor reply.
    enum class ECue : std::uint8_t { None, Knock, Slap, Horn, Bell, Gull };
    enum class EAction { Begin, Regroup, Step, StepBack, Knock, Slap, Horn, Bell, Gull, TakeBack, Closing, Back };
    using FRecord = std::array<std::uint8_t, 12>;
    static constexpr int Cells = 50, Columns = 10, Group = 25, Steps = 5, Cues = 5, Notes = 10;
    using FReply = std::array<ECue, Cues>;

    bool Active = false, Split = false, Closed = false;
    int Folded = 0;     // steps of the fold-and-shadow sequence performed at the paper screen, 0 to 5
    FReply Reply{};     // the harbor reply in the Navigator's order, filled from the front

    // Fifty stands ten cells wide and five tall. The left five columns leave as the paper screen's
    // Twenty-Five (0) and the right five as the listening platform's (1), each in Twenty-Five's order.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : (Id % Columns) / 5; }
    static constexpr int IndexInGroup(int Id) { return Id < 0 || Id >= Cells ? -1 : (Id / Columns) * 5 + Id % 5; }
    static constexpr ECue CueFor(EAction A)
    {
        return A == EAction::Knock ? ECue::Knock : A == EAction::Slap ? ECue::Slap : A == EAction::Horn ? ECue::Horn :
            A == EAction::Bell ? ECue::Bell : A == EAction::Gull ? ECue::Gull : ECue::None;
    }

    int Placed() const
    {
        int N = 0;
        while (N < Cues && Reply[N] != ECue::None) ++N;
        return N;
    }
    bool Used(ECue C) const
    {
        for (const ECue R : Reply) if (R == C) return true;
        return false;
    }
    bool Performed() const { return Folded == Steps; }
    bool Arranged() const { return Placed() == Cues; }
    // Parts of the performance that are ready, of ten: the screen's steps and the reply's cues.
    int Parts() const { return Folded + Placed(); }
    bool Ready() const { return Performed() && Arranged(); }
    // The first whole performance is kept even when a project is changed afterwards.
    bool Complete() const { return Closed; }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        case EAction::Regroup: case EAction::Back: return true;
        // Whole, Fifty has no free hands: both projects need the split. Every step can be undone.
        case EAction::Step: return Split && Folded < Steps;
        case EAction::StepBack: return Split && Folded > 0;
        // Five cues for five places: each is used once, so a cue already in the reply is refused.
        case EAction::Knock: case EAction::Slap: case EAction::Horn: case EAction::Bell: case EAction::Gull:
            return Split && !Used(CueFor(A));
        case EAction::TakeBack: return Split && Placed() > 0;
        // Only the whole Fifty plays the closing phrase, around two finished projects.
        case EAction::Closing: return !Split && Ready();
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        case EAction::Regroup: Split = !Split; break;
        case EAction::Step: ++Folded; break;
        case EAction::StepBack: --Folded; break;
        case EAction::Knock: case EAction::Slap: case EAction::Horn: case EAction::Bell: case EAction::Gull:
            Reply[Placed()] = CueFor(A);
            break;
        case EAction::TakeBack: Reply[Placed() - 1] = ECue::None; break;
        case EAction::Closing: Closed = true; break;
        case EAction::Back: Active = false; break;
        }
        return true;
    }

    FRecord Encode() const
    {
        FRecord Bytes{'F', 'P', 1, std::uint8_t(Active | (Split << 1) | (Closed << 2)), std::uint8_t(Folded)};
        for (int K = 0; K < Cues; ++K) Bytes[5 + K] = static_cast<std::uint8_t>(Reply[K]);
        return Bytes;
    }
    static bool Decode(const FRecord& Bytes, FCoastFiftyPuzzle& Out)
    {
        if (Bytes[0] != 'F' || Bytes[1] != 'P' || Bytes[2] != 1 || Bytes[3] > 7 || Bytes[4] > Steps || Bytes[10] != 0 || Bytes[11] != 0)
            return false;
        FCoastFiftyPuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.Closed = F & 4;
        Read.Folded = Bytes[4];
        unsigned Seen = 0;
        bool Ended = false;
        for (int K = 0; K < Cues; ++K)
        {
            const int C = Bytes[5 + K];
            if (C > Cues) return false;
            // The reply fills from the front, and no cue is in it twice.
            if (C == 0) { Ended = true; continue; }
            if (Ended || (Seen & (1u << C))) return false;
            Seen |= 1u << C;
            Read.Reply[K] = static_cast<ECue>(C);
        }
        Out = Read;
        return true;
    }
};
