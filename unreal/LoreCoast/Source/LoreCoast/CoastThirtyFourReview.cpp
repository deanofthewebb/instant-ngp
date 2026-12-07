#include "CoastThirtyFourDishes.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastChapters.h"
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 34 through the same actions as the keys and buttons.
void ACoastThirtyFourDishes::Review(float Dt)
{
    using A=FCoastThirtyFourPuzzle::EAction;
    // Rest is how long the beat's own sound lasts: what a dish hears is played back after it moves or turns.
    struct FBeat {A Action;float Rest;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,1.1f,TEXT("thirty-four splits into two Seventeens: 17 + 17 = 34")},
        {A::WestDish,2.3f,TEXT("a Seventeen listens at the west dish: its trace shows eight rings")},
        {A::EastDish,2.6f,TEXT("the other Seventeen listens at the east dish: 14 of 17 marks agree")},
        {A::WestFarther,2.5f,TEXT("the Navigator turns the west dish one buoy farther: 15 of 17 marks agree")},
        {A::WestFarther,2.6f,TEXT("one buoy farther again: the west trace is whole, 16 of 17 marks agree")},
        {A::EastNearer,2.5f,TEXT("the Explorer turns the east dish one buoy nearer: a ring is lost, 15 of 17 agree")},
        {A::EastFarther,2.6f,TEXT("the Explorer turns it back: 16 of 17 marks agree")},
        {A::EastFarther,3.4f,TEXT("one buoy farther: both dishes point at the bell and all 17 marks agree")},
        {A::Record,1.7f,TEXT("the two Seventeens record a channel each")},
        {A::Regroup,1.1f,TEXT("thirty-four rejoins with both channels: 17 + 17 = 34 marks")},
        {A::Compare,1.1f,TEXT("thirty-four compares the channels, west on the left and east on the right")}
    };
    // Before each beat, and after the last one: the marks on which the two aims agree, and the rings each row of the board shows.
    static const int AgreeBefore[]={14,14,14,14,15,16,15,16,17,17,17,17};
    static const int WestBars[]={0,0,8,8,9,10,10,10,10,10,10,10};
    static const int EastBars[]={0,0,0,9,9,9,8,9,10,10,10,10};
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Thirty-Four dishes review %s beats=%d split=%d aims=%d,%d agree=%d recorded=%d compared=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,int(Puzzle.Split),Puzzle.Aim[0],Puzzle.Aim[1],Puzzle.Agree(),
            int(Puzzle.Recorded),int(Puzzle.Compared),int(bArt),Why);
        bReview=false;
        if (Pass && CoastChapters::WantsNextReview(34) && MapRoom.IsValid())
        {
            Back();
            if (CoastChapters::EnterNext(34,*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>12.f) {Finish(false,TEXT("timed out"));return;}
    // Let the friends change places, each dish come to rest and every playback finish before the next choice.
    const float Rest=ReviewStep>0 ? Beats[ReviewStep-1].Rest : 1.1f;
    if (ReviewTime<Rest || Busy>0.f || PlayClock>=0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=34) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // One face for Thirty-Four, or one for each Seventeen.
    if (WholeFace->IsVisible()==Puzzle.Split || PartFace[0]->IsVisible()!=Puzzle.Split || PartFace[1]->IsVisible()!=Puzzle.Split)
        {Finish(false,TEXT("the friends on the banks do not match the split"));return;}
    // Thirty-Four stands whole on the west bank. Apart, each Seventeen keeps to its own bank, beside its dish
    // exactly when the rules say it listens there. Cell 0 is the west Seventeen's first cell and cell 3 the east one's.
    for (int B=0;B<2;++B)
    {
        const FVector At=Units[B*3]->GetRelativeLocation();
        const bool Listening=Puzzle.Split && Puzzle.AtDish[B];
        if ((At.X>0.)!=(B==0 || !Puzzle.Split) || FMath::Abs(At.Y-(Listening ? -40. : 120.))>1.)
            {Finish(false,TEXT("a Seventeen is not where the rules say"));return;}
        // A dish points at the buoy it is aimed at, and its beam shows only while its Seventeen listens.
        const FVector BeamEnd=Beam[B]->GetRelativeLocation()*2.-DishHead[B]->GetRelativeLocation();
        if (FMath::Abs(Bearing[B]-float(Puzzle.Aim[B]))>.01f || !BeamEnd.Equals(BuoyLamp[Puzzle.Aim[B]]->GetRelativeLocation(),1.) ||
            Beam[B]->IsVisible()!=Listening) {Finish(false,TEXT("a dish does not point where the rules say"));return;}
    }
    // The board must draw what the rules say: for each dish the rings it hears, mark for mark, and nothing for a dish nobody listens at.
    int Bars[2]={0,0};
    for (int B=0;B<2;++B) for (int K=0;K<FCoastThirtyFourPuzzle::Marks;++K)
    {
        if (TraceBar[B][K]->IsVisible()!=Puzzle.Shown(B,K)) {Finish(false,TEXT("the board does not draw what a dish hears"));return;}
        Bars[B]+=int(TraceBar[B][K]->IsVisible());
    }
    if (Bars[0]!=WestBars[ReviewStep] || Bars[1]!=EastBars[ReviewStep]) {Finish(false,TEXT("a trace shows the wrong number of rings"));return;}
    if (Puzzle.Agree()!=AgreeBefore[ReviewStep]) {Finish(false,TEXT("the traces agree on the wrong number of marks"));return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastThirtyFourPuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && !Disk.Split &&
            Disk.Aim[0]==FCoastThirtyFourPuzzle::Source && Disk.Aim[1]==FCoastThirtyFourPuzzle::Source;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved recording differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        int Kept=0;
        for (int B=0;B<2;++B) for (int K=0;K<FCoastThirtyFourPuzzle::Marks;++K) Kept+=int(TraceBar[B][K]->IsVisible());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedStereo() && Kept==2*FCoastThirtyFourPuzzle::Rings &&
            WholeFace->IsVisible() && FMath::Abs(Bearing[0]-float(FCoastThirtyFourPuzzle::Source))<.01f &&
            FMath::Abs(Bearing[1]-float(FCoastThirtyFourPuzzle::Source))<.01f;
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the dishes with both channels kept and both dishes on the bell"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // A dish needs its own Seventeen; traces that differ are not recorded; only Thirty-Four, rejoined, compares.
    if (ReviewStep==0 && (Can(A::WestDish) || Can(A::EastDish) || Can(A::WestFarther) || Can(A::Record) || Can(A::Compare)))
        {Finish(false,TEXT("a dish was worked before Thirty-Four split"));return;}
    if (ReviewStep==1 && (Can(A::WestFarther) || Can(A::EastFarther) || Can(A::Record))) {Finish(false,TEXT("a dish turned without its Seventeen"));return;}
    if (ReviewStep==2 && (Can(A::EastFarther) || Can(A::EastNearer) || Can(A::Record))) {Finish(false,TEXT("the east dish turned without its Seventeen"));return;}
    if (ReviewStep>=3 && ReviewStep<=7 && Can(A::Record)) {Finish(false,TEXT("traces that differ could be recorded"));return;}
    if (ReviewStep==8 && (Can(A::Compare) || Puzzle.Recorded)) {Finish(false,TEXT("the channels were compared before they were recorded"));return;}
    if (ReviewStep==9 && (Can(A::Compare) || Can(A::Record))) {Finish(false,TEXT("two Seventeens compared the channels, or recorded them twice"));return;}
    if (ReviewStep==10 && Puzzle.Complete()) {Finish(false,TEXT("the recording counted as compared before Thirty-Four heard it"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
