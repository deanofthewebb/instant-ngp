#include "CoastFortyEightLift.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastChapters.h"
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 48 through the same actions as the keys and buttons.
void ACoastFortyEightLift::Review(float Dt)
{
    using A=FCoastFortyEightPuzzle::EAction;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("forty-eight splits into two Twenty-Fours: 24 + 24 = 48")},
        {A::CaseWheel,TEXT("a Twenty-Four holds the wheel of the case lift")},
        {A::RaiseCase,TEXT("one turn of the case wheel: six marks")},
        {A::RaiseCase,TEXT("two turns: twelve marks")},
        {A::RaiseCase,TEXT("three turns: eighteen marks")},
        {A::UnloadCase,TEXT("eighteen of twenty-four marks is below the deck: the case stays aboard")},
        {A::RaiseCase,TEXT("four sixes make twenty-four: the platform is level with Moon Deck")},
        {A::UnloadCase,TEXT("the paper-theatre case rolls onto its station")},
        {A::KitWheel,TEXT("the other Twenty-Four holds the wheel of the kit lift")},
        {A::RaiseKit,TEXT("one turn of the kit wheel: eight marks")},
        {A::RaiseKit,TEXT("two turns: sixteen marks")},
        {A::RaiseKit,TEXT("three eights make twenty-four")},
        {A::UnloadKit,TEXT("the sound kit rolls onto its station: both lifts are clear")},
        {A::Regroup,TEXT("forty-eight rejoins: both projects have reached Moon Deck")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Forty-Eight lift review %s beats=%d marks=%d,%d unloaded=%d%d reached=%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,Puzzle.MarksUp(0),Puzzle.MarksUp(1),int(Puzzle.Unloaded[0]),
            int(Puzzle.Unloaded[1]),int(Puzzle.Reached),int(bArt),Why);
        bReview=false;
        // The combined public review continues from the map room to the next chapter in story order.
        if (Pass && CoastChapters::WantsNextReview(48) && MapRoom.IsValid())
        {
            Back();
            if (CoastChapters::EnterNext(48,*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>9.f) {Finish(false,TEXT("timed out"));return;}
    // Let each platform come to rest and each project reach its station before the next choice.
    if (ReviewTime<1.1f || Busy>0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=48) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // What is on screen must be what the rules say. The 48 cells stand eight wide and six tall on the quay, or as
    // two Twenty-Fours, four wide and six tall, each beside the middle or at its own wheel.
    const double Side=80.*.27*.7;
    for (int G=0;G<(Puzzle.Split ? 2 : 1);++G)
    {
        double Least=1e9,Most=-1e9,Lowest=1e9,Highest=-1e9;
        for (int Id=0;Id<48;++Id)
        {
            if (Puzzle.Split && FCoastFortyEightPuzzle::GroupForCell(Id,true)!=G) continue;
            const FVector At=Units[Id]->GetRelativeLocation();
            Least=FMath::Min(Least,At.X);Most=FMath::Max(Most,At.X);Lowest=FMath::Min(Lowest,At.Z);Highest=FMath::Max(Highest,At.Z);
        }
        const int Columns=Puzzle.Split ? 4 : 8;
        const double Middle=!Puzzle.Split ? 0. : (G ? -1. : 1.)*(Puzzle.Hold[G] ? 78. : 36.);
        if (FMath::Abs(Most-Least-(Columns-1)*Side)>.5 || FMath::Abs(Highest-Lowest-5*Side)>.5 || FMath::Abs((Most+Least)*.5-Middle)>1.)
            {Finish(false,TEXT("the cells do not stand in their outline"));return;}
    }
    // Each platform stands at the height of its marks, its board has lit that many, and its project is aboard
    // until it is unloaded and at its station on the deck afterwards.
    for (int L=0;L<2;++L)
    {
        const double Floor=8.+4.5*Puzzle.MarksUp(L);
        if (FMath::Abs(Car[L]->GetRelativeLocation().Z-Floor)>.5) {Finish(false,TEXT("a platform does not stand at its marks"));return;}
        if (Shown[L]!=Puzzle.MarksUp(L)) {Finish(false,TEXT("a board does not show its marks"));return;}
        const FVector Want=Puzzle.Unloaded[L] ? FVector(L ? -66. : 66.,110,116) : FVector(L ? -162. : 162.,110,Floor);
        if (!Cargo[L]->GetRelativeLocation().Equals(Want,1.)) {Finish(false,TEXT("a project is not where the rules put it"));return;}
    }
    // One face for Forty-Eight, or one for each Twenty-Four, and the deck's lamps only once Moon Deck is reached.
    if (WholeFace->IsVisible()==Puzzle.Split || HalfFace[0]->IsVisible()!=Puzzle.Split || HalfFace[1]->IsVisible()!=Puzzle.Split)
        {Finish(false,TEXT("the faces do not match the split"));return;}
    if (bLit!=Puzzle.Complete()) {Finish(false,TEXT("the deck's lamps are out of step"));return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastFortyEightPuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && !Disk.Split &&
            Disk.MarksUp(0)==24 && Disk.MarksUp(1)==24;
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved stations differ"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedStations() && Shown[0]==24 && Shown[1]==24 &&
            Slide[0]>.98f && Slide[1]>.98f && bLit;
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the lift with both projects at their stations on Moon Deck"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // A wheel turns only in the hands of its own Twenty-Four, a platform unloads only at the top, and Moon Deck
    // is reached only when Forty-Eight rejoins.
    if (ReviewStep==0 && (Can(A::CaseWheel) || Can(A::KitWheel) || Can(A::RaiseCase) || Can(A::RaiseKit) || Can(A::UnloadCase) || Can(A::UnloadKit)))
        {Finish(false,TEXT("a wheel turned for Forty-Eight whole"));return;}
    if (ReviewStep==1 && (Can(A::RaiseCase) || Can(A::RaiseKit) || Can(A::UnloadCase) || Can(A::UnloadKit)))
        {Finish(false,TEXT("a wheel turned with nobody holding it"));return;}
    if (ReviewStep==2 && (Can(A::RaiseKit) || Can(A::UnloadKit) || Can(A::LowerCase)))
        {Finish(false,TEXT("the kit lift moved from the case wheel"));return;}
    if (ReviewStep==5 && Puzzle.MarksUp(0)!=18) {Finish(false,TEXT("three sixes did not make eighteen"));return;}
    if (ReviewStep==6 && (Puzzle.Unloaded[0] || Puzzle.RefusedLift()!=0)) {Finish(false,TEXT("a platform unloaded below the deck"));return;}
    if (ReviewStep==7 && (!Puzzle.AtDeck(0) || Can(A::RaiseCase))) {Finish(false,TEXT("four sixes did not reach the deck"));return;}
    if (ReviewStep==8 && (!Puzzle.Unloaded[0] || Can(A::UnloadCase))) {Finish(false,TEXT("the case did not reach its station"));return;}
    if (ReviewStep==12 && (!Puzzle.AtDeck(1) || Can(A::RaiseKit))) {Finish(false,TEXT("three eights did not reach the deck"));return;}
    if (ReviewStep==13 && (Puzzle.Delivered()!=2 || Puzzle.Complete())) {Finish(false,TEXT("Moon Deck was reached before Forty-Eight rejoined"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
