#include "CoastFortyTwoRoutes.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "CoastChapters.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 42 through the same actions as the keys and buttons.
void ACoastFortyTwoRoutes::Review(float Dt)
{
    using FortyTwo=FCoastFortyTwoPuzzle;
    using A=FCoastFortyTwoPuzzle::EAction;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("forty-two splits into two Twenty-Ones: 21 + 21 = 42")},
        {A::ScoutWest,TEXT("the west scout counts seven markers")},
        {A::ScoutWest,TEXT("fourteen markers on the west road")},
        {A::ScoutWest,TEXT("twenty-one markers: the west road has two bumps and narrows to three planks")},
        {A::ScoutEast,TEXT("the east scout counts seven markers")},
        {A::ScoutEast,TEXT("fourteen markers on the east road")},
        {A::ScoutEast,TEXT("twenty-one markers: the east road has five bumps and narrows to five planks")},
        {A::PaperEast,TEXT("the paper screen tries the east road: refused, five bumps against two")},
        {A::PaperWest,TEXT("the paper screen takes the smoother west road")},
        {A::SoundWest,TEXT("the sound cart tries the west road: refused, four planks wide against a three-plank gate")},
        {A::SoundEast,TEXT("the sound cart takes the wider east road")},
        {A::SteerPaper,TEXT("the Explorer steers the paper screen seven markers")},
        {A::SteerPaper,TEXT("fourteen markers")},
        {A::SteerPaper,TEXT("twenty-one markers: the paper screen is at the pavilion")},
        {A::SteerSound,TEXT("the Navigator steers the sound cart seven markers")},
        {A::SteerSound,TEXT("fourteen markers")},
        {A::SteerSound,TEXT("twenty-one markers: both carts are at the pavilion")},
        {A::Regroup,TEXT("forty-two rejoins on the arrival mat")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Forty-Two routes review %s beats=%d scouted=%d,%d roads=%d,%d moved=%d,%d arrived=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,Puzzle.MarkersScouted(0),Puzzle.MarkersScouted(1),Puzzle.RoadOf[0],Puzzle.RoadOf[1],
            Puzzle.MarkersMoved(0),Puzzle.MarkersMoved(1),int(Puzzle.Arrived),int(bArt),Why);
        bReview=false;
        if (Pass && CoastChapters::WantsNextReview(42) && MapRoom.IsValid())
        {
            Back();
            if (CoastChapters::EnterNext(42,*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>14.f) {Finish(false,TEXT("timed out"));return;}
    // Where each cart belongs: on the depot pad, at its road's first marker, or at the last marker it was steered to.
    double CartGoal[2];
    for (int C=0;C<2;++C)
    {
        const int R=Puzzle.RoadOf[C],M=Puzzle.Moved[C];
        CartGoal[C]=R<0 ? (C==0 ? 10. : -9.5) : (R ? -1. : 1.)*(M==0 ? 24. : 24.+7.4*(7*M-1)+3.2*(M-1));
    }
    // Let each move settle, every count of seven finish and the carts roll to rest before the next choice.
    if (ReviewTime<1.1f || RunClock>=0.f) return;
    for (int C=0;C<2;++C) if (FMath::Abs(Cart[C]->GetRelativeLocation().X-CartGoal[C])>1.) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=42) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // The roads, the atlas board, the pennants and the pointer must show what the rules say.
    for (int R=0;R<2;++R)
    {
        const int Count=Puzzle.MarkersScouted(R);
        int Lit=0,Bumps=0;
        for (int K=0;K<21;++K)
        {
            Lit+=Lamp[R][K]->IsVisible();
            if (Hump[R][K].IsValid()!=FortyTwo::Bump(R,K)) {Finish(false,TEXT("a bump is missing from a road"));return;}
            if (Hump[R][K].IsValid()) Bumps+=Hump[R][K]->IsVisible();
        }
        if (Lit!=Count || Bumps!=FortyTwo::BumpsTo(R,Count)) {Finish(false,TEXT("a road does not show what its scout has counted"));return;}
        for (int S=0;S<3;++S)
            if (Arch[R][S]->IsVisible()!=(S<Puzzle.Scouted[R])) {Finish(false,TEXT("a gate is out of step with its scout"));return;}
        if (Pennant[R]->IsVisible()!=(Puzzle.ArrivedBy(R)>=0)) {Finish(false,TEXT("a pennant is out of step with its cart"));return;}
        if (Atlas[R]->IsVisible()!=Puzzle.Chosen(R)) {Finish(false,TEXT("the atlas board is out of step"));return;}
        // A scout stands a third of the way along for every seven markers it has counted.
        const double ScoutX=(R ? -1. : 1.)*(36.+32.*Puzzle.Scouted[R])+1.5*80.*.27*.7;
        if (Puzzle.Split && FMath::Abs(Units[FortyTwo::FirstOfGroup(R)]->GetRelativeLocation().X-ScoutX)>1.)
        {
            Finish(false,TEXT("a scout is not where its count says"));return;
        }
    }
    // After a refused choice the pointer hangs over the refused road.
    const int Way=Puzzle.RefusedRoad();
    if (Miss->IsVisible()!=(Way>=0) || (Way>=0 && (Miss->GetRelativeLocation().X>0.)!=(Way==0))) {Finish(false,TEXT("the pointer is out of step"));return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastFortyTwoPuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && !Disk.Split && Disk.BothDelivered() &&
            Disk.RoadOf[0]==0 && Disk.RoadOf[1]==1;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved deliveries differ"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedDeliveries() && Atlas[0]->IsVisible() &&
            Atlas[1]->IsVisible() && Pennant[0]->IsVisible() && Pennant[1]->IsVisible() &&
            FMath::Abs(Cart[0]->GetRelativeLocation().X-CartGoal[0])<1. && FMath::Abs(Cart[1]->GetRelativeLocation().X-CartGoal[1])<1.;
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the depot with both carts at the pavilion and both road choices on the atlas board"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // Only the Twenty-Ones scout; a road is chosen only when both are known; a road that does not suit is refused; Forty-Two arrives by rejoining.
    if (ReviewStep==0 && Can(A::ScoutWest)) {Finish(false,TEXT("a road was scouted without the Twenty-Ones"));return;}
    if (ReviewStep==4 && (Can(A::PaperWest) || Can(A::SoundEast))) {Finish(false,TEXT("a road was chosen before both were scouted"));return;}
    if (ReviewStep==8 && (Puzzle.Chosen(0) || Puzzle.RefusedCargo()!=0 || Way!=1)) {Finish(false,TEXT("the bumpier road was accepted for the paper screen"));return;}
    if (ReviewStep==10 && (Puzzle.Chosen(1) || Puzzle.RefusedCargo()!=1 || Way!=0)) {Finish(false,TEXT("the narrower road was accepted for the sound cart"));return;}
    if (ReviewStep==11 && (Can(A::PaperEast) || Can(A::SoundWest))) {Finish(false,TEXT("a chosen cargo could change its road"));return;}
    if (ReviewStep==17 && (Puzzle.Arrived || !Puzzle.BothDelivered())) {Finish(false,TEXT("Forty-Two arrived before it rejoined"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
