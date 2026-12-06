#include "../Source/LoreCoast/CoastQuayScore.h"
#include <cassert>
#include <cstdio>

using Score = FCoastQuayScore;
using Maker = Score::EMaker;

int main()
{
    Score Game;
    assert(!Game.Keep() && !Game.ChangeMaker(Maker::Mix));
    for (int MakerIndex : {0,1})
    {
        for (int Mask=0; Mask<16; ++Mask)
        {
            Score Trial;
            Trial.ChangeMaker(static_cast<Maker>(MakerIndex));
            for (int I=0; I<4; ++I) if (Mask & (1<<I)) Trial.ToggleSeam(I);
            const int Count=Trial.Draft.Count();
            assert(Trial.Draft.Valid() && Trial.Keep()==(Count==2+MakerIndex));
            for (int Selected=1; Selected<Count; ++Selected)
            {
                Trial.Selected=Selected;
                const auto Old=Trial.Draft;
                assert(Trial.MoveEarlier());
                assert(Trial.Draft.Valid() && Trial.Draft.Count()==Count);
                for (auto Id : Old.Ids)
                {
                    const int From=std::find(Old.Ids.begin(),Old.Ids.end(),Id)-Old.Ids.begin();
                    const int To=std::find(Trial.Draft.Ids.begin(),Trial.Draft.Ids.end(),Id)-Trial.Draft.Ids.begin();
                    const int P=Old.PhraseAt(From);
                    assert(Trial.Draft.PhraseAt(To)==(P==Selected ? P-1 : P==Selected-1 ? P+1 : P));
                }
            }
        }
    }
    for (bool SoundFirst : {false,true})
    {
        Score Visit;
        Visit.AtBench=true;
        for (int Pass=0; Pass<2; ++Pass)
        {
            const bool IsSound=(Pass==0)==SoundFirst;
            const Maker Who=IsSound ? Maker::Sound : Maker::Paper;
            Visit.ChangeMaker(Who);
            Visit.Draft.Cuts=IsSound ? 10 : 2; // 2|2|1 or 2|3
            Visit.Draft.Pause=Pass;
            assert(Visit.Keep());
            Visit.Selected=1;
            Visit.MoveEarlier();
            auto Saved=Visit.Encode();
            auto* File=std::tmpfile();
            assert(File && std::fwrite(Saved.data(),1,Saved.size(),File)==Saved.size());
            std::rewind(File);
            Score::FRecord FromDisk{};
            assert(std::fread(FromDisk.data(),1,FromDisk.size(),File)==FromDisk.size());
            assert(std::fclose(File)==0);
            Score Reopened;
            assert(Score::Decode(FromDisk,Reopened) && Reopened.Encode()==Saved);
            assert(Reopened.Kept[static_cast<int>(Who)].Ids[0]==0 && Reopened.Draft.Ids[0]!=0);
            Visit=Reopened;
            Visit.Draft=Score::FTake{};
            Visit.Selected=0;
        }
        assert(Visit.BothMade() && Visit.ChangeMaker(Maker::Mix) && Visit.Keep());
        const auto Good=Visit.Encode();
        for (int I : {0,1,2,3,4,5,6,7,12,13})
        {
            auto Bad=Good; Bad[I]=255;
            assert(!Score::Decode(Bad,Visit) && Visit.Encode()==Good);
        }
    }
    std::puts("Quay workshop: 16 partitions, both makers, stable IDs, phrase order, kept takes and reopen passed.");
}
