#include "../Source/LoreCoast/CoastRoleProgress.h"
#include "../Source/LoreCoast/CoastCrewPuzzle.h"
#include <cassert>
#include <iostream>

using Chapter = FCoastRoleProgress::EChapter;

static void Resume(FCoastRoleProgress& Live)
{
    FCoastRoleProgress Restored;
    const auto Bytes = Live.Encode();
    assert(FCoastRoleProgress::Decode(Bytes, Restored));
    assert(Restored.Encode() == Bytes);
    Live = Restored;
}

static void FinishProject(FCoastRoleProgress& Story)
{
    while (Story.Chapter == Chapter::Discover)
    {
        assert(Story.Discover());
        Resume(Story);
    }
    assert(Story.Step() == Story.LastStep(Story.Lead));
}

int main()
{
    FCoastCrewPuzzle Crew;
    Crew.EarnShoreCrew();
    Crew.Board(0);
    Crew.Board(1);
    assert(Crew.WelcomeFive());
    const auto ExistingCrew = Crew.Encode();
    for (const auto Role : {ECoastSibling::Explorer,ECoastSibling::Navigator})
    {
        FCoastRoleProgress Story;
        Resume(Story);
        assert(!Story.Meet() && !Story.HandOver(true,true));
        assert(Story.Choose(Role) && !Story.Choose(Story.Partner()));
        assert(!Story.HandOver(true,true));
        FinishProject(Story);
        FCoastRoleProgress Deferred = Story;
        assert(Deferred.Meet());
        assert(Deferred.Call() && Deferred.HandOver(true,false));
        assert(Deferred.RevisitProject() && Deferred.Step()==0);
        FinishProject(Deferred);
        assert(Deferred.Meet());
        assert(Story.Call() && Story.HandOver(false,false));
        assert(Story.Lead != Role && Story.Step()==0);
        FinishProject(Story);
        assert(Story.Meet() && !Story.Meet() && !Story.HandOver(true,false));
        assert(Story.Call() && !Story.HandOver(false,false));
        Story.Offered=false;
        Resume(Story);
        assert(!Story.HandOver(true,false));
        assert(Story.Call() && Story.HandOver(true,false) && Story.Lead==Role);
        Story.Places[Story.Index()] = {-215,-659,true};
        Resume(Story);
        assert(Story.Places[Story.Index()].AtDock && Story.Places[Story.Index()].X == -215);
        assert(Story.HandOver(false,Crew.HasFive()) && Story.Lead!=Role);
        assert(Story.HandOver(false,Crew.HasFive()) && Story.Lead==Role);
        Resume(Story);
    }
    assert(Crew.Encode()==ExistingCrew);
    FCoastRoleProgress Out;
    auto Bytes=Out.Encode();
    Bytes[3]=8;
    assert(!FCoastRoleProgress::Decode(Bytes,Out));
    Bytes=Out.Encode(); Bytes[9]=1;
    assert(!FCoastRoleProgress::Decode(Bytes,Out));
    Bytes=Out.Encode(); Bytes[11]=255;
    assert(!FCoastRoleProgress::Decode(Bytes,Out));
    assert(Out.Chapter==Chapter::Choose);
    std::cout << "Both openings, deferred call, personal projects, position, mission takeover, Five and resume passed.\n";
}
