#include "CoastFortyFiveForest.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "CoastChapters.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 45 through the same actions as the keys and buttons.
void ACoastFortyFiveForest::Review(float Dt)
{
    using A=FCoastFortyFivePuzzle::EAction;
    using EMiss=FCoastFortyFivePuzzle::EMiss;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("forty-five splits into Thirty-Six and Nine: 36 + 9 = 45")},
        {A::HoldMap,TEXT("Thirty-Six holds the folded trail map flat: six squares by six")},
        {A::ToWindows,TEXT("Nine takes the cord of the nine trail windows, three rows of three")},
        {A::OpenRow,TEXT("the first row of three windows opens: the trail crosses two of them")},
        {A::North,TEXT("the walker steps north from the garden gate onto the trail")},
        {A::East,TEXT("east along the trail")},
        {A::East,TEXT("east again: that window is open and no trail crosses it, so the step is not taken")},
        {A::OpenRow,TEXT("the second row opens: the trail goes on north, then east")},
        {A::North,TEXT("north into the second row")},
        {A::East,TEXT("east to the map's last column")},
        {A::OpenRow,TEXT("the third row opens: nine windows over thirty-six squares, and the trail shows in five")},
        {A::North,TEXT("north into the last trail window")},
        {A::North,TEXT("north through the Moon Deck gate: the route is walked end to end")},
        {A::Regroup,TEXT("forty-five rejoins and compares the walked route with the opened map: the footpath gate opens")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Forty-Five forest review %s beats=%d opened=%d step=%d compared=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,Puzzle.Opened,Puzzle.Step,int(Puzzle.Compared),int(bArt),Why);
        bReview=false;
        // The combined public review continues from the map room to the next chapter in story order.
        if (Pass && CoastChapters::WantsNextReview(45) && MapRoom.IsValid())
        {
            Back();
            if (CoastChapters::EnterNext(45,*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>9.f) {Finish(false,TEXT("timed out"));return;}
    // Let the cast arrive, the shutters roll back, the walker settle and the gate swing before the next choice.
    if (ReviewTime<1.1f || Busy>0.f || Nudge<1.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=45) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // The map must lie open or folded as the rules say, each shutter rolled back only for an opened row,
    // the walker on its place of the route, and the footpath gate open only for a compared map.
    const bool Unfolded=Puzzle.MapOpen();
    if (FlatMap->IsVisible()!=Unfolded || FoldedMap->IsVisible()==Unfolded) {Finish(false,TEXT("the map does not lie as the rules say"));return;}
    for (int W=0;W<9;++W)
    {
        const bool Rolled=W/3<Puzzle.Opened;
        if (!FMath::IsNearlyEqual(Lid[W],Rolled ? 1.f : 0.f,.02f) || Shutter[W]->IsVisible()!=(Unfolded && !Rolled))
            {Finish(false,TEXT("a window does not show its row"));return;}
    }
    // A window is 26 cm across on the table: column 0 on the left, row 0 nearest the camera, the gates just off the map.
    const auto Here=Puzzle.Where();
    const FVector2D Want((1.-Here.X)*26.,(Here.Y-1.)*26.);
    if (FVector2D::Distance(FVector2D(Stroller->GetRelativeLocation()),Want)>1.) {Finish(false,TEXT("the walker is not where the route says"));return;}
    if (!FMath::IsNearlyEqual(Swing,Puzzle.Compared ? 1.f : 0.f,.02f) || Footpath->IsVisible()!=Puzzle.Compared)
        {Finish(false,TEXT("the footpath gate is out of step"));return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastFortyFivePuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() &&
            Disk.OpenWindows()==FCoastFortyFivePuzzle::Windows && Disk.Through() && !Disk.Split;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved trail map differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedTrailMap() && FlatMap->IsVisible() &&
            Footpath->IsVisible() && Swing>.98f;
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the garden with the map open in Forty-Five's hands and the footpath gate open"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // Nothing on the table works for a whole Forty-Five; the walker needs a flat map, and the windows need Nine.
    if (ReviewStep==0 && (Can(A::HoldMap) || Can(A::OpenRow) || Can(A::North))) {Finish(false,TEXT("the map table worked before Forty-Five split"));return;}
    if (ReviewStep==1 && (Can(A::North) || Can(A::OpenRow))) {Finish(false,TEXT("the walker set off across a folded map"));return;}
    if (ReviewStep==2 && Can(A::OpenRow)) {Finish(false,TEXT("a window opened without Nine at the cord"));return;}
    // Under closed windows there is no way on.
    if (ReviewStep==3 && Puzzle.WayOpen()) {Finish(false,TEXT("the way was open under a closed window"));return;}
    // A step off the trail is not taken, and says why; the trail's next window is still closed.
    if (ReviewStep==7 && (Puzzle.Missed()!=EMiss::NoTrail || Puzzle.Step!=2 || Puzzle.WayOpen())) {Finish(false,TEXT("a step off the trail was taken"));return;}
    if (ReviewStep==10 && (Puzzle.Step!=4 || Puzzle.WayOpen())) {Finish(false,TEXT("the walker could pass a closed window"));return;}
    // The route is compared only by a whole Forty-Five, and there is no fourth row.
    if (ReviewStep==13 && (!Puzzle.Through() || Puzzle.Compared || Can(A::OpenRow))) {Finish(false,TEXT("the route was compared before Forty-Five rejoined"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
