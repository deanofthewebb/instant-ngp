#include "CoastTenWindows.h"
#include "CoastSeed.h"
#include "CoastMapRoom.h"
#include "CoastNineBench.h"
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

#define LOCTEXT_NAMESPACE "CoastTenWindows"
using Action=FCoastTenPuzzle::EAction;

namespace
{
const TCHAR* DuetSlotName=TEXT("LoreCoastTenDuet01");
}

ACoastTenWindows::ACoastTenWindows()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Duet corner")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Duet camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 57 degrees across a 4:3 iPad (vertical field held against 16:9): both sills and Ten between them.
    Lens->SetRelativeLocation({0,-332,156});
    Lens->SetRelativeRotation((FVector(0,32,102)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(72);
    Voice=CreateDefaultSubobject<UAudioComponent>(TEXT("Duet horns"));
    Voice->SetupAttachment(GetRootComponent());
    Voice->bAutoActivate=false;
    Voice->SetVolumeMultiplier(.78f);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Duet feedback"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.62f);
}

bool ACoastTenWindows::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    // Ten follows Nine's kept phrase.
    if (!Controller || Controller->GetViewTarget()!=&Room || !Room.HasSavedCourtyardInvitation() ||
        !ACoastNineBench::HasSavedPhrase()) return false;
    if (TActorIterator<ACoastTenWindows> It{World}; It) {It->Open(Room);return true;}
    if (auto* Corner=World->SpawnActor<ACoastTenWindows>(FVector(21830,-8800,28),FRotator(0,180,0)))
    {
        Corner->Open(Room);return true;
    }
    return false;
}

void ACoastTenWindows::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(DuetSlotName);
    FCoastTenPuzzle Saved;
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
    Pose=-1;SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastTenReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastTenWindows::HasSavedDuet()
{
    const auto Name=CoastSaveSlot(DuetSlotName);
    FCoastTenPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.HasKept;
}

bool ACoastTenWindows::SavedVerses(std::array<FCoastTenPuzzle::FPhrase,2>& Out)
{
    FCoastTenPuzzle Saved;
    if (!UGameplayStatics::DoesSaveGameExist(CoastSaveSlot(DuetSlotName),0) ||
        !Restore(CoastSaveSlot(DuetSlotName),Saved) || !Saved.HasKept) return false;
    Out=Saved.Kept;return true;
}

bool ACoastTenWindows::Restore(const FString& Name,FCoastTenPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastTenPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastTenPuzzle::Decode(Record,Into);
}

void ACoastTenWindows::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastTenWindows::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastTenWindows::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    if (PlayClock>=0.f) return false;
    if (A==Action::Listen && !Puzzle.Split) return Puzzle.HasKept;
    return Puzzle.Can(A,true);
}

void ACoastTenWindows::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    if (A==Action::Listen && !Puzzle.Split) {Play(Puzzle.Kept,true);return;}
    const bool WasSplit=Puzzle.Split;
    Puzzle.Use(A,true);
    if (A==Action::Listen) Play(Puzzle.Verse,false);
    else if (A==Action::Regroup && WasSplit && Puzzle.HasKept) Play(Puzzle.Verse,true);
    else Preview(A);
    Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Ten duet action=%d split=%d windows=%d%d window=%d cursor=%d verses=%d%d%d%d%d/%d%d%d%d%d kept=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.AtWindow[0]),int(Puzzle.AtWindow[1]),Puzzle.Window,Puzzle.Cursor,
        int(Puzzle.Verse[0][0]),int(Puzzle.Verse[0][1]),int(Puzzle.Verse[0][2]),int(Puzzle.Verse[0][3]),int(Puzzle.Verse[0][4]),
        int(Puzzle.Verse[1][0]),int(Puzzle.Verse[1][1]),int(Puzzle.Verse[1][2]),int(Puzzle.Verse[1][3]),int(Puzzle.Verse[1][4]),
        int(Puzzle.HasKept));
}

void ACoastTenWindows::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    StopPlaying();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastTenWindows::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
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

void ACoastTenWindows::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastTenWindows::Hint() const
{
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The windows work for this visit. Your verses could not be saved.");
    if (PlayClock>=0.f)
        return bTenPlaying ? LOCTEXT("TenPlays","Ten plays both verses: five slots from the left window, then five from the right. Ten beats.") :
            LOCTEXT("Across","The left window plays its verse, and the right window answers across the quay.");
    if (!Puzzle.Split)
        return Puzzle.HasKept ? LOCTEXT("Return","Ten keeps both verses. Listen again, or split Ten to write new ones.") :
            LOCTEXT("Meet","Ten has found two listening windows across the quay. Could Ten become two friends, one at each window?");
    if (!Puzzle.AtWindow[0] && !Puzzle.AtWindow[1]) return LOCTEXT("Two","Two Fives. Send one Five to each window sill.");
    if (!Puzzle.BothWindows()) return LOCTEXT("Other","One sill is crewed. The other window is still empty.");
    const auto& Verse=Puzzle.Verse[Puzzle.Window];
    if (!FCoastNinePuzzle::Complete(Verse))
        return Puzzle.Window==0 ?
            LOCTEXT("First","Write the first verse at the left window: a rope knock, a water slap and the ferry’s reply, with a rest between two sounds.") :
            LOCTEXT("Reply","Write the reply at the right window: all three sounds again, with a rest between two of them.");
    if (!FCoastNinePuzzle::Complete(Puzzle.Verse[1-Puzzle.Window]))
        return LOCTEXT("Call","This verse is ready. Call across the quay to write at the other window.");
    if (Puzzle.Verse[0]==Puzzle.Verse[1])
        return LOCTEXT("Echo","The reply only echoes the first verse. Change a slot so the windows answer each other.");
    if (Puzzle.HasKept && Puzzle.Kept==Puzzle.Verse)
        return LOCTEXT("Kept","Both verses are kept. Rejoin Ten to hear the duet.");
    if (Puzzle.HeardVerses())
        return LOCTEXT("Choice","Five slots and five more make ten beats. Keep both verses, or change a slot.");
    return LOCTEXT("Listen","Listen to both verses before you keep them.");
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastTenWindows::SeedComplete()
{
    using A=FCoastTenPuzzle::EAction;
    FCoastTenPuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::FarFive,A::NearFive,A::Knock,A::Next,A::Slap,A::Next,A::Reply,A::Call,A::Reply,A::Slap,A::Next,A::Knock,A::Knock,A::Listen,A::Keep,A::Regroup},CoastSaveSlot(DuetSlotName),TEXT("Ten"));
}
#endif

#undef LOCTEXT_NAMESPACE
