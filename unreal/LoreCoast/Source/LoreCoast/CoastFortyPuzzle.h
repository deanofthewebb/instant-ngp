#pragma once

#include <array>
#include <cstdint>

// Forty and the festival pavilion, which has a door on each side. Forty splits
// into two Twenties, one for each door. From its own door each Twenty rehearses
// a different opening of twenty cues, five at a time: four fives make twenty.
// The two openings run toward a join in the middle, and the join holds only
// when both have reached it, twenty cues and twenty cues. It is tested from
// both doors; a test made too early is refused, and nothing is lost. Rejoined,
// Forty plays the whole show, all forty cues. Either opening can begin tonight,
// and choosing one never deletes the other.
struct FCoastFortyPuzzle
{
    enum class EAction { Begin, Regroup, PaperDoor, SoundDoor, RehearsePaper, RehearseSound, RewindPaper, RewindSound,
        TestPaper, TestSound, Choose, Play, Back };
    using FRecord = std::array<std::uint8_t, 8>;
    static constexpr int Cells = 40, Group = 20, Fives = 4, CuesPerFive = 5, Cues = Fives * CuesPerFive, Show = 2 * Cues, Notes = 5;

    bool Active = false, Split = false;
    std::array<bool, 2> AtDoor{false, false};   // a Twenty stands at the paper door (0) or the sound door (1)
    std::array<int, 2> Rehearsed{0, 0};         // fives of cues rehearsed in each opening, 0 to 4
    std::array<bool, 2> Held{false, false};     // the join has held when tested from that door
    int Opener = 0;                             // the opening that begins tonight: 0 paper, 1 sound
    unsigned Played = 0;                        // one bit for each opening that has begun a whole show

    // Forty stands eight cells wide and five tall. The left four columns leave as the paper
    // door's Twenty and the right four as the sound door's Twenty, each in Twenty's reading order.
    static constexpr int GroupForCell(int Id, bool Apart) { return Id < 0 || Id >= Cells ? -1 : !Apart ? Cells : (Id % 8) / 4; }
    static constexpr int IndexInGroup(int Id) { return Id < 0 || Id >= Cells ? -1 : (Id / 8) * 4 + Id % 4; }

    // Each cue sounds one of five lamp notes, 0 to 4. The paper opening climbs through them and the sound
    // opening comes down; each new five starts one note along, so every five of cues holds all five notes.
    static constexpr int Note(int Opening, int Cue)
    {
        const int Step = Cue % CuesPerFive, Five = Cue / CuesPerFive;
        return ((Opening == 0 ? Step : Notes - 1 - Step) + Five) % Notes;
    }
    // Beat B of the whole show, 0 to 39: tonight's opening sounds its twenty cues, then the other its twenty.
    static constexpr int OpeningAt(int Begins, int Beat) { return Beat < Cues ? Begins : 1 - Begins; }
    static constexpr int CueAt(int Beat) { return Beat % Cues; }

    int CuesReady(int Door) const { return Rehearsed[Door] * CuesPerFive; }
    bool Ready(int Door) const { return Rehearsed[Door] == Fives; }
    bool BothReady() const { return Ready(0) && Ready(1); }
    bool JoinHolds() const { return Held[0] && Held[1]; }
    bool Complete() const { return BothReady() && JoinHolds() && Played != 0; }
    // The last join test that was refused, for the hint: 0 none, 1 from the paper door, 2 from the sound door. Not saved.
    int RefusedTest() const { return Refused; }
    // The opening that stopped that test: the tested one if it is short of the join, else the other one. -1 for none.
    int ShortOpening() const { return Refused == 0 ? -1 : !Ready(Refused - 1) ? Refused - 1 : 2 - Refused; }

    bool Can(EAction A, bool Unlocked) const
    {
        if (A == EAction::Begin) return !Active && Unlocked;
        if (!Active) return false;
        switch (A)
        {
        // Tonight's opening can be changed at any time; the other opening is kept.
        case EAction::Regroup: case EAction::Back: case EAction::Choose: return true;
        case EAction::PaperDoor: case EAction::SoundDoor: return Split;
        // An opening is rehearsed from its own door, with a Twenty there, five cues at a time.
        case EAction::RehearsePaper: return Split && AtDoor[0] && Rehearsed[0] < Fives;
        case EAction::RehearseSound: return Split && AtDoor[1] && Rehearsed[1] < Fives;
        // A five can be taken back until the join has held; after that both openings stay whole.
        case EAction::RewindPaper: return Split && AtDoor[0] && Rehearsed[0] > 0 && !Held[0] && !Held[1];
        case EAction::RewindSound: return Split && AtDoor[1] && Rehearsed[1] > 0 && !Held[0] && !Held[1];
        // The join can be tried from a door as soon as that door has cues to run. It holds only with twenty on both sides.
        case EAction::TestPaper: return Split && AtDoor[0] && Rehearsed[0] > 0;
        case EAction::TestSound: return Split && AtDoor[1] && Rehearsed[1] > 0;
        // Only Forty plays the whole show, over a join that has held from both doors.
        case EAction::Play: return !Split && JoinHolds();
        default: return false;
        }
    }
    bool Use(EAction A, bool Unlocked)
    {
        if (!Can(A, Unlocked)) return false;
        Refused = 0;
        switch (A)
        {
        case EAction::Begin: Active = true; break;
        case EAction::Regroup: Split = !Split; AtDoor = {false, false}; break;
        case EAction::PaperDoor: AtDoor[0] = !AtDoor[0]; break;
        case EAction::SoundDoor: AtDoor[1] = !AtDoor[1]; break;
        case EAction::RehearsePaper: ++Rehearsed[0]; break;
        case EAction::RehearseSound: ++Rehearsed[1]; break;
        case EAction::RewindPaper: --Rehearsed[0]; break;
        case EAction::RewindSound: --Rehearsed[1]; break;
        case EAction::TestPaper: if (BothReady()) Held[0] = true; else Refused = 1; break;
        case EAction::TestSound: if (BothReady()) Held[1] = true; else Refused = 2; break;
        case EAction::Choose: Opener = 1 - Opener; break;
        case EAction::Play: Played |= 1u << Opener; break;
        case EAction::Back: Active = false; break;
        }
        return true;
    }

    FRecord Encode() const
    {
        return {'F', 'D', 1,
            std::uint8_t(Active | (Split << 1) | (AtDoor[0] << 2) | (AtDoor[1] << 3) | (Held[0] << 4) | (Held[1] << 5) | (Opener << 6)),
            std::uint8_t(Rehearsed[0]), std::uint8_t(Rehearsed[1]), std::uint8_t(Played), 0};
    }
    static bool Decode(const FRecord& Bytes, FCoastFortyPuzzle& Out)
    {
        if (Bytes[0] != 'F' || Bytes[1] != 'D' || Bytes[2] != 1 || Bytes[3] > 127 || Bytes[4] > Fives || Bytes[5] > Fives ||
            Bytes[6] > 3 || Bytes[7] != 0) return false;
        FCoastFortyPuzzle Read;
        const int F = Bytes[3];
        Read.Active = F & 1; Read.Split = F & 2; Read.AtDoor = {(F & 4) != 0, (F & 8) != 0};
        Read.Held = {(F & 16) != 0, (F & 32) != 0}; Read.Opener = (F >> 6) & 1;
        Read.Rehearsed = {Bytes[4], Bytes[5]}; Read.Played = Bytes[6];
        if (!Read.Split && (Read.AtDoor[0] || Read.AtDoor[1])) return false;
        // The join holds only between two whole openings, and the whole show needs it held from both doors.
        if ((Read.Held[0] || Read.Held[1]) && !Read.BothReady()) return false;
        if (Read.Played != 0 && !Read.JoinHolds()) return false;
        Out = Read;
        return true;
    }

private:
    int Refused = 0;
};
