#include "CoastTwentyFourTrolley.h"
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoastChapters.h"
#include "CoastMapRoom.h"
#include "CoastPlayRecording.h"
#include "Components/StaticMeshComponent.h"

// Scripted public review of mission 24 through the same actions as the keys and buttons.
void ACoastTwentyFourTrolley::Review(float Dt)
{
    using A=FCoastTwentyFourPuzzle::EAction;
    using EShape=FCoastTwentyFourPuzzle::EShape;
    using EMisfit=FCoastTwentyFourPuzzle::EMisfit;
    struct FBeat {A Action;const TCHAR* Mark;};
    static const FBeat Beats[]={
        {A::Regroup,TEXT("twenty-four splits into two Twelves: 12 + 12 = 24")},
        {A::UnbarWide,TEXT("a Twelve, 2 wide, takes the side passage and lifts the bar of the wide hatch")},
        {A::UnbarTall,TEXT("the other Twelve takes the passage and lifts the bar of the tall door")},
        {A::Regroup,TEXT("twenty-four rejoins on the trolley: 4 wide, 6 tall")},
        {A::TryWide,TEXT("4 wide and 6 tall at the wide hatch: too tall for 4, refused")},
        {A::Low,TEXT("the same 24 cells lie 6 wide and 4 tall")},
        {A::TryWide,TEXT("6 wide and 4 tall passes the wide hatch: its template is kept")},
        {A::TryTall,TEXT("6 wide at the tall door: too wide for 3, refused")},
        {A::Tower,TEXT("the same 24 cells stack 3 wide and 8 tall")},
        {A::TryTall,TEXT("3 wide and 8 tall passes the tall door: both templates are kept")},
        {A::Long,TEXT("the same 24 cells stretch 8 wide and 3 tall")},
        {A::TryWide,TEXT("8 wide at the wide hatch: too wide for 6, refused")},
        {A::Stand,TEXT("twenty-four stands 4 wide and 6 tall again")}
    };
    ReviewTime+=Dt;
    auto Finish=[&](bool Pass,const TCHAR* Why)
    {
        UE_LOG(LogTemp,Display,TEXT("Twenty-Four trolley review %s beats=%d bars=%d%d templates=%d%d outline=%dx%d completeArt=%d %s"),
            Pass?TEXT("completed"):TEXT("failed"),ReviewStep,int(Puzzle.Unbarred[0]),int(Puzzle.Unbarred[1]),int(Puzzle.Passed[0]),
            int(Puzzle.Passed[1]),Puzzle.Wide(),Puzzle.Tall(),int(bArt),Why);
        bReview=false;
        // The combined public review continues from the map room to the next chapter in story order.
        if (Pass && CoastChapters::WantsNextReview(24) && MapRoom.IsValid())
        {
            Back();
            if (CoastChapters::EnterNext(24,*MapRoom.Get())) return;
            Pass=false;
        }
        LoreCoastPlayRecording::FinishPublicFilm(Pass);
    };
    if (ReviewTime>12.f) {Finish(false,TEXT("timed out"));return;}
    // Let each Twelve come back from the passage and the trolley from its door before the next choice.
    if (ReviewTime<1.1f || Busy>0.f) return;
    if (!bArt) {Finish(false,TEXT("art missing"));return;}
    TSet<FIntVector> Places;
    for (const auto& Unit:Units) if (Unit.IsValid()) Places.Add(FIntVector(Unit->GetRelativeLocation()));
    if (Places.Num()!=24) {Finish(false,TEXT("cells overlap or went missing"));return;}
    // What is on screen must be what the rules say. The same 24 cells stand in the outline's columns and rows
    // on the turning mat, or as two Twelves, 2 wide and 6 tall, at its sides.
    const double Side=80.*.27*.85;
    for (int G=0;G<(Puzzle.Split ? 2 : 1);++G)
    {
        double Least=1e9,Most=-1e9,Lowest=1e9,Highest=-1e9;
        for (int Id=0;Id<24;++Id)
        {
            if (Puzzle.Split && FCoastTwentyFourPuzzle::GroupForCell(Id,true)!=G) continue;
            const FVector At=Units[Id]->GetRelativeLocation();
            Least=FMath::Min(Least,At.X);Most=FMath::Max(Most,At.X);Lowest=FMath::Min(Lowest,At.Z);Highest=FMath::Max(Highest,At.Z);
        }
        const int Columns=Puzzle.Split ? FCoastTwentyFourPuzzle::TwelveWide : Puzzle.Wide();
        const int Rows=Puzzle.Split ? FCoastTwentyFourPuzzle::TwelveTall : Puzzle.Tall();
        const double Middle=Puzzle.Split ? (G ? -152. : 152.) : 0.;
        if (FMath::Abs(Most-Least-(Columns-1)*Side)>.5 || FMath::Abs(Highest-Lowest-(Rows-1)*Side)>.5 || FMath::Abs((Most+Least)*.5-Middle)>1.)
            {Finish(false,TEXT("the cells do not stand in their outline"));return;}
    }
    if (!Cart->GetRelativeLocation().Equals(FVector::ZeroVector,1.)) {Finish(false,TEXT("the trolley is not on its mat"));return;}
    // Each bar is where its door says, a template shows only once the trolley has been through, and
    // Twenty-Four's face shows only in the standing outline.
    for (int D=0;D<2;++D)
    {
        if (!FMath::IsNearlyEqual(Lift[D],Puzzle.Unbarred[D] ? 1.f : 0.f,.02f)) {Finish(false,TEXT("a bar does not show its door"));return;}
        for (const auto& Cell:Card[D])
            if (Cell->IsVisible()!=Puzzle.Passed[D]) {Finish(false,TEXT("a template is out of step"));return;}
    }
    if (WholeFace->IsVisible()!=(!Puzzle.Split && Puzzle.Shape==EShape::Stand)) {Finish(false,TEXT("the face shows on the wrong outline"));return;}
    if (ReviewStep==UE_ARRAY_COUNT(Beats))
    {
        FCoastTwentyFourPuzzle Disk;
        const bool Valid=Restore(Slot,Disk) && Disk.Encode()==Puzzle.Encode() && Disk.Complete() && !Disk.Split &&
            Disk.Shape==EShape::Stand && Disk.Unbarred[0] && Disk.Unbarred[1];
        if (!Valid || !MapRoom.IsValid()) {Finish(false,TEXT("saved templates differ"));return;}
        Back();
        const bool Reopened=Enter(*MapRoom.Get());
        const bool ReturnValid=Reopened && Puzzle.Encode()==Disk.Encode() && HasSavedTemplates() && Lift[0]>.98f && Lift[1]>.98f &&
            Card[0][0]->IsVisible() && Card[1][0]->IsVisible();
        LoreCoastPlayRecording::ScriptedAction(TEXT("reopen the workshop with both doors open and both templates kept"));
        ReviewStep=UE_ARRAY_COUNT(Beats);
        Finish(ReturnValid,ReturnValid?TEXT("reopened"):TEXT("reopen differs"));
        return;
    }
    const auto& Beat=Beats[ReviewStep];
    // A barred door cannot be tried and only a Twelve fits the passage; a door is passed only by the outline
    // that fits it in width and in height.
    if (ReviewStep==0 && (Can(A::TryWide) || Can(A::TryTall) || Can(A::UnbarWide) || Can(A::UnbarTall)))
        {Finish(false,TEXT("a barred door opened without a Twelve"));return;}
    if (ReviewStep==2 && (!Puzzle.Unbarred[0] || Puzzle.Unbarred[1] || Can(A::TryWide))) {Finish(false,TEXT("the wrong bar was lifted"));return;}
    if (ReviewStep==5 && (Puzzle.Passed[0] || Puzzle.TriedMisfit()!=EMisfit::TooTall)) {Finish(false,TEXT("an outline 6 tall passed a hatch 4 tall"));return;}
    if (ReviewStep==7 && (!Puzzle.Passed[0] || Puzzle.Passed[1] || Puzzle.TriedMisfit()!=EMisfit::None))
        {Finish(false,TEXT("the outline that fits the hatch was refused"));return;}
    if (ReviewStep==8 && (Puzzle.Passed[1] || Puzzle.TriedMisfit()!=EMisfit::TooWide)) {Finish(false,TEXT("an outline 6 wide passed a door 3 wide"));return;}
    if (ReviewStep==10 && !Puzzle.Complete()) {Finish(false,TEXT("the outline that fits the tall door was refused"));return;}
    if (ReviewStep==12 && Puzzle.TriedMisfit()!=EMisfit::TooWide) {Finish(false,TEXT("an outline 8 wide passed a hatch 6 wide"));return;}
    if (!Can(Beat.Action)) {Finish(false,Beat.Mark);return;}
    if (!LoreCoastPlayRecording::ScriptedAction(Beat.Mark)) {Finish(false,TEXT("recorder refused the action"));return;}
    Use(Beat.Action);
    ++ReviewStep;ReviewTime=0.f;
}
#endif
