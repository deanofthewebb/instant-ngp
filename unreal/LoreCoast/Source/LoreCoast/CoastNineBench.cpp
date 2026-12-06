#include "CoastNineBench.h"
#include "CoastSeed.h"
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

#define LOCTEXT_NAMESPACE "CoastNineBench"
using Action=FCoastNinePuzzle::EAction;

namespace
{
const TCHAR* BenchSlotName=TEXT("LoreCoastNineBench01");
}

ACoastNineBench::ACoastNineBench()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Listening deck")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Bench camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // The project keeps vertical field of view against a 16:9 reference: 70 here is about
    // 55 degrees across a 4:3 iPad, which holds the whole 3.2 m bench from 3.3 m away.
    Lens->SetRelativeLocation({0,-306,172});
    Lens->SetRelativeRotation((FVector(0,32,98)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(70);
    Voice=CreateDefaultSubobject<UAudioComponent>(TEXT("Listening horns"));
    Voice->SetupAttachment(GetRootComponent());
    Voice->bAutoActivate=false;
    Voice->SetVolumeMultiplier(.78f);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Bench feedback"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.62f);
}

bool ACoastNineBench::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    // Nine follows Seven's kept outline, the same invitation that opens the courtyard.
    if (!Controller || Controller->GetViewTarget()!=&Room || !Room.HasSavedCourtyardInvitation()) return false;
    if (TActorIterator<ACoastNineBench> It{World}; It) {It->Open(Room);return true;}
    // A sheltered bench on the promenade, one plot along from Eight's canopy.
    if (auto* Bench=World->SpawnActor<ACoastNineBench>(FVector(21830,-7650,28),FRotator(0,180,0)))
    {
        Bench->Open(Room);return true;
    }
    return false;
}

void ACoastNineBench::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(BenchSlotName);
    FCoastNinePuzzle Saved;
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
    // Arriving opens the bench. A returning player finds Nine with the kept phrase on the tray.
    if (!Puzzle.Active) Puzzle.Use(Action::Begin,true);
    Pose=-1;SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastNineReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastNineBench::HasSavedPhrase()
{
    const auto Name=CoastSaveSlot(BenchSlotName);
    FCoastNinePuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.HasKept;
}

bool ACoastNineBench::SavedPhrase(FCoastNinePuzzle::FPhrase& Out)
{
    FCoastNinePuzzle Saved;
    if (!UGameplayStatics::DoesSaveGameExist(CoastSaveSlot(BenchSlotName),0) ||
        !Restore(CoastSaveSlot(BenchSlotName),Saved) || !Saved.HasKept) return false;
    Out=Saved.Kept;return true;
}

bool ACoastNineBench::Restore(const FString& Name,FCoastNinePuzzle& Into)
{
    TArray<uint8> Bytes;FCoastNinePuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastNinePuzzle::Decode(Record,Into);
}

void ACoastNineBench::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastNineBench::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastNineBench::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Every sound is heard to its end before the next choice.
    if (PlayClock>=0.f) return false;
    if (A==Action::Listen && !Puzzle.Split) return Puzzle.HasKept;
    return Puzzle.Can(A,true);
}

void ACoastNineBench::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    if (A==Action::Listen && !Puzzle.Split) {Play(Puzzle.Kept,true);return;}
    const bool WasSplit=Puzzle.Split;
    Puzzle.Use(A,true);
    if (A==Action::Listen) Play(Puzzle.Draft,false);
    else if (A==Action::Regroup && WasSplit && Puzzle.HasKept) Play(Puzzle.Draft,true);
    else Preview(A);
    Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Nine bench action=%d split=%d tray=%d wheel=%d cursor=%d draft=%d%d%d%d%d kept=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.FiveOnTray),int(Puzzle.FourOnWheel),Puzzle.Cursor,
        int(Puzzle.Draft[0]),int(Puzzle.Draft[1]),int(Puzzle.Draft[2]),int(Puzzle.Draft[3]),int(Puzzle.Draft[4]),int(Puzzle.HasKept));
}

void ACoastNineBench::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    StopPlaying();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastNineBench::Tick(float Dt)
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

void ACoastNineBench::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastNineBench::Hint() const
{
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The bench works for this visit. Your phrase could not be saved.");
    if (PlayClock>=0.f)
        return bNinePlaying ? LOCTEXT("NinePlays","Nine plays your phrase: four counted pulses, then five slots. Nine beats.") :
            LOCTEXT("Counting","Four counts one, two, three, four. Then Five plays the tray.");
    if (!Puzzle.Split)
        return Puzzle.HasKept ? LOCTEXT("Return","Nine kept your harbor phrase on the tray. Listen again, or split Nine to write another.") :
            LOCTEXT("Meet","Nine has found a bench of listening horns. Could Nine become a counter and a five-slot tray?");
    if (!Puzzle.FiveOnTray && !Puzzle.FourOnWheel)
        return LOCTEXT("Jobs","Four and Five. Five can lie along the tray, one cell for each slot. Four can turn the pulse wheel.");
    if (!Puzzle.FiveOnTray) return LOCTEXT("Tray","Five can lie along the tray. Each of her five cells lights one slot.");
    const bool Complete=FCoastNinePuzzle::Complete(Puzzle.Draft);
    if (!Complete)
        return LOCTEXT("Place","Place a rope knock, a water slap and the ferry’s reply. Leave a rest between two sounds.");
    if (!Puzzle.FourOnWheel) return LOCTEXT("Wheel","Four can turn the pulse wheel to count your phrase in.");
    if (Puzzle.HasKept && Puzzle.Kept==Puzzle.Draft)
        return LOCTEXT("Kept","Your phrase is kept. Rejoin Nine to hear all nine beats together.");
    if (Puzzle.HeardDraft())
        return LOCTEXT("Choice","Four counts and five slots make nine beats. Keep this phrase, or change a slot.");
    return LOCTEXT("Listen","Listen before you keep it: Four counts four, then Five plays your five slots.");
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastNineBench::SeedComplete()
{
    using A=FCoastNinePuzzle::EAction;
    FCoastNinePuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::FourToWheel,A::FiveToTray,A::Knock,A::Next,A::Slap,A::Next,A::Reply,A::Listen,A::Keep,A::Regroup},CoastSaveSlot(BenchSlotName),TEXT("Nine"));
}
#endif

#undef LOCTEXT_NAMESPACE
