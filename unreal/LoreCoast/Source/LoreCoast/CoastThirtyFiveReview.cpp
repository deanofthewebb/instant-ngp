#include "CoastThirtyFiveSignal.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "CoastChapters.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 35 through the same actions as the keys and buttons.
void ACoastThirtyFiveSignal::Review(float Dt)
{
    using A=FCoastThirtyFivePuzzle::EAction;
    using ERefusal=FCoastThirtyFivePuzzle::ERefusal;
    using ThirtyFive=FCoastThirtyFivePuzzle;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("thirty-five splits into Thirty and Five: 30 + 5 = 35")},
        {A::RunA,TEXT("thirty lights the first run: six marks, but Five's lamps are still dark")},
        {A::PortTop,TEXT("the scanner looks at the port with three lamps: too few for five runs")},
        {A::PortBottom,TEXT("the port with five lamps matches the five runs")},
        {A::RunA,TEXT("try the run of six first: a shorter run is still waiting")},
        {A::RunB,TEXT("the run of two is the shortest: the first lamp")},
        {A::RunD,TEXT("the run of four: the second lamp")},
        {A::TakeBack,TEXT("five takes her last lamp back")},
        {A::RunD,TEXT("and answers the run of four again")},
        {A::RunA,TEXT("the run of six: the third lamp")},
        {A::RunE,TEXT("the run of eight: the fourth lamp")},
        {A::RunC,TEXT("the run of ten: five lamps answer five runs, 2 + 4 + 6 + 8 + 10 = 30")},
        {A::Regroup,TEXT("thirty-five rejoins")},
        {A::Play,TEXT("thirty-five plays the reply across the inlet, and the far beacon answers")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Thirty-Five signal review %s beats=%d found=%d ruled=%d%d lamps=%d marks=%d played=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,int(Puzzle.Found),int(Puzzle.Ruled[0]),int(Puzzle.Ruled[1]),Puzzle.Answered,
            Puzzle.MarksAnswered(),int(Puzzle.Played),int(bArt),Why);
        bReview=false;
        // The combined public review continues from the map room to the next chapter in story order.
        if (Pass && CoastChapters::WantsNextReview(35) && MapRoom.IsValid())
        {
            Back();
            if (CoastChapters::EnterNext(35,*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>14.f) {Finish(false,TEXT("timed out"));return;}
    // Let a run be counted, the scanner give its verdict, a lamp finish its climb and the reply cross the inlet
    // before the next choice.
    if (ReviewTime<1.1f || Busy>0.f || PlayClock>=0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=35) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // The terrace must show what the rules say. On the strip a mark is lit exactly when its run has a lamp.
    for (int I=0;I<ThirtyFive::Marks;++I)
        if (Mark[I]->IsVisible()!=Puzzle.HasLamp(ThirtyFive::RunOfMark(I))) {Finish(false,TEXT("the strip does not show the answered runs"));return;}
    // Each lit lamp stands as many ticks high as its run is long, each dark lamp rests at the foot of its post,
    // and the lit rungs are the marks answered so far.
    int Rungs=0;
    for (const auto& Piece:Rung) Rungs+=Piece->IsVisible() ? 1 : 0;
    if (Rungs!=Puzzle.MarksAnswered()) {Finish(false,TEXT("the reply lamps do not show the marks answered"));return;}
    for (int L=0;L<ThirtyFive::Runs;++L)
    {
        const bool bHas=L<Puzzle.Answered;
        const float Tall=bHas ? float(ThirtyFive::Length[ThirtyFive::RunForLamp(L)]) : 0.f;
        if (FMath::Abs(Rise[L]-Tall)>.05f || (Lamp[L]->GetRelativeLocation().Z>12.)!=bHas) {Finish(false,TEXT("a reply lamp is out of step"));return;}
    }
    // A port is barred exactly when the scanner has ruled it out, and the cable to the lamps is live only once the
    // matching port is found. The scanner's beam rests on that port and on no other.
    for (int Port=0;Port<ThirtyFive::Ports;++Port)
        if (Stopper[Port]->IsVisible()!=Puzzle.Ruled[Port]) {Finish(false,TEXT("a port's bar is out of step"));return;}
    if (CableLit->IsVisible()!=Puzzle.Found || Beam->IsVisible()!=Puzzle.Found) {Finish(false,TEXT("the port's cable or the scanner's beam is out of step"));return;}
    // Whole, Five is Thirty-Five's right column at the strip keys; apart, she stands at the reply lamps.
    if ((Units[6]->GetRelativeLocation().X<5.)!=Puzzle.Split) {Finish(false,TEXT("Five is not where the split puts her"));return;}
    // The far beacon and its lamps are lit only once the reply has crossed the inlet.
    if (Beacon->IsVisible()!=Puzzle.Played || Trail[4]->IsVisible()!=Puzzle.Played || DeckLamp->IsVisible()!=Puzzle.Played)
    {
        Finish(false,TEXT("the far bank is out of step"));return;
    }
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastThirtyFivePuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && Disk.MarksAnswered()==30 && !Disk.Split &&
            Disk.Ruled[0] && !Disk.Ruled[1];
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved reply differs"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        int Lit=0;
        for (const auto& Cap:Mark) Lit+=Cap->IsVisible() ? 1 : 0;
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedReply() && Lit==30 && Beacon->IsVisible() &&
            Stopper[0]->IsVisible() && !Stopper[1]->IsVisible() && Lamp[4]->GetRelativeLocation().Z>50. && Can(A::Play);
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the signal terrace with the reply kept and the far lamps lit"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // Whole, Thirty-Five lights no run. A run gets no lamp before the port is found; the three-lamp port is ruled
    // out and not asked again; a longer run is refused while a shorter one waits; a run with a lamp is not offered
    // again; a lamp taken back frees its run; and only the whole Thirty-Five plays an accepted reply.
    if (ReviewStep==0 && (Can(A::RunA) || Can(A::TakeBack) || Can(A::Play))) {Finish(false,TEXT("the whole Thirty-Five lit a run or played with no reply"));return;}
    if (ReviewStep==2 && (Puzzle.Answered!=0 || Puzzle.Refused()!=ERefusal::Dark || Can(A::TakeBack))) {Finish(false,TEXT("a run was answered before the port was found"));return;}
    if (ReviewStep==3 && (Puzzle.Found || !Puzzle.Ruled[0] || Puzzle.Refused()!=ERefusal::Few || Can(A::PortTop))) {Finish(false,TEXT("the port with three lamps was accepted"));return;}
    if (ReviewStep==4 && (!Puzzle.Found || Can(A::PortMiddle))) {Finish(false,TEXT("the port with five lamps was not accepted"));return;}
    if (ReviewStep==5 && (Puzzle.Answered!=0 || Puzzle.Refused()!=ERefusal::Longer)) {Finish(false,TEXT("the run of six was answered before the shorter runs"));return;}
    if (ReviewStep==7 && (Puzzle.Answered!=2 || Can(A::RunB) || Can(A::RunD))) {Finish(false,TEXT("a run with a lamp was offered again"));return;}
    if (ReviewStep==8 && (Puzzle.Answered!=1 || !Can(A::RunD))) {Finish(false,TEXT("the lamp taken back did not free its run"));return;}
    if (ReviewStep==12 && (!Puzzle.Accepted() || Can(A::Play))) {Finish(false,TEXT("the reply was played before Thirty-Five rejoined"));return;}
    if (ReviewStep==13 && (Puzzle.Played || Can(A::TakeBack) || Can(A::RunA))) {Finish(false,TEXT("the whole Thirty-Five changed the reply"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
