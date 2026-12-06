#include "CoastTwentyOneOverlook.h"
#include "CoastSeed.h"
#include "CoastEighteenLock.h"
#include "CoastFifteenHarbor.h"
#include "CoastMapRoom.h"
#include "CoastNineBench.h"
#include "CoastSaveSlot.h"
#include "CoastTenWindows.h"
#include "CoastTwelveCrane.h"
#include "CoastTwentyGarden.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#define LOCTEXT_NAMESPACE "CoastTwentyOneOverlook"
using Action=FCoastTwentyOnePuzzle::EAction;
using EWay=FCoastTwentyOnePuzzle::EWay;

namespace
{
const TCHAR* OverlookSlotName=TEXT("LoreCoastTwentyOneOverlook01");
}

ACoastTwentyOneOverlook::ACoastTwentyOneOverlook()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Garden overlook")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Overlook camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9): the twenty-mark path
    // from left to right, the chart table behind it and the inlet at the front right. The camera
    // sits low so that tall Twenty does not lean at the frame's side.
    Lens->SetRelativeLocation({0,-430,190});
    Lens->SetRelativeRotation((FVector(0,30,45)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Overlook sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.72f);
}

bool ACoastTwentyOneOverlook::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    // Twenty-One follows Twenty's walked trail through the overlook gate.
    if (!Controller || Controller->GetViewTarget()!=&Room || !Room.HasSavedCourtyardInvitation() ||
        !ACoastNineBench::HasSavedPhrase() || !ACoastTenWindows::HasSavedDuet() || !ACoastTwelveCrane::HasSavedCrates() ||
        !ACoastFifteenHarbor::HasSavedExhibit() || !ACoastEighteenLock::HasSavedBridge() || !ACoastTwentyGarden::HasSavedTrail()) return false;
    if (TActorIterator<ACoastTwentyOneOverlook> It{World}; It) {It->Open(Room);return true;}
    if (auto* Overlook=World->SpawnActor<ACoastTwentyOneOverlook>(FVector(21830,-15700,28),FRotator(0,180,0)))
    {
        Overlook->Open(Room);return true;
    }
    return false;
}

void ACoastTwentyOneOverlook::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(OverlookSlotName);
    FCoastTwentyOnePuzzle Saved;
    bReadOnly=false;
    if (UGameplayStatics::DoesSaveGameExist(Slot,0))
    {
        if (Restore(Slot,Saved)) {Puzzle=Saved;bWriteFailed=false;}
        else bReadOnly=true;
    }
    if (!Panel.IsValid())
    {
        Build();BuildCast();EnableInput(Player.Get());Controls();
    }
    if (!Puzzle.Active) Puzzle.Use(Action::Begin,true);
    Pose=-1;WalkClock=-1.f;Busy=0.f;TryClock=-1.f;MissClock=-1.f;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastTwentyOneReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastTwentyOneOverlook::HasSavedSurvey()
{
    const auto Name=CoastSaveSlot(OverlookSlotName);
    FCoastTwentyOnePuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastTwentyOneOverlook::Restore(const FString& Name,FCoastTwentyOnePuzzle& Into)
{
    TArray<uint8> Bytes;FCoastTwentyOnePuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastTwentyOnePuzzle::Decode(Record,Into);
}

void ACoastTwentyOneOverlook::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastTwentyOneOverlook::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastTwentyOneOverlook::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while the ribbon unrolls, One tries a way or Twenty-One walks.
    if (Busy>0.f || WalkClock>=0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastTwentyOneOverlook::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    Puzzle.Use(A,true);
    switch (A)
    {
    case Action::Stretch: case Action::Rewind: Busy=.7f; break;
    case Action::StepNorth: case Action::StepEast:
        // One tries the way, meets the hedge or the rail, and comes back.
        TryWay=int(FCoastTwentyOnePuzzle::WayFor(A));TryClock=0.f;Busy=.9f;
        break;
    case Action::StepSouth: Busy=.9f; break;
    case Action::TraceNorth: case Action::TraceEast:
        MissWay=int(FCoastTwentyOnePuzzle::WayFor(A));MissClock=0.f;Busy=.8f;
        break;
    case Action::TraceSouth: Busy=.8f; break;
    case Action::Walk: WalkClock=0.f; break;
    default: break;
    }
    Sound(A);Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Twenty-One overlook action=%d split=%d ribbon=%d marks=%d oneAtEnd=%d tried=%u flagged=%d traced=%d walked=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.AtRibbon),Puzzle.Marks(),int(Puzzle.OneAtEnd),Puzzle.Tried,int(Puzzle.Flagged),
        int(Puzzle.Traced),int(Puzzle.Walked));
}

void ACoastTwentyOneOverlook::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    StopWalking();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastTwentyOneOverlook::StopWalking()
{
    if (Cue) Cue->Stop();
    WalkClock=-1.f;
}

int ACoastTwentyOneOverlook::WalkMark() const
{
    if (WalkClock<0.f) return -1;
    return FMath::Min(FCoastTwentyOnePuzzle::Old,FMath::FloorToInt(WalkClock/WalkBeat));
}

void ACoastTwentyOneOverlook::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    Busy=FMath::Max(0.f,Busy-Dt);
    if (WalkClock>=0.f)
    {
        WalkClock+=Dt;
        // Twenty-One stands a moment on the new end before stepping back.
        if (WalkClock>=WalkBeat*FCoastTwentyOnePuzzle::Cells+1.2f) WalkClock=-1.f;
    }
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}

void ACoastTwentyOneOverlook::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastTwentyOneOverlook::Hint() const
{
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The overlook works for this visit. Your survey could not be saved.");
    if (WalkClock>=0.f) return LOCTEXT("Walking","Twenty-One walks the measured route: five, ten, fifteen, twenty, and one step more.");
    if (!P.Split)
    {
        if (P.Complete()) return LOCTEXT("Done","The shared map shows the inlet path and its bend. Twenty-One can walk the measured route again: twenty marks and one more.");
        if (P.Traced) return LOCTEXT("ReadyWalk","The chart shows the bend. Walk the measured route: twenty marks and one more.");
        if (P.Stretched>0) return LOCTEXT("Half","Twenty-One is whole again, but the survey is not finished. Split Twenty-One to go on.");
        return LOCTEXT("Meet","Twenty-One has reached the garden overlook, where the old map’s path ends at twenty marks. Could Twenty-One become two friends: one to hold the old ribbon, and one to look beyond it?");
    }
    if (!P.Laid())
    {
        if (!P.AtRibbon) return LOCTEXT("Two","Twenty and One: 20 + 1 = 21. Twenty can hold the old twenty-mark survey ribbon.");
        if (P.Stretched==0) return LOCTEXT("Stretch","Twenty holds the ribbon. Stretch it along the path, five marks at a time.");
        return FText::Format(LOCTEXT("Counting","{0} of 20 marks are measured. Keep counting in fives."),FText::AsNumber(P.Marks()));
    }
    if (!P.Flagged)
    {
        if (!P.OneAtEnd) return LOCTEXT("ToEnd","Twenty marks: the ribbon ends where the old map ends. One can walk to its end.");
        const bool North=P.HasTried(EWay::North),East=P.HasTried(EWay::East);
        if (North && East) return LOCTEXT("OneLeft","The hedge closes the north and the rail closes the east. One way is left.");
        if (North) return LOCTEXT("NotNorth","North is all hedge. Try another way.");
        if (East) return LOCTEXT("NotEast","East is the overlook rail. Try another way.");
        return LOCTEXT("Beyond","One stands on mark twenty. Is there a step beyond the old map? Try north, east or south.");
    }
    if (!P.Traced)
        return P.MissedTrace() ? LOCTEXT("Missed","That does not match the ground. One stepped south, toward the inlet.") :
            LOCTEXT("Trace","One has marked the new end, one step past the old map: 20 + 1 = 21. Trace that bend on the chart, the way it lies on the ground.");
    return LOCTEXT("Rejoin","The chart shows the bend to the south. Rejoin Twenty-One to walk the measured route.");
}

FText ACoastTwentyOneOverlook::Reading() const
{
    const auto& P=Puzzle;
    if (!P.Split && P.Stretched==0) return FText::GetEmpty();
    return FText::Format(LOCTEXT("Read","Ribbon {0} of 20 marks · new end {1} · chart {2}"),FText::AsNumber(P.Marks()),
        P.Flagged ? LOCTEXT("Found","marked to the south, mark 21") : LOCTEXT("NotFound","not found"),
        P.Traced ? LOCTEXT("TracedText","shows the bend") : LOCTEXT("OldMap","still the old map"));
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastTwentyOneOverlook::SeedComplete()
{
    using A=FCoastTwentyOnePuzzle::EAction;
    FCoastTwentyOnePuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::TwentyToRibbon,A::Stretch,A::Stretch,A::Stretch,A::Stretch,A::OneToEnd,A::StepSouth,A::TraceSouth,A::Regroup,A::Walk},CoastSaveSlot(OverlookSlotName),TEXT("Twenty-One"));
}
#endif

#undef LOCTEXT_NAMESPACE
