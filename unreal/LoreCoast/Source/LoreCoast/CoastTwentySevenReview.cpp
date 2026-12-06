#include "CoastTwentySevenModel.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastChapters.h"
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 27 through the same actions as the keys and buttons.
void ACoastTwentySevenModel::Review(float Dt)
{
    using A=FCoastTwentySevenPuzzle::EAction;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("twenty-seven splits into Eighteen and Nine: 18 + 9 = 27")},
        {A::Divide,TEXT("eighteen splits into two Nines: 9 + 9 + 9 = 27")},
        {A::LiftBed,TEXT("a Nine lifts the seabed layer: six water cells and a path of three")},
        {A::SlideBed,TEXT("the seabed slides onto the model: nine cells, and the chart shows its path")},
        {A::LiftShore,TEXT("the next Nine lifts the shore layer: land at the four corners")},
        {A::SlideShore,TEXT("the shore slides on: eighteen cells, and the path lies beneath the top view")},
        {A::SlideShore,TEXT("pull the shore layer off again: the path shows")},
        {A::SlideShore,TEXT("slide the shore back on")},
        {A::LiftHill,TEXT("the last Nine lifts the hilltop layer: two banks and a channel")},
        {A::SlideHill,TEXT("the hilltops slide on: a cube of twenty-seven cells, nine on top")},
        {A::Divide,TEXT("eighteen rejoins")},
        {A::Regroup,TEXT("twenty-seven rejoins")},
        {A::Reverse,TEXT("twenty-seven reverses the stack: the seabed's low route comes to the top")}
    };
    // How many path tiles the wall chart must show before each beat, and after the last one.
    static const int PathsBefore[]={0,0,0,0,3,3,0,3,0,0,0,0,0,3};
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Twenty-Seven model review %s beats=%d parts=%d layers=%d seen=%u assembled=%d revealed=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,Puzzle.Parts,Puzzle.Height,Puzzle.Seen,int(Puzzle.Assembled),
            int(Puzzle.Revealed),int(bArt),Why);
        bReview=false;
        if (Pass && CoastChapters::WantsNextReview(27) && MapRoom.IsValid())
        {
            Back();
            if (CoastChapters::EnterNext(27,*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>9.f) {Finish(false,TEXT("timed out"));return;}
    // Let the friends change places and every layer come to rest before the next choice.
    if (ReviewTime<1.1f || Busy>0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=27) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // As many friends stand on the floor as the split says: one, two or three faces.
    int Faces=int(WholeFace->IsVisible())+int(EighteenFace->IsVisible());
    for (const auto& Face:NineFace) Faces+=int(Face->IsVisible());
    if (Faces!=Puzzle.Parts || WholeFace->IsVisible()!=(Puzzle.Parts==1)) {Finish(false,TEXT("the friends on the floor do not match the split"));return;}
    // Each layer must lie where the rules say: on the model at its level, held up by its Nine, or on its stand.
    for (int L=0;L<3;++L)
    {
        const FVector At=Plate[L]->GetRelativeLocation();
        const int Level=Puzzle.LevelOf(L);
        const bool Placed=Level>=0 ? FMath::Abs(At.X)<1. && FMath::Abs(At.Y+30.)<1. && FMath::Abs(At.Z-(31.+16.*Level))<1. :
            FMath::Abs(At.X)>60. && FMath::Abs(At.Z-(Puzzle.Lifted==L ? 104. : 10.))<1.;
        if (!Placed) {Finish(false,TEXT("a layer is not where the rules say"));return;}
    }
    // The wall chart must show the model from above: the top layer's nine cells and nothing from beneath.
    int Paths=0;
    for (int K=0;K<9;++K)
    {
        if (ChartShows[K]!=Puzzle.TopView(K)) {Finish(false,TEXT("the chart does not show the top layer"));return;}
        Paths+=int(ChartShows[K]==int(FCoastTwentySevenPuzzle::ECell::Path));
    }
    if (Paths!=PathsBefore[ReviewStep]) {Finish(false,TEXT("the chart shows the wrong number of path cells"));return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastTwentySevenPuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && Disk.RouteShows() &&
            Disk.Parts==1 && Disk.CellsOn()==27;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved model differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedLayers() &&
            ChartShows[4]==int(FCoastTwentySevenPuzzle::ECell::Path) && FMath::Abs(Plate[0]->GetRelativeLocation().Z-63.)<1.;
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the chart table with the cube built and the low route on top"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // A layer is looked at before it goes on; a buried layer stays put; only Twenty-Seven turns the cube.
    if (ReviewStep==2 && (Can(A::SlideBed) || Can(A::Reverse))) {Finish(false,TEXT("a layer went on before it was looked at"));return;}
    if (ReviewStep==6 && (Can(A::SlideBed) || Can(A::LiftBed))) {Finish(false,TEXT("a buried layer could be moved"));return;}
    if (ReviewStep==9 && Puzzle.Assembled) {Finish(false,TEXT("two layers counted as a cube"));return;}
    if ((ReviewStep==10 || ReviewStep==11) && Can(A::Reverse)) {Finish(false,TEXT("the cube turned without Twenty-Seven"));return;}
    if (ReviewStep==12 && (Puzzle.Revealed || !Puzzle.Assembled)) {Finish(false,TEXT("the route was found before the stack was reversed"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
