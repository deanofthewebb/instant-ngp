#include "CoastThirtySixFloor.h"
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

#define LOCTEXT_NAMESPACE "CoastThirtySixFloor"
using Action=FCoastThirtySixPuzzle::EAction;

namespace
{
const TCHAR* FloorSlotName=TEXT("LoreCoastThirtySixFloor01");
}

ACoastThirtySixFloor::ACoastThirtySixFloor()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Festival pavilion")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Pavilion camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9): the planning table on
    // the lawn in front, and behind it the pavilion deck with the clear mat and both floor latches.
    // The camera sits low so that the Eighteens on their latches do not lean at the frame's sides.
    Lens->SetRelativeLocation({0,-430,190});
    Lens->SetRelativeRotation((FVector(0,30,45)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Pavilion sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.7f);
}

bool ACoastThirtySixFloor::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    if (!Controller || Controller->GetViewTarget()!=&Room || !CoastChapters::Unlocked(36)) return false;
    if (TActorIterator<ACoastThirtySixFloor> It{World}; It) {It->Open(Room);return true;}
    if (auto* Pavilion=World->SpawnActor<ACoastThirtySixFloor>(FVector(21830,-25500,28),FRotator(0,180,0)))
    {
        Pavilion->Open(Room);return true;
    }
    return false;
}

void ACoastThirtySixFloor::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(FloorSlotName);
    FCoastThirtySixPuzzle Saved;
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
    Pose=-1;Busy=0.f;Trip=1.f;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastThirtySixReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastThirtySixFloor::HasSavedPlan()
{
    const auto Name=CoastSaveSlot(FloorSlotName);
    FCoastThirtySixPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastThirtySixFloor::Restore(const FString& Name,FCoastThirtySixPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastThirtySixPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastThirtySixPuzzle::Decode(Record,Into);
}

void ACoastThirtySixFloor::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastThirtySixFloor::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastThirtySixFloor::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while the plan turns, the walker is on the way or the bolts go home.
    if (Busy>0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastThirtySixFloor::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    const bool WasFreed=Puzzle.Freed;
    Puzzle.Use(A,true);
    switch (A)
    {
    case Action::Turn: SpinGoal+=90.f;Busy=.85f; break;
    case Action::TurnBack: SpinGoal-=90.f;Busy=.85f; break;
    case Action::Walk: Trip=0.f;Busy=2.9f; break;
    case Action::Lock: Busy=.9f; break;
    default: break;
    }
    Sound(A,Puzzle.Freed && !WasFreed);Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Thirty-Six floor action=%d split=%d hold=%d%d freed=%d turn=%d fits=%d wrong=%d walked=%d locked=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.Hold[0]),int(Puzzle.Hold[1]),int(Puzzle.Freed),Puzzle.Turn,int(Puzzle.Fits()),
        int(Puzzle.Wrong()),int(Puzzle.Walked),int(Puzzle.Locked));
}

void ACoastThirtySixFloor::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    if (Cue) Cue->Stop();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastThirtySixFloor::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    Busy=FMath::Max(0.f,Busy-Dt);
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}

void ACoastThirtySixFloor::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastThirtySixFloor::Hint() const
{
    using EPiece=FCoastThirtySixPuzzle::EPiece;
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The pavilion works for this visit. Your floor plan could not be saved.");
    if (Trip<1.f) return LOCTEXT("Walking","In at the door, along the aisle and up to the listening bench: the way is clear.");
    if (P.Split)
    {
        if (P.Locked) return LOCTEXT("SplitLocked","The plan is locked for the evening show, so the latches have nothing left to hold. Rejoin Thirty-Six.");
        if (P.Freed) return LOCTEXT("FreedNow","Both latches were held at once, and the floor plan has come free. Rejoin Thirty-Six on the clear planning mat to turn it.");
        if (P.Held()==1) return LOCTEXT("OneHeld","One latch is held, but the plan stays put. The other latch needs its Eighteen at the same time.");
        return LOCTEXT("Two","Two Eighteens: 18 + 18 = 36. Send an Eighteen to stand on each floor latch.");
    }
    if (P.Locked)
        return LOCTEXT("Done","The floor plan is locked for the evening show: a screen, an aisle and a listening bench on thirty-six positions. The route can be walked again whenever you like.");
    if (!P.Freed)
        return LOCTEXT("Meet","Thirty-Six has come to the festival pavilion. Its floor plan is held still by two floor latches, one on each side, and each latch needs somebody standing on it. Could Thirty-Six become two friends?");
    switch (P.Wrong())
    {
    case EPiece::Aisle:
        return LOCTEXT("WrongAisle","The plan has thirty-six positions, six rows of six, like Thirty-Six. But its aisle misses the door by one step. Turn the plan a quarter turn at a time until all three pieces fit.");
    case EPiece::Bench:
        return LOCTEXT("WrongBench","Now the listening bench sits in the doorway, and nobody could come in. Turn the plan again.");
    case EPiece::Screen:
        return FCoastThirtySixPuzzle::ScreenInDoorway(P.Turn) ?
            LOCTEXT("WrongScreenDoor","Now the screen stands across the door and looks at the side wall. It should face the audience steps. Turn the plan again.") :
            LOCTEXT("WrongScreen","The screen looks away from the audience steps. Turn the plan again.");
    default: break;
    }
    if (P.Walked) return LOCTEXT("ReadyLock","The route works: in at the door, along the aisle and up to the listening bench. Lock the plan for the evening show.");
    return LOCTEXT("Fits","It fits: the screen faces the audience steps, the aisle meets the door, and the bench keeps out of the doorway. Walk the route before the plan is locked.");
}

FText ACoastThirtySixFloor::Reading() const
{
    const auto& P=Puzzle;
    if (!P.Freed)
        return P.Split ? FText::Format(LOCTEXT("ReadLatches","Floor latches held: {0} of 2 · the plan is held still"),FText::AsNumber(P.Held())) :
            FText::GetEmpty();
    const FText Plan=FText::Format(LOCTEXT("Read","6 × 6 = 36 positions · screen {0} · aisle {1} · bench {2} · route {3}"),
        FCoastThirtySixPuzzle::ScreenFacesSteps(P.Turn) ? LOCTEXT("ScreenYes","faces the steps") : LOCTEXT("ScreenNo","looks away"),
        FCoastThirtySixPuzzle::AisleMeetsDoor(P.Turn) ? LOCTEXT("AisleYes","meets the door") : LOCTEXT("AisleNo","misses the door"),
        FCoastThirtySixPuzzle::BenchInDoorway(P.Turn) ? LOCTEXT("BenchNo","in the doorway") : LOCTEXT("BenchYes","clear of the door"),
        P.Walked ? LOCTEXT("RouteYes","walked") : LOCTEXT("RouteNo","not walked yet"));
    return P.Locked ? FText::Format(LOCTEXT("ReadLocked","{0} · plan locked"),Plan) : Plan;
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastThirtySixFloor::SeedComplete()
{
    using A=FCoastThirtySixPuzzle::EAction;
    FCoastThirtySixPuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::LeftLatch,A::RightLatch,A::Regroup,A::TurnBack,A::Walk,A::Lock},CoastSaveSlot(FloorSlotName),TEXT("Thirty-Six"));
}
#endif

#undef LOCTEXT_NAMESPACE
