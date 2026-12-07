#include "CoastFiftyPostcard.h"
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

#define LOCTEXT_NAMESPACE "CoastFiftyPostcard"
using Action=FCoastFiftyPuzzle::EAction;

namespace
{
const TCHAR* PostcardSlotName=TEXT("LoreCoastFiftyPostcard01");
}

ACoastFiftyPostcard::ACoastFiftyPostcard()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Moon deck")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Postcard camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9): the paper screen on the
    // left, the reply board on the right, Fifty between them and the promenade beyond.
    Lens->SetRelativeLocation({0,-430,190});
    Lens->SetRelativeRotation((FVector(0,30,45)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Voice=CreateDefaultSubobject<UAudioComponent>(TEXT("Closing phrase"));
    Voice->SetupAttachment(GetRootComponent());
    Voice->bAutoActivate=false;
    Voice->SetVolumeMultiplier(.78f);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Moon deck sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.66f);
}

bool ACoastFiftyPostcard::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    if (!Controller || Controller->GetViewTarget()!=&Room || !CoastChapters::Unlocked(50)) return false;
    if (TActorIterator<ACoastFiftyPostcard> It{World}; It) {It->Open(Room);return true;}
    if (auto* Deck=World->SpawnActor<ACoastFiftyPostcard>(FVector(21830,-32500,28),FRotator(0,180,0)))
    {
        Deck->Open(Room);return true;
    }
    return false;
}

void ACoastFiftyPostcard::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(PostcardSlotName);
    FCoastFiftyPuzzle Saved;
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
    Pose=-1;Busy=0.f;HopClock=-1.f;PlayClock=-1.f;ReplyClock=-1.f;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastFiftyReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastFiftyPostcard::HasSavedPerformance()
{
    const auto Name=CoastSaveSlot(PostcardSlotName);
    FCoastFiftyPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastFiftyPostcard::Restore(const FString& Name,FCoastFiftyPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastFiftyPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastFiftyPuzzle::Decode(Record,Into);
}

void ACoastFiftyPostcard::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastFiftyPostcard::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastFiftyPostcard::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while a step unfolds, a cue finds its place or Fifty plays.
    if (PlayClock>=0.f || Busy>0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastFiftyPostcard::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    Puzzle.Use(A,true);
    if (A==Action::Closing) PlayClosing();
    else Respond(A);
    Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Fifty postcard action=%d split=%d steps=%d cues=%d parts=%d ready=%d closed=%d"),
        int(A),int(Puzzle.Split),Puzzle.Folded,Puzzle.Placed(),Puzzle.Parts(),int(Puzzle.Ready()),int(Puzzle.Closed));
}

void ACoastFiftyPostcard::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    StopPlaying();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastFiftyPostcard::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    Busy=FMath::Max(0.f,Busy-Dt);
    if (PlayClock>=0.f)
    {
        PlayClock+=Dt;
        if (PlayClock>=PlayLength) StopPlaying();
    }
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}

void ACoastFiftyPostcard::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastFiftyPostcard::CueName(FCoastFiftyPuzzle::ECue Kind)
{
    using C=FCoastFiftyPuzzle::ECue;
    return Kind==C::Knock ? LOCTEXT("CueKnock","knock") : Kind==C::Slap ? LOCTEXT("CueSlap","slap") :
        Kind==C::Horn ? LOCTEXT("CueHorn","horn") : Kind==C::Bell ? LOCTEXT("CueBell","bell") :
        Kind==C::Gull ? LOCTEXT("CueGull","gull") : FText::GetEmpty();
}

FText ACoastFiftyPostcard::Hint() const
{
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The moon deck works for this visit. Your performance could not be saved.");
    if (PlayClock>=0.f) return LOCTEXT("Playing","Fifty plays the closing phrase: ten notes for ten columns of five, and the promenade lights up lamp by lamp.");
    if (ReplyClock>=0.f) return LOCTEXT("Replying","The listening platform plays the harbor reply through in the Navigator’s order.");
    if (!P.Split)
    {
        // The last line of the main story.
        if (P.Closed && P.Ready())
            return LOCTEXT("Done","That is the whole coast story, from a light on the shore to a postcard you can walk through. The promenade is lit, the crew is all here, and you are welcome back any time.");
        if (P.Closed) return LOCTEXT("Kept","The coast keeps your first performance. Split Fifty to finish both projects again, and Fifty can play the closing phrase once more.");
        if (P.Ready()) return LOCTEXT("Close","Both projects are on view: five steps on the paper screen and five cues in the harbor reply. Fifty, play the closing phrase.");
        if (P.Parts()>0) return LOCTEXT("Half","Fifty is whole again, but the performance is not ready. Split Fifty so each Twenty-Five can finish its project.");
        return LOCTEXT("Meet","Fifty stands between the paper screen and the listening platform. Could Fifty become two friends, one for each?");
    }
    if (P.Ready()) return LOCTEXT("Rejoin","Five steps and five cues: both projects are finished. Rejoin Fifty for the closing phrase.");
    if (P.Parts()==0)
        return LOCTEXT("Two","Two Twenty-Fives: 25 + 25 = 50. Explorer, perform the fold-and-shadow sequence at the paper screen. Navigator, arrange the harbor reply on the listening platform.");
    if (P.Performed())
        return FText::Format(LOCTEXT("ScreenDone","The paper screen shows all five steps. Navigator, the harbor reply needs {0} more: every cue is used once, in the order you choose."),
            FText::AsNumber(FCoastFiftyPuzzle::Cues-P.Placed()));
    if (P.Arranged())
        return FText::Format(LOCTEXT("ReplyDone","The harbor reply holds all five cues. Explorer, the paper screen needs {0} more of its five steps."),
            FText::AsNumber(FCoastFiftyPuzzle::Steps-P.Folded));
    return FText::Format(LOCTEXT("Going","Explorer: {0} of 5 steps are on the paper screen. Navigator: {1} of 5 cues are in the reply, each used once. Either of you can go on, or take one back."),
        FText::AsNumber(P.Folded),FText::AsNumber(P.Placed()));
}

FText ACoastFiftyPostcard::Reading() const
{
    const auto& P=Puzzle;
    if (PlayClock>=0.f)
        return FText::Format(LOCTEXT("ReadNotes","Closing phrase: note {0} of 10 · 10 columns × 5 = 50"),FText::AsNumber(FMath::Max(0,SoundingNote())+1));
    if (!P.Split && P.Parts()==0 && !P.Closed) return FText::GetEmpty();
    const FText Count=FText::Format(LOCTEXT("Read","Paper screen {0} of 5 steps · harbor reply {1} of 5 cues · {2} of 10 parts ready · 25 + 25 = 50"),
        FText::AsNumber(P.Folded),FText::AsNumber(P.Placed()),FText::AsNumber(P.Parts()));
    if (P.Placed()==0) return Count;
    // The Navigator reads the reply in its order.
    FText Order=CueName(P.Reply[0]);
    for (int K=1;K<P.Placed();++K) Order=FText::Format(LOCTEXT("Then","{0}, {1}"),Order,CueName(P.Reply[K]));
    return FText::Format(LOCTEXT("ReadReply","{0} · reply: {1}"),Count,Order);
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastFiftyPostcard::SeedComplete()
{
    using A=FCoastFiftyPuzzle::EAction;
    FCoastFiftyPuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::Step,A::Step,A::Step,A::Step,A::Step,A::Bell,A::Knock,A::Slap,A::Gull,A::Horn,A::Regroup,A::Closing},CoastSaveSlot(PostcardSlotName),TEXT("Fifty"));
}
#endif

#undef LOCTEXT_NAMESPACE
