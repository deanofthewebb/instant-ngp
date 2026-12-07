#include "CoastThirtyFiveSignal.h"
#include "CoastSeed.h"
#include "CoastChapters.h"
#include "CoastMapRoom.h"
#include "CoastSaveSlot.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#define LOCTEXT_NAMESPACE "CoastThirtyFiveSignal"
using Action=FCoastThirtyFivePuzzle::EAction;
using ERefusal=FCoastThirtyFivePuzzle::ERefusal;
using ThirtyFive=FCoastThirtyFivePuzzle;

namespace
{
const TCHAR* SignalSlotName=TEXT("LoreCoastThirtyFiveSignal01");
}

ACoastThirtyFiveSignal::ACoastThirtyFiveSignal()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Signal terrace")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Signal camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9), looking across the inlet
    // from the near bank: the strip keys and the reply lamps in front, the thirty-mark strip at the
    // water's edge above the friends' heads, and the far bank's beacon above the strip.
    // Close enough that the cast, the reply lamps and the cabinet fill the frame, aimed low enough that the
    // terrace floor does not take the lower half of the picture.
    Lens->SetRelativeLocation({0,-300,150});
    Lens->SetRelativeRotation((FVector(0,60,43)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Signal sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.7f);
}

bool ACoastThirtyFiveSignal::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    if (!Controller || Controller->GetViewTarget()!=&Room || !CoastChapters::Unlocked(35)) return false;
    if (TActorIterator<ACoastThirtyFiveSignal> It{World}; It) {It->Open(Room);return true;}
    if (auto* Terrace=World->SpawnActor<ACoastThirtyFiveSignal>(FVector(21830,-24100,28),FRotator(0,180,0)))
    {
        Terrace->Open(Room);return true;
    }
    return false;
}

void ACoastThirtyFiveSignal::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(SignalSlotName);
    FCoastThirtyFivePuzzle Saved;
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
    Pose=-1;Busy=0.f;RunClock=-1.f;PortClock=-1.f;PlayClock=-1.f;HopClock=-1.f;ReachClock=-1.f;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastThirtyFiveReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastThirtyFiveSignal::HasSavedReply()
{
    const auto Name=CoastSaveSlot(SignalSlotName);
    FCoastThirtyFivePuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastThirtyFiveSignal::Restore(const FString& Name,FCoastThirtyFivePuzzle& Into)
{
    TArray<uint8> Bytes;FCoastThirtyFivePuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastThirtyFivePuzzle::Decode(Record,Into);
}

void ACoastThirtyFiveSignal::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastThirtyFiveSignal::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastThirtyFiveSignal::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while a run is counted, the scanner looks at a port or the reply crosses the inlet.
    if (Busy>0.f || PlayClock>=0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastThirtyFiveSignal::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    const bool WasFound=Puzzle.Found,WasAccepted=Puzzle.Accepted(),WasComplete=Puzzle.Complete();
    const int LampsBefore=Puzzle.Answered;
    Puzzle.Use(A,true);
    if (A==Action::Regroup) Busy=.9f;
    else if (ThirtyFive::IsPort(A))
    {
        // The scanner counts the port's lamps through its viewer and then gives its verdict.
        PortShown=ThirtyFive::PortFor(A);PortClock=0.f;Busy=PortLength+.1f;
    }
    else if (ThirtyFive::IsRun(A))
    {
        // Thirty lights the run mark by mark. Then Five's next lamp climbs as high as the run is long, or the run goes dark again.
        RunShown=ThirtyFive::RunFor(A);bRunKept=Puzzle.Answered>LampsBefore;
        RunSpan=MarkTick*float(ThirtyFive::Length[RunShown])+.95f;
        RunClock=0.f;HopClock=0.f;Busy=RunSpan+.1f;
    }
    else if (A==Action::TakeBack) {ReachClock=0.f;Busy=.7f;}
    else if (A==Action::Play) PlayClock=0.f;
    Sound(A,(Puzzle.Found && !WasFound) || (Puzzle.Accepted() && !WasAccepted) || (Puzzle.Complete() && !WasComplete));Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Thirty-Five signal action=%d split=%d found=%d ruled=%d%d lamps=%d marks=%d played=%d refused=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.Found),int(Puzzle.Ruled[0]),int(Puzzle.Ruled[1]),Puzzle.Answered,Puzzle.MarksAnswered(),
        int(Puzzle.Played),int(Puzzle.Refused()));
}

void ACoastThirtyFiveSignal::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    if (Cue) Cue->Stop();
    PlayClock=-1.f;
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastThirtyFiveSignal::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    Busy=FMath::Max(0.f,Busy-Dt);
    if (PlayClock>=0.f)
    {
        PlayClock+=Dt;
        if (PlayClock>=PlayLength) PlayClock=-1.f;
    }
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}

void ACoastThirtyFiveSignal::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastThirtyFiveSignal::RunName(int Run)
{
    switch (Run)
    {
    case 0: return LOCTEXT("RunFirst","first");
    case 1: return LOCTEXT("RunSecond","second");
    case 2: return LOCTEXT("RunThird","third");
    case 3: return LOCTEXT("RunFourth","fourth");
    default: return LOCTEXT("RunFifth","fifth");
    }
}

FText ACoastThirtyFiveSignal::Hint() const
{
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The signal terrace works for this visit. Your reply could not be saved.");
    if (PlayClock>=0.f)
        return PlayClock<FarLead ? LOCTEXT("Playing","Thirty-Five plays the reply across the inlet, one lamp for each run: 2, 4, 6, 8 and 10 make thirty.") :
            LOCTEXT("Answering","The far beacon answers, and its lamps light the way to Moon Deck.");
    switch (P.Refused())
    {
    case ERefusal::Few:
        return LOCTEXT("Few","That port has only three lamps. The signal has five runs, so two runs would get no answer. Try another port.");
    case ERefusal::Many:
        return LOCTEXT("Many","That port has six lamps. The signal has five runs, so one lamp would have nothing to answer. Try another port.");
    case ERefusal::Dark:
        return FText::Format(LOCTEXT("Dark","The {0} run has {1} marks. Five cannot answer it yet: her lamps stay dark until the blue scanner finds their port."),
            RunName(P.Lit()),FText::AsNumber(ThirtyFive::Length[P.Lit()]));
    case ERefusal::Longer:
        return FText::Format(LOCTEXT("Longer","The {0} run has {1} marks, and a shorter run is still waiting. The reply climbs from the shortest run to the longest."),
            RunName(P.Lit()),FText::AsNumber(ThirtyFive::Length[P.Lit()]));
    default: break;
    }
    if (!P.Split)
    {
        if (P.Complete())
            return LOCTEXT("Done","The inlet has its answer, and the lamps on the far bank show the way to Moon Deck. Thirty-Five can play the reply again.");
        if (P.Accepted()) return LOCTEXT("ReadyPlay","Thirty-Five is whole again: 30 + 5 = 35. Play the reply across the inlet.");
        if (P.Answered>0) return LOCTEXT("Half","Thirty-Five is whole again, but the reply is not finished. Split Thirty-Five so that Thirty and Five can go on.");
        if (P.Found)
            return LOCTEXT("FoundWhole","The port with five lamps matches the five runs. Now split Thirty-Five: Thirty has a cell for every mark on the strip, and Five has a cell for every reply lamp.");
        if (P.Ruled[0] || P.Ruled[1])
            return LOCTEXT("CountRuns","Count the runs on the signal strip. The blue scanner is looking for the port with one lamp for every run.");
        return LOCTEXT("Meet","Thirty-Five has brought the inlet's signal to the blue scanner: thirty marks on the strip, in runs. Count the runs, then point the scanner at the port with a lamp for every run.");
    }
    if (P.Played) return LOCTEXT("KeptSplit","The reply is kept. Rejoin Thirty-Five to play it across the inlet again.");
    if (P.Accepted())
        return LOCTEXT("Accepted","Five lamps answer five runs, from the shortest to the longest: 2 + 4 + 6 + 8 + 10 = 30. Rejoin Thirty-Five to play the reply across the inlet.");
    if (!P.Found)
        return LOCTEXT("SplitDark","Thirty stands at the strip keys, and Five at the dark reply lamps. Light a run to count its marks, and point the blue scanner at the port with a lamp for every run.");
    if (P.Answered==0)
        return LOCTEXT("Choose","30 + 5 = 35. Choose a run: Thirty lights it on the strip, and Five answers it with her next lamp. The reply climbs from the shortest run to the longest.");
    return FText::Format(LOCTEXT("More","{0} of 5 lamps are lit, and {1} of 30 marks are answered. Which of the runs still waiting is the shortest?"),
        FText::AsNumber(P.Answered),FText::AsNumber(P.MarksAnswered()));
}

FText ACoastThirtyFiveSignal::Reading() const
{
    const auto& P=Puzzle;
    if (!P.Split && !P.Found && !P.Ruled[0] && !P.Ruled[1]) return FText::GetEmpty();
    const int RuledOut=int(P.Ruled[0])+int(P.Ruled[1]);
    const FText Port=P.Found ? LOCTEXT("PortFound","Port: five lamps for five runs") :
        RuledOut>0 ? FText::Format(LOCTEXT("PortRuled","Port: {0} ruled out, not found yet"),FText::AsNumber(RuledOut)) :
        LOCTEXT("PortNone","Port: not found yet");
    FText Sum;
    switch (P.Answered)
    {
    case 1: Sum=LOCTEXT("Sum1","2"); break;
    case 2: Sum=LOCTEXT("Sum2","2 + 4"); break;
    case 3: Sum=LOCTEXT("Sum3","2 + 4 + 6"); break;
    case 4: Sum=LOCTEXT("Sum4","2 + 4 + 6 + 8"); break;
    case 5: Sum=LOCTEXT("Sum5","2 + 4 + 6 + 8 + 10"); break;
    default: break;
    }
    const FText Reply=P.Answered==0 ? LOCTEXT("ReplyNone","reply: no lamps lit") :
        FText::Format(LOCTEXT("ReplySum","reply: {0} = {1} of 30 marks"),Sum,FText::AsNumber(P.MarksAnswered()));
    if (P.Lit()<0) return FText::Format(LOCTEXT("Read","{0} · {1}"),Port,Reply);
    return FText::Format(LOCTEXT("ReadRun","{0} · {1} · the {2} run has {3} marks"),Port,Reply,RunName(P.Lit()),
        FText::AsNumber(ThirtyFive::Length[P.Lit()]));
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastThirtyFiveSignal::SeedComplete()
{
    using A=FCoastThirtyFivePuzzle::EAction;
    FCoastThirtyFivePuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::PortBottom,A::Regroup,A::RunB,A::RunD,A::RunA,A::RunE,A::RunC,A::Regroup,A::Play},CoastSaveSlot(SignalSlotName),TEXT("Thirty-Five"));
}
#endif

#undef LOCTEXT_NAMESPACE
