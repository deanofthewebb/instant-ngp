#include "CoastTwentyFivePanel.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastChapters.h"
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 25 through the same actions as the keys and buttons.
void ACoastTwentyFivePanel::Review(float Dt)
{
    using A=FCoastTwentyFivePuzzle::EAction;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("twenty-five splits into Twenty and Five: 20 + 5 = 25")},
        {A::Lay,TEXT("Twenty lays five tiles, one in every row")},
        {A::Lay,TEXT("ten tiles")},
        {A::Lay,TEXT("fifteen tiles")},
        {A::Lay,TEXT("twenty tiles: every place but the five windows")},
        {A::Ferry,TEXT("Explorer: the ferry's shadow in the first window")},
        {A::Attach,TEXT("Navigator: the first cue of the harbor phrase, and Five steps to the second window")},
        {A::Lantern,TEXT("a lantern's shadow in the second window")},
        {A::Attach,TEXT("the second cue")},
        {A::Gull,TEXT("a gull's shadow in the third window")},
        {A::Attach,TEXT("the third cue")},
        {A::Lantern,TEXT("a lantern's shadow in the fourth window")},
        {A::Attach,TEXT("the fourth cue")},
        {A::Ferry,TEXT("the ferry's shadow in the fifth window")},
        {A::Attach,TEXT("the fifth cue: twenty tiles and five windows")},
        {A::Regroup,TEXT("twenty-five rejoins and reads the panel row by row")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Twenty-Five panel review %s beats=%d tiles=%d windows=%d filled=%d played=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,Puzzle.TilesLaid(),Puzzle.DressedCount(),Puzzle.Filled(),
            int(Puzzle.Played),int(bArt),Why);
        bReview=false;
        if (Pass && CoastChapters::WantsNextReview(25) && MapRoom.IsValid())
        {
            Back();
            if (CoastChapters::EnterNext(25,*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>14.f) {Finish(false,TEXT("timed out"));return;}
    // Let the tiles land, the friends arrive and the panel finish playing before the next choice.
    if (ReviewTime<1.1f || Busy>0.f || PlayClock>=0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=25) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // What is on screen must be what the rules say: every tile, every shadow, every cue and the marker.
    auto Mismatch=[&]() -> const TCHAR*
    {
        TSet<FIntVector> Spots;
        const auto Spot=[](const FVector& At){return FIntVector(FMath::RoundToInt(float(At.X)),0,FMath::RoundToInt(float(At.Z)));};
        for (int W=0;W<5;++W)
        {
            Spots.Add(Spot(Pane[W]->GetRelativeLocation()));
            for (int K=0;K<3;++K)
                if (Shade[W][K]->IsVisible()!=(int(Puzzle.Detail[W])-1==K)) return TEXT("a window shows the wrong shadow");
            if (Token[W]->IsVisible()!=Puzzle.Attached[W]) return TEXT("a window shows the wrong cue");
        }
        for (int I=0;I<20;++I)
        {
            // A laid tile stands in the panel; a waiting one lies on the chart table.
            const FVector At=Tile[I]->GetRelativeLocation();
            const bool OnPanel=At.Y>90.;
            if (OnPanel!=(I/5<Puzzle.Laid) || (!OnPanel && At.Y>0.)) return TEXT("a tile is not where its lot says");
            if (OnPanel) Spots.Add(Spot(At));
        }
        if (Spots.Num()!=5+Puzzle.TilesLaid()) return TEXT("a tile covers a window or another tile");
        if (Ring->IsVisible()!=(Puzzle.Split && Puzzle.Tiled())) return TEXT("the window marker shows at the wrong time");
        if (Ring->IsVisible() && Spot(Ring->GetRelativeLocation())!=Spot(Pane[Puzzle.Cursor]->GetRelativeLocation()))
            return TEXT("the marker is not on Five's window");
        return nullptr;
    };
    if (const TCHAR* Wrong=Mismatch()) {Finish(false,Wrong);return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastTwentyFivePuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && Disk.Filled()==25 &&
            !Disk.Split && Disk.Cue==Puzzle.Offered && PlayLength>0.f && Can(A::Play);
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved panel differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedPanel() && Can(A::Play) && !Mismatch();
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the inlet table with the story panel mounted: twenty tiles and five windows"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // Whole, Twenty-Five has no free hands. The windows wait for all twenty tiles, Five does not skip an
    // unfinished window, tiles stay once a window is dressed, and only the whole Twenty-Five plays the panel.
    if (ReviewStep==0 && (Can(A::Lay) || Can(A::Ferry) || Can(A::Play))) {Finish(false,TEXT("the panel changed without a split"));return;}
    if (ReviewStep>=1 && ReviewStep<=4 && (Can(A::Ferry) || Can(A::Attach))) {Finish(false,TEXT("a window was dressed before all twenty tiles"));return;}
    if (ReviewStep==5 && Can(A::NextWindow)) {Finish(false,TEXT("Five skipped an empty window"));return;}
    if (ReviewStep==5 && !Can(A::Lift)) {Finish(false,TEXT("the last lot could not be taken back"));return;}
    if (ReviewStep==6 && (Can(A::NextWindow) || Can(A::Lift))) {Finish(false,TEXT("tiles came off beside a dressed window"));return;}
    if (ReviewStep>=5 && ReviewStep<=14 && Puzzle.Cursor!=Puzzle.DressedCount()) {Finish(false,TEXT("Five is not at the first unfinished window"));return;}
    if (ReviewStep==15 && (Can(A::Play) || Puzzle.Played || !Puzzle.Ready())) {Finish(false,TEXT("the panel played without Twenty-Five"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
