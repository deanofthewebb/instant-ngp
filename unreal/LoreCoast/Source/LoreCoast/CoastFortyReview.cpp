#include "CoastFortyDoors.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "CoastChapters.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 40 through the same actions as the keys and buttons.
void ACoastFortyDoors::Review(float Dt)
{
    using A=FCoastFortyPuzzle::EAction;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("forty splits into two Twenties: 20 + 20 = 40")},
        {A::PaperDoor,TEXT("a Twenty takes the paper door")},
        {A::RehearsePaper,TEXT("the Explorer rehearses five paper cues")},
        {A::RehearsePaper,TEXT("ten paper cues")},
        {A::RehearsePaper,TEXT("fifteen paper cues")},
        {A::RehearsePaper,TEXT("twenty paper cues: the paper opening reaches the join")},
        {A::TestPaper,TEXT("test the join from the paper door: refused, the sound opening has no cues yet")},
        {A::SoundDoor,TEXT("the other Twenty takes the sound door")},
        {A::RehearseSound,TEXT("the Navigator rehearses five sound cues")},
        {A::RehearseSound,TEXT("ten sound cues")},
        {A::RehearseSound,TEXT("fifteen sound cues")},
        {A::RehearseSound,TEXT("twenty sound cues: both openings reach the join")},
        {A::TestSound,TEXT("test the join from the sound door: it holds")},
        {A::TestPaper,TEXT("test the join from the paper door: it holds from both doors")},
        {A::Regroup,TEXT("forty rejoins")},
        {A::Play,TEXT("forty plays the whole show from the paper door: twenty cues and twenty more")},
        {A::Choose,TEXT("tonight the sound opening begins instead, and the paper opening is kept")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Forty doors review %s beats=%d cues=%d,%d held=%d%d opener=%d played=%u completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,Puzzle.CuesReady(0),Puzzle.CuesReady(1),int(Puzzle.Held[0]),int(Puzzle.Held[1]),
            Puzzle.Opener,Puzzle.Played,int(bArt),Why);
        bReview=false;
        if (Pass && CoastChapters::WantsNextReview(40) && MapRoom.IsValid())
        {
            Back();
            if (CoastChapters::EnterNext(40,*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>14.f) {Finish(false,TEXT("timed out"));return;}
    // Let each move settle, every run of cue lamps finish and tonight's lantern arrive before the next choice.
    const double Goal=Puzzle.Opener==0 ? 150. : -150.;
    if (ReviewTime<1.1f || RunClock>=0.f || FMath::Abs(Tonight->GetRelativeLocation().X-Goal)>1.) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=40) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // The strips, the join, the pointer and the notice must show what the rules say.
    for (int D=0;D<2;++D)
    {
        int Lit=0;
        for (int K=0;K<20;++K) Lit+=CueLamp[D][K]->IsVisible();
        if (Lit!=Puzzle.CuesReady(D)) {Finish(false,TEXT("a strip does not show its rehearsed cues"));return;}
        if (JoinHalf[D]->IsVisible()!=Puzzle.Held[D]) {Finish(false,TEXT("the join's lantern is out of step"));return;}
        if (Notice[D]->IsVisible()!=Puzzle.Complete()) {Finish(false,TEXT("the festival notice is out of step"));return;}
    }
    // After a refused test the pointer hangs over the first dark lamp of the opening that is short.
    const int Short=Puzzle.ShortOpening();
    if (Miss->IsVisible()!=(Short>=0)) {Finish(false,TEXT("the pointer is out of step"));return;}
    if (Short>=0)
    {
        const int K=Puzzle.CuesReady(Short);
        const double Want=(Short ? -1. : 1.)*(186.-8.4*K-3.4*(K/5));
        if (FMath::Abs(Miss->GetRelativeLocation().X-Want)>1.) {Finish(false,TEXT("the pointer is not over the first dark lamp"));return;}
    }
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastFortyPuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && !Disk.Split &&
            Disk.CuesReady(0)==20 && Disk.CuesReady(1)==20 && Disk.Opener==1 && Disk.Played==1u;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved rehearsal differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedRehearsal() && Notice[0]->IsVisible() &&
            Notice[1]->IsVisible() && Tonight->GetRelativeLocation().X<-148.;
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the pavilion with both openings kept and the sound opening first tonight"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // An opening needs its own Twenty at its own door; a join needs both openings; only Forty plays the whole show.
    if (ReviewStep==1 && Can(A::RehearsePaper)) {Finish(false,TEXT("an opening was rehearsed without its Twenty"));return;}
    if (ReviewStep==7 && (Puzzle.Held[0] || Puzzle.RefusedTest()!=1 || Short!=1)) {Finish(false,TEXT("a join held with one opening missing"));return;}
    if (ReviewStep==7 && Can(A::RehearseSound)) {Finish(false,TEXT("the sound opening was rehearsed from the wrong door"));return;}
    if (ReviewStep==13 && (!Puzzle.Held[1] || Puzzle.Held[0])) {Finish(false,TEXT("the join was not tested one door at a time"));return;}
    if (ReviewStep==14 && (Can(A::Play) || Can(A::RewindPaper))) {Finish(false,TEXT("the show played without Forty, or a held join let cues go"));return;}
    if (ReviewStep==16 && (Puzzle.Played!=1u || !Puzzle.Complete())) {Finish(false,TEXT("the whole show was not kept"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
