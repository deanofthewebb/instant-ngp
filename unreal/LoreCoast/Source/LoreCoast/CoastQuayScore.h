#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

// The five original berth IDs move with their phrase. A boundary after a cell
// changes who plays together. A saved take is a score and owns no live cells.
struct FCoastQuayScore
{
    using Byte = std::uint8_t;
    enum class EMaker : Byte { Paper, Sound, Mix };
    struct FTake
    {
        std::array<Byte, 5> Ids{0,1,2,3,4};
        Byte Cuts = 0;  // bit N means separate positions N and N+1
        Byte Pause = 1; // short, medium, long

        bool Valid() const
        {
            unsigned Seen = 0;
            for (Byte Id : Ids)
            {
                if (Id >= 5 || (Seen & (1u << Id))) return false;
                Seen |= 1u << Id;
            }
            return Seen == 31 && Cuts < 16 && Pause < 3;
        }
        int PhraseAt(int Position) const
        {
            int Phrase = 0;
            for (int I = 0; I < Position; ++I) Phrase += (Cuts >> I) & 1;
            return Phrase;
        }
        int Count() const { return 1 + PhraseAt(4); }
        int Length(int Phrase) const
        {
            int N = 0;
            for (int I=0; I<5; ++I) if (PhraseAt(I)==Phrase) ++N;
            return N;
        }
        void MoveEarlier(int Phrase)
        {
            const int N = Length(Phrase), Previous = Length(Phrase-1);
            int After = 5;
            while (PhraseAt(After-1)>Phrase) --After;
            std::rotate(Ids.begin()+After-N-Previous, Ids.begin()+After-N, Ids.begin()+After);
            // Replace the old shared seam, preserving the other boundaries.
            Cuts ^= 1u << (After-N-1);
            Cuts |= 1u << (After-Previous-1);
        }
    };

    EMaker Maker = EMaker::Paper;
    FTake Draft;
    std::array<FTake,3> Kept{};
    Byte Saved = 0, Selected = 0;
    bool AtBench = false;

    bool Has(EMaker Which) const { return (Saved & (1u<<static_cast<int>(Which))) != 0; }
    bool BothMade() const { return (Saved & 3) == 3; }
    bool Fits(const FTake& Take, EMaker Which) const
    {
        return Which == EMaker::Mix ? BothMade() : Take.Count() == (Which == EMaker::Paper ? 2 : 3);
    }
    bool Keep()
    {
        if (!Fits(Draft,Maker)) return false;
        Kept[static_cast<int>(Maker)] = Draft;
        Saved |= 1u << static_cast<int>(Maker);
        return true;
    }
    bool ChangeMaker(EMaker Which)
    {
        if (Which==EMaker::Mix && !BothMade()) return false;
        Maker=Which;
        return true;
    }
    void ToggleSeam(int I)
    {
        if (I<0 || I>=4) return;
        Draft.Cuts ^= 1u << I;
        Selected = static_cast<Byte>(Draft.PhraseAt(I));
    }
    void SelectNext() { Selected = static_cast<Byte>((Selected+1)%Draft.Count()); }
    bool MoveEarlier()
    {
        if (!Selected) return false;
        Draft.MoveEarlier(Selected--);
        return true;
    }
    using FRecord = std::array<Byte,35>;
    FRecord Encode() const
    {
        FRecord Data{'Q','Y',1,static_cast<Byte>(AtBench),static_cast<Byte>(Maker),Selected,Saved};
        int Offset=7;
        auto Write = [&](const FTake& T)
        {
            for (auto Id : T.Ids) Data[Offset++]=Id;
            Data[Offset++]=T.Cuts; Data[Offset++]=T.Pause;
        };
        Write(Draft);
        for (const auto& T : Kept) Write(T);
        return Data;
    }
    static bool Decode(const FRecord& Data,FCoastQuayScore& Out)
    {
        if (Data[0]!='Q' || Data[1]!='Y' || Data[2]!=1 || Data[3]>1 || Data[4]>2 || Data[6]>7)
            return false;
        FCoastQuayScore Candidate;
        Candidate.AtBench=Data[3]!=0;
        Candidate.Maker=static_cast<EMaker>(Data[4]);
        Candidate.Selected=Data[5];
        Candidate.Saved=Data[6];
        int Offset=7;
        auto Read = [&](FTake& T)
        {
            for (auto& Id : T.Ids) Id=Data[Offset++];
            T.Cuts=Data[Offset++]; T.Pause=Data[Offset++];
            return T.Valid();
        };
        if (!Read(Candidate.Draft) || Candidate.Selected>=Candidate.Draft.Count()) return false;
        if ((Candidate.Maker==EMaker::Mix || Candidate.Has(EMaker::Mix)) && !Candidate.BothMade()) return false;
        for (int I=0; I<3; ++I)
        {
            const auto Which=static_cast<EMaker>(I);
            auto& T=Candidate.Kept[I];
            if (!Read(T) || (Candidate.Has(Which) && !Candidate.Fits(T,Which))) return false;
        }
        Out=Candidate;
        return true;
    }
};
