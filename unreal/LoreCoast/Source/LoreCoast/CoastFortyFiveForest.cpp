#include "CoastFortyFiveForest.h"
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

#define LOCTEXT_NAMESPACE "CoastFortyFiveForest"
using Action=FCoastFortyFivePuzzle::EAction;

namespace
{
const TCHAR* ForestSlotName=TEXT("LoreCoastFortyFiveForest01");
}

ACoastFortyFiveForest::ACoastFortyFiveForest()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Folded-map garden")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Map garden camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9): the map table on the
    // lawn in front, and behind it the terrace with Forty-Five, the map press and the window cord.
    // The camera sits low so that tall Forty-Five and the paper trees do not lean at the frame's sides.
    Lens->SetRelativeLocation({0,-430,190});
    Lens->SetRelativeRotation((FVector(0,30,45)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Map garden sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.7f);
}

bool ACoastFortyFiveForest::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    if (!Controller || Controller->GetViewTarget()!=&Room || !CoastChapters::Unlocked(45)) return false;
    if (TActorIterator<ACoastFortyFiveForest> It{World}; It) {It->Open(Room);return true;}
    if (auto* Garden=World->SpawnActor<ACoastFortyFiveForest>(FVector(21830,-29700,28),FRotator(0,180,0)))
    {
        Garden->Open(Room);return true;
    }
    return false;
}

void ACoastFortyFiveForest::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(ForestSlotName);
    FCoastFortyFivePuzzle Saved;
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
    Pose=-1;Busy=0.f;Nudge=1.f;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastFortyFiveReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastFortyFiveForest::HasSavedTrailMap()
{
    const auto Name=CoastSaveSlot(ForestSlotName);
    FCoastFortyFivePuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastFortyFiveForest::Restore(const FString& Name,FCoastFortyFivePuzzle& Into)
{
    TArray<uint8> Bytes;FCoastFortyFivePuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastFortyFivePuzzle::Decode(Record,Into);
}

void ACoastFortyFiveForest::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastFortyFiveForest::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastFortyFiveForest::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while a row of windows rolls open, the walker steps or the gate swings.
    if (Busy>0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastFortyFiveForest::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    const bool WasCompared=Puzzle.Compared;
    Puzzle.Use(A,true);
    if (FCoastFortyFivePuzzle::IsStep(A))
    {
        // A step that is not taken shows as a lean toward the way that was tried. On the map table
        // north is up the slope and east is to the right.
        if (Puzzle.Missed()!=FCoastFortyFivePuzzle::EMiss::None)
        {
            const auto Way=FCoastFortyFivePuzzle::Toward(A);
            NudgeWay=FVector(-Way.X,Way.Y,0);Nudge=0.f;
        }
        Busy=.3f;
    }
    else if (A==Action::OpenRow) Busy=.7f;
    else if (Puzzle.Compared && !WasCompared) Busy=1.3f;
    Sound(A,Puzzle.Compared && !WasCompared);Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Forty-Five forest action=%d split=%d hold=%d%d opened=%d step=%d missed=%d compared=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.Hold[0]),int(Puzzle.Hold[1]),Puzzle.Opened,Puzzle.Step,int(Puzzle.Missed()),int(Puzzle.Compared));
}

void ACoastFortyFiveForest::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    if (Cue) Cue->Stop();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastFortyFiveForest::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    Busy=FMath::Max(0.f,Busy-Dt);
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}

void ACoastFortyFiveForest::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastFortyFiveForest::Hint() const
{
    using EMiss=FCoastFortyFivePuzzle::EMiss;
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The map table works for this visit. Your trail map could not be saved.");
    switch (P.Missed())
    {
    case EMiss::Closed:
        return LOCTEXT("MissClosed","That window is still closed, so the step is not taken. Nine opens the windows a row of three at a time.");
    case EMiss::NoTrail:
        return LOCTEXT("MissNoTrail","That window is open, and no trail crosses it, so the step is not taken. Follow the red marks.");
    case EMiss::OffMap:
        return LOCTEXT("MissOffMap","That way leads off the map, so the step is not taken.");
    default: break;
    }
    const bool Begun=P.Opened>0 || P.Step>0;
    if (!P.Split)
    {
        if (P.Compared)
            return LOCTEXT("Done","Forty-Five holds the opened map. The walked route matches the marked trail, window for window, and the footpath gate to Moon Deck stands open.");
        if (Begun) return LOCTEXT("Half","Forty-Five is whole again, and the map has folded shut. Split Forty-Five so that Thirty-Six can hold it flat.");
        return LOCTEXT("Meet","Thirty-Six and Nine have come back to the folded-map garden as Forty-Five: 36 + 9 = 45. Their trail map springs shut unless somebody holds it flat. Could Forty-Five become two friends again?");
    }
    if (!P.Hold[0])
        return Begun ? LOCTEXT("Folded","The map has folded shut. Thirty-Six can hold it flat again.") :
            LOCTEXT("Two","Thirty-Six and Nine: 36 + 9 = 45. The map is six squares by six, thirty-six in all. Send Thirty-Six to hold it flat.");
    // Once the route is compared the map table stays open to play with.
    if (P.Compared) return LOCTEXT("Again","The route is compared and kept. The walker can go along the trail again, and Forty-Five can rejoin whenever you like.");
    if (P.Through()) return LOCTEXT("Through","The walker is through the Moon Deck gate. Rejoin Forty-Five to compare the walked route with the opened map.");
    if (P.WayOpen())
        return LOCTEXT("Walk","Follow the red trail one step at a time, from the garden gate at the map’s near edge. North is up the map, away from you, and east is to the right.");
    if (P.Opened==0)
        return P.Hold[1] ? LOCTEXT("FirstRow","Nine holds the cord. Nine windows cover the map, three rows of three, each over four squares: 9 × 4 = 36. Open the first row.") :
            LOCTEXT("Cord","The map lies flat under nine closed windows, three rows of three. Send Nine to the window cord.");
    return P.Hold[1] ? LOCTEXT("NextRow","The trail runs on under the closed windows. Open the next row of three.") :
        LOCTEXT("CordAgain","The trail runs on under the closed windows. Send Nine to the window cord to open the next row.");
}

FText ACoastFortyFiveForest::Reading() const
{
    const auto& P=Puzzle;
    if (!P.Split && P.Compared)
        return LOCTEXT("ReadDone","9 windows × 4 squares = 36 squares · 5 trail windows + 4 without = 9 · the walked route matches the map");
    if (P.Opened==0 && P.Step==0 && !P.Flat()) return FText::GetEmpty();
    return FText::Format(LOCTEXT("Read","Windows open: {0} of 9, each over 4 of the 36 map squares · the trail shows in {1} · walked {2} of 5 trail windows"),
        FText::AsNumber(P.OpenWindows()),FText::AsNumber(P.TrailShowing()),FText::AsNumber(P.Walked()));
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastFortyFiveForest::SeedComplete()
{
    using A=FCoastFortyFivePuzzle::EAction;
    FCoastFortyFivePuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::HoldMap,A::ToWindows,A::OpenRow,A::North,A::East,A::OpenRow,A::North,A::East,A::OpenRow,A::North,A::North,A::Regroup},CoastSaveSlot(ForestSlotName),TEXT("Forty-Five"));
}
#endif

#undef LOCTEXT_NAMESPACE
