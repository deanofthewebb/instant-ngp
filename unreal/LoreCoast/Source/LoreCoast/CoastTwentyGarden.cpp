#include "CoastTwentyGarden.h"
#include "CoastSeed.h"
#include "CoastEighteenLock.h"
#include "CoastFifteenHarbor.h"
#include "CoastMapRoom.h"
#include "CoastNineBench.h"
#include "CoastSaveSlot.h"
#include "CoastTenWindows.h"
#include "CoastTwelveCrane.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#define LOCTEXT_NAMESPACE "CoastTwentyGarden"
using Action=FCoastTwentyPuzzle::EAction;

namespace
{
const TCHAR* GardenSlotName=TEXT("LoreCoastTwentyGarden01");
}

ACoastTwentyGarden::ACoastTwentyGarden()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Garden sound path")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Garden camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9): the ten stones and
    // both strips, the wind leaves on the left, the rill on the right and Twenty behind the path.
    // The camera sits low: a steep downward tilt makes the tall Tens at the path's ends lean outward.
    Lens->SetRelativeLocation({0,-430,190});
    Lens->SetRelativeRotation((FVector(0,30,45)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Voice=CreateDefaultSubobject<UAudioComponent>(TEXT("Garden voices"));
    Voice->SetupAttachment(GetRootComponent());
    Voice->bAutoActivate=false;
    Voice->SetVolumeMultiplier(.8f);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Garden feedback"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.66f);
}

bool ACoastTwentyGarden::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    // Twenty follows Eighteen's bridge to the garden.
    if (!Controller || Controller->GetViewTarget()!=&Room || !Room.HasSavedCourtyardInvitation() ||
        !ACoastNineBench::HasSavedPhrase() || !ACoastTenWindows::HasSavedDuet() || !ACoastTwelveCrane::HasSavedCrates() ||
        !ACoastFifteenHarbor::HasSavedExhibit() || !ACoastEighteenLock::HasSavedBridge()) return false;
    if (TActorIterator<ACoastTwentyGarden> It{World}; It) {It->Open(Room);return true;}
    if (auto* Garden=World->SpawnActor<ACoastTwentyGarden>(FVector(21830,-14300,28),FRotator(0,180,0)))
    {
        Garden->Open(Room);return true;
    }
    return false;
}

void ACoastTwentyGarden::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(GardenSlotName);
    FCoastTwentyPuzzle Saved;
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
    Pose=-1;PlayClock=-1.f;bWalking=false;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastTwentyReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastTwentyGarden::HasSavedTrail()
{
    const auto Name=CoastSaveSlot(GardenSlotName);
    FCoastTwentyPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastTwentyGarden::Restore(const FString& Name,FCoastTwentyPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastTwentyPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastTwentyPuzzle::Decode(Record,Into);
}

void ACoastTwentyGarden::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastTwentyGarden::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastTwentyGarden::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    if (PlayClock>=0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastTwentyGarden::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    Puzzle.Use(A,true);
    if (A==Action::Listen) Play(false);
    else if (A==Action::Walk) Play(true);
    else Preview(A);
    Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Twenty garden action=%d split=%d ends=%d%d recorded=%d%d slides=%d,%d meeting=%d kept=%d walked=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.AtEnd[0]),int(Puzzle.AtEnd[1]),int(Puzzle.Recorded[0]),int(Puzzle.Recorded[1]),
        Puzzle.Shift[0],Puzzle.Shift[1],Puzzle.Meeting(),int(Puzzle.HasKept),int(Puzzle.Walked));
}

void ACoastTwentyGarden::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    StopPlaying();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastTwentyGarden::Tick(float Dt)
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

void ACoastTwentyGarden::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastTwentyGarden::Hint() const
{
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The garden path works for this visit. Your trail could not be saved.");
    if (PlayClock>=0.f)
        return bWalking ? LOCTEXT("Walking","Twenty walks the trail there and back: ten beats and ten more make twenty.") :
            LOCTEXT("Listening","The leaves rustle, and the rill splashes and drips. Listen for the stone where they land together.");
    if (!P.Split)
    {
        if (P.Complete()) return LOCTEXT("Done","The garden keeps its two voices, and the overlook gate is open. Twenty can walk the trail again.");
        if (P.HasKept) return LOCTEXT("Carry","Twenty carries the kept trail. Walk it there and back: ten beats and ten more.");
        if (P.Recorded[0] || P.Recorded[1]) return LOCTEXT("Half","Twenty is whole again, but the trail is not kept yet. Split Twenty so each Ten can hold a strip.");
        return LOCTEXT("Meet","Twenty has found a garden path of ten stepping stones, with wind leaves at one end and a water rill at the other. Could Twenty become two friends, one for each end?");
    }
    if (!P.BothRecorded())
    {
        if (P.AtEnd[0] && !P.Recorded[0]) return LOCTEXT("RecordWind","Navigator, record the wind leaves. This Ten will lay their pattern along a ten-mark strip.");
        if (P.AtEnd[1] && !P.Recorded[1]) return LOCTEXT("RecordWater","Navigator, record the water rill. This Ten will lay its pattern along a ten-mark strip.");
        if (!P.AtEnd[0] && !P.AtEnd[1] && !P.Recorded[0] && !P.Recorded[1])
            return LOCTEXT("Two","Two Tens: 10 + 10 = 20. Send a Ten to each end of the path.");
        return LOCTEXT("OtherEnd","The other voice needs its Ten at its own end before it can be recorded.");
    }
    if (!P.AtEnd[0] || !P.AtEnd[1]) return LOCTEXT("Hold","Both Tens hold their strips at the ends before the trail can be heard.");
    if (!P.Aligned())
        return FText::Format(LOCTEXT("Slide","The rustle comes every 2 stones and the splash every 5, so they meet on just one stone in ten: stone {0}. Slide a strip until they meet on the first stone."),
            FText::AsNumber(P.Meeting()+1));
    if (P.HasKept) return LOCTEXT("Kept","The trail is kept. Rejoin Twenty to walk it.");
    if (P.HeardTrail()) return LOCTEXT("Keep","In step: five rustles, two splashes, and they meet on the first stone. Keep the trail.");
    return LOCTEXT("Listen","Both patterns start on the first stone. Listen to the two voices together.");
}

FText ACoastTwentyGarden::Reading() const
{
    const auto& P=Puzzle;
    if (!P.Recorded[0] && !P.Recorded[1]) return FText::GetEmpty();
    const FText Wind=P.Recorded[0] ? FText::Format(LOCTEXT("WindStrip","Wind: a rustle every 2 stones, slid {0}"),FText::AsNumber(P.Shift[0])) :
        LOCTEXT("WindNone","Wind: not recorded");
    const FText Rill=P.Recorded[1] ? FText::Format(LOCTEXT("RillStrip","rill: a splash every 5 stones, slid {0}"),FText::AsNumber(P.Shift[1])) :
        LOCTEXT("RillNone","rill: not recorded");
    if (!P.BothRecorded()) return FText::Format(LOCTEXT("ReadHalf","{0} · {1}"),Wind,Rill);
    return FText::Format(LOCTEXT("Read","{0} · {1} · they meet on stone {2}"),Wind,Rill,FText::AsNumber(P.Meeting()+1));
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastTwentyGarden::SeedComplete()
{
    using A=FCoastTwentyPuzzle::EAction;
    FCoastTwentyPuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::LeavesEnd,A::RecordWind,A::RillEnd,A::RecordWater,A::SlideWind,A::SlideWaterLater,A::SlideWaterLater,A::Listen,A::Keep,A::Regroup,A::Walk},CoastSaveSlot(GardenSlotName),TEXT("Twenty"));
}
#endif

#undef LOCTEXT_NAMESPACE
