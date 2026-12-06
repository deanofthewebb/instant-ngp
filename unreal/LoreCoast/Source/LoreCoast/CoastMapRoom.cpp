#include "CoastMapRoom.h"
#include "CoastEightCourtyard.h"
#include "CoastNineBench.h"
#include "CoastTenWindows.h"
#include "CoastTwelveCrane.h"
#include "CoastFifteenHarbor.h"
#include "CoastEighteenLock.h"
#include "CoastTwentyGarden.h"
#include "CoastTwentyOneOverlook.h"
#include "CoastChapters.h"
#include "CoastSaveSlot.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/SWidget.h"

#define LOCTEXT_NAMESPACE "CoastMapRoom"
using EStage = FCoastShadowPuzzle::EStage;
namespace
{
template<class State>
bool LoadProgress(const FString& Slot,State& Into)
{
    TArray<uint8> Bytes;
    typename State::FRecord Encoded{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Slot,0) || Bytes.Num()!=int32(Encoded.size())) return false;
    FMemory::Memcpy(Encoded.data(),Bytes.GetData(),Encoded.size());
    return State::Decode(Encoded,Into);
}
}

ACoastMapRoom::ACoastMapRoom()
{
    Tags.Add(TEXT("CoastExcursion"));
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("MapRoomFloor")));
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("ChartRoomCamera"));
    Camera->SetupAttachment(GetRootComponent());
    Instrument=CreateDefaultSubobject<UAudioComponent>(TEXT("Optical table sounds"));
    Instrument->SetupAttachment(GetRootComponent());
    Instrument->bAutoActivate=false;
    Instrument->SetVolumeMultiplier(.64f);
}

void ACoastMapRoom::Enter(AActor& Cab)
{
    UWorld* World=Cab.GetWorld();
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    if (!PC || PC->GetViewTarget()!=&Cab) return;
    if (TActorIterator<ACoastMapRoom> It{World}; It)
    {
        It->Open(Cab);
        return;
    }
    // The camera crosses the cab station's quayside doorway, looking inland.
    if (auto* Room=World->SpawnActor<ACoastMapRoom>(FVector(22910,-5480,0),FRotator(0,270,0)))
        Room->Open(Cab);
}

void ACoastMapRoom::Open(AActor& Cab)
{
    Player=GetWorld()->GetFirstPlayerController();
    ParkedCab=&Cab;
    if (!Panel.IsValid())
    {
        SaveSlot=CoastSaveSlot(TEXT("LoreCoastMapRoom01"));
        SevenSlot=CoastSaveSlot(TEXT("LoreCoastSevenRail01"));
        ReadSave();
        ReadSevenSave();
        BuildTableau();
        BuildCrew();
        EnableInput(Player.Get());
        AddControls();
    }
    SetActorHiddenInGame(false);
    SetActorTickEnabled(true);
    Player->SetViewTarget(this);
    RenderState(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bRunningReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastCabReview"));
#endif
    UE_LOG(LogTemp,Display,TEXT("Chart room entered: stage=%d port=%d lights=%u"),int(Progress.Stage),int(Progress.Port),Progress.Beacons);
}

bool ACoastMapRoom::ChapterShown(int32 Number) const
{
    // The next place on the map always shows; places already opened wait behind the toggle.
    return IsCurrent() && !SevenProgress.Active && InsertTime<0.f && Progress.Beacons==3 &&
        CoastChapters::UnlockedCached(Number) && (bShowPlaces || !CoastChapters::CompleteCached(Number));
}

bool ACoastMapRoom::PlaceShown(EAction A) const
{
    int32 Number=0;
    switch (A)
    {
    case EAction::Courtyard:
    {
        // Eight's courtyard is a side visit outside the chapter list; its save is read twice a second at most.
        static double ReadAt=-1.;
        static bool bKept=false;
        const double Now=FPlatformTime::Seconds();
        if (ReadAt<0. || Now-ReadAt>.5) {bKept=ACoastEightCourtyard::HasSavedShade();ReadAt=Now;}
        return bShowPlaces || !bKept;
    }
    case EAction::Bench: Number=9;break;
    case EAction::Duet: Number=10;break;
    case EAction::Crane: Number=12;break;
    case EAction::Harbor: Number=15;break;
    case EAction::Bridge: Number=18;break;
    case EAction::Garden: Number=20;break;
    case EAction::Overlook: Number=21;break;
    default: return true;
    }
    return bShowPlaces || !CoastChapters::CompleteCached(Number);
}

void ACoastMapRoom::VisitChapter(int32 Number)
{
    if (IsCurrent() && !SevenProgress.Active && InsertTime<0.f && Progress.Beacons==3) CoastChapters::Visit(Number,*this);
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastMapRoom::SeedComplete()
{
    FCoastShadowPuzzle Chart;
    Chart.TurnDial(1);
    const bool bChart=Chart.ReadPort() && Chart.ReachRing() && Chart.LiftFold() && Chart.LightBeacon(0) && Chart.LightBeacon(1);
    FCoastSevenPuzzle Rail;
    Rail.Favorite=2;
    const auto Keep=[](const auto& Record,const TCHAR* Base)
    {
        TArray<uint8> Bytes;
        Bytes.Append(Record.data(),int32(Record.size()));
        return UGameplayStatics::SaveDataToSlot(Bytes,CoastSaveSlot(Base),0);
    };
    const bool bKept=Keep(Chart.Encode(),TEXT("LoreCoastMapRoom01")) && Keep(Rail.Encode(),TEXT("LoreCoastSevenRail01"));
    if (!bChart || !bKept) UE_LOG(LogTemp,Error,TEXT("Map room seed failed: chart=%d saved=%d"),int32(bChart),int32(bKept));
}

ACoastMapRoom* ACoastMapRoom::OpenForChapterReview(UWorld& World)
{
    auto* PC=World.GetFirstPlayerController();
    AActor* From=PC ? PC->GetViewTarget() : nullptr;
    if (!From) return nullptr;
    Enter(*From);
    TActorIterator<ACoastMapRoom> It(&World);
    if (!It || !It->IsCurrent()) return nullptr;
    // The room's own scripted review belongs to the full journey from the dock.
    It->bRunningReview=false;
    return *It;
}
#endif

bool ACoastMapRoom::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

void ACoastMapRoom::ReadSave()
{
    if (!UGameplayStatics::DoesSaveGameExist(SaveSlot,0)) return;
    bReadOnly=!LoadProgress(SaveSlot,Progress);
}

void ACoastMapRoom::WriteSave()
{
    if (bReadOnly) return;
    const auto Data=Progress.Encode();
    TArray<uint8> Bytes;
    Bytes.Append(Data.data(),int32(Data.size()));
    bSaveFailed=!UGameplayStatics::SaveDataToSlot(Bytes,SaveSlot,0);
}

void ACoastMapRoom::ReadSevenSave()
{
    if (!UGameplayStatics::DoesSaveGameExist(SevenSlot,0)) return;
    bSevenReadOnly=!LoadProgress(SevenSlot,SevenProgress);
    if (Progress.Beacons!=3) SevenProgress.Active=false;
}

void ACoastMapRoom::WriteSevenSave()
{
    if (bSevenReadOnly) return;
    const auto Record=SevenProgress.Encode();
    TArray<uint8> Bytes;
    Bytes.Append(Record.data(),int32(Record.size()));
    bSevenWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,SevenSlot,0);
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
bool ACoastMapRoom::VerifySavedTheatre() const
{
    FCoastShadowPuzzle SavedChart;
    FCoastSevenPuzzle SavedRail;
    return LoadProgress(SaveSlot,SavedChart) && SavedChart.Encode()==OriginalChart &&
        LoadProgress(SevenSlot,SavedRail) && SavedRail.Encode()==SevenProgress.Encode() && SavedRail.Favorite==3;
}
#endif

void ACoastMapRoom::SevenAlbumState(UWorld* World,bool& AtTheatre,bool& EarnedSeven)
{
    const FString ChartSlot=CoastSaveSlot(TEXT("LoreCoastMapRoom01"));
    FCoastShadowPuzzle Chart;
    FCoastSevenPuzzle Rail;
    AtTheatre=false; EarnedSeven=false;
    if (World)
        for (TActorIterator<ACoastMapRoom> It(World);It;++It)
            if (It->SaveSlot==ChartSlot)
            {
                AtTheatre=It->Progress.Beacons==3;
                EarnedSeven=AtTheatre && It->SevenProgress.Favorite>=0;
                return;
            }
    AtTheatre=UGameplayStatics::DoesSaveGameExist(ChartSlot,0) &&
        LoadProgress(ChartSlot,Chart) && Chart.Beacons==3;
    const FString RailSlot=CoastSaveSlot(TEXT("LoreCoastSevenRail01"));
    EarnedSeven=AtTheatre && UGameplayStatics::DoesSaveGameExist(RailSlot,0) &&
        LoadProgress(RailSlot,Rail) && Rail.Favorite>=0;
}

bool ACoastMapRoom::CanSeven(FCoastSevenPuzzle::EAction Action) const
{
    return IsCurrent() && InsertTime<0.f && Progress.Beacons==3 && SevenStage.HasCast() &&
        SevenProgress.Can(Action,Progress.Beacons);
}

void ACoastMapRoom::UseSeven(FCoastSevenPuzzle::EAction Action)
{
    using A=FCoastSevenPuzzle::EAction;
    if (!CanSeven(Action) || !SevenProgress.Use(Action,Progress.Beacons)) return;
    HintTime=0.f;
    if (Action==A::KeepOutline) SoundInstrument(ESound::Matched);
    else if (Action==A::HoldRail || Action==A::BraceFeet) SoundInstrument(ESound::Clasp);
    else SoundInstrument(ESound::Detent);
    WriteSevenSave();
    RenderState(0.f);
    UE_LOG(LogTemp,Display,TEXT("Seven rail action=%d split=%d holds=%d%d stop=%d mask=%u favorite=%d"),
        int(Action),int(SevenProgress.Split),int(SevenProgress.FiveHolding),int(SevenProgress.TwoBracing),
        SevenProgress.Stop+1,SevenProgress.Seen,SevenProgress.Favorite+1);
}

bool ACoastMapRoom::HasSavedCourtyardInvitation() const
{
    if (!Available(EAction::Courtyard)) return false;
    FCoastShadowPuzzle Chart;FCoastSevenPuzzle Rail;
    return LoadProgress(SaveSlot,Chart) && Chart.Beacons==3 && LoadProgress(SevenSlot,Rail) && Rail.Favorite>=0;
}

bool ACoastMapRoom::Available(EAction A) const
{
    if (!IsCurrent()) return false;
    if (A==EAction::Leave) return true;
    if (SevenProgress.Active) return false;
    if (InsertTime>=0.f) return A==EAction::Skip;
    switch (A)
    {
    case EAction::Courtyard: case EAction::Bench:
        return Progress.Beacons==3 && SevenProgress.Favorite>=0 && !bSevenReadOnly && !bSevenWriteFailed;
    case EAction::Duet:
        return Progress.Beacons==3 && SevenProgress.Favorite>=0 && !bSevenReadOnly && !bSevenWriteFailed &&
            CoastChapters::CompleteCached(9);
    case EAction::Crane:
        return Progress.Beacons==3 && SevenProgress.Favorite>=0 && !bSevenReadOnly && !bSevenWriteFailed &&
            CoastChapters::CompleteCached(9) && CoastChapters::CompleteCached(10);
    case EAction::Harbor:
        return Progress.Beacons==3 && SevenProgress.Favorite>=0 && !bSevenReadOnly && !bSevenWriteFailed &&
            CoastChapters::CompleteCached(9) && CoastChapters::CompleteCached(10) && CoastChapters::CompleteCached(12);
    case EAction::Bridge:
        return Progress.Beacons==3 && SevenProgress.Favorite>=0 && !bSevenReadOnly && !bSevenWriteFailed &&
            CoastChapters::CompleteCached(9) && CoastChapters::CompleteCached(10) && CoastChapters::CompleteCached(12) &&
            CoastChapters::CompleteCached(15);
    case EAction::Garden:
        return Progress.Beacons==3 && SevenProgress.Favorite>=0 && !bSevenReadOnly && !bSevenWriteFailed &&
            CoastChapters::CompleteCached(9) && CoastChapters::CompleteCached(10) && CoastChapters::CompleteCached(12) &&
            CoastChapters::CompleteCached(15) && CoastChapters::CompleteCached(18);
    case EAction::Overlook:
        return Progress.Beacons==3 && SevenProgress.Favorite>=0 && !bSevenReadOnly && !bSevenWriteFailed &&
            CoastChapters::CompleteCached(9) && CoastChapters::CompleteCached(10) && CoastChapters::CompleteCached(12) &&
            CoastChapters::CompleteCached(15) && CoastChapters::CompleteCached(18) && CoastChapters::CompleteCached(20);
    case EAction::DialLeft: case EAction::DialRight: case EAction::Read: return Progress.Stage==EStage::Scan;
    case EAction::Split: return Progress.Stage==EStage::Shutter;
    case EAction::Reach: return Progress.Stage==EStage::Shutter && !Progress.Split;
    case EAction::TwoCatch: case EAction::OneCatch: return Progress.Stage==EStage::Shutter && Progress.Split;
    case EAction::Lift: return Progress.Stage==EStage::Beam;
    case EAction::Replay: return Progress.Stage==EStage::Sailing && !Progress.QuietCamera;
    case EAction::Calm: return true;
    default: return false;
    }
}

void ACoastMapRoom::Use(EAction A)
{
    if (!Available(A)) return;
    const auto Before=Progress.Encode();
    switch (A)
    {
    case EAction::Courtyard: ACoastEightCourtyard::Enter(*this); return;
    case EAction::Bench: ACoastNineBench::Enter(*this); return;
    case EAction::Duet: ACoastTenWindows::Enter(*this); return;
    case EAction::Crane: ACoastTwelveCrane::Enter(*this); return;
    case EAction::Harbor: ACoastFifteenHarbor::Enter(*this); return;
    case EAction::Bridge: ACoastEighteenLock::Enter(*this); return;
    case EAction::Garden: ACoastTwentyGarden::Enter(*this); return;
    case EAction::Overlook: ACoastTwentyOneOverlook::Enter(*this); return;
    case EAction::DialLeft: case EAction::DialRight: Progress.TurnDial(A==EAction::DialLeft ? -1 : 1); SoundInstrument(ESound::Detent); break;
    case EAction::Read:
        if (!Progress.ReadPort())
        {
            Hint=Progress.Port==FCoastShadowPuzzle::EPort::Shell ?
                LOCTEXT("Shell","A shell. Find the socket with the folded hull.") :
                LOCTEXT("Star","A star. The paper ferry has two windows.");
            HintTime=2.4f;
            SoundInstrument(ESound::Detent);
        }
        else SoundInstrument(ESound::Matched);
        break;
    case EAction::Split: Progress.Regroup(); break;
    case EAction::Reach: if (Progress.ReachRing()) ReachTime=.72f; break;
    case EAction::TwoCatch: case EAction::OneCatch: Progress.ToggleCatch(A==EAction::TwoCatch ? 2 : 1); break;
    case EAction::Lift:
        if (Progress.LiftFold())
        {
            SoundInstrument(ESound::Projector);
            if (!Progress.QuietCamera) InsertTime=0.f;
        }
        break;
    case EAction::Replay: SoundInstrument(ESound::Projector); InsertTime=0.f; break;
    case EAction::Skip: InsertTime=-1.f; break;
    case EAction::Calm: Progress.QuietCamera=!Progress.QuietCamera; break;
    case EAction::Leave:
        Instrument->Stop();
        if (ParkedCab.IsValid()) Player->SetViewTarget(ParkedCab.Get());
        InsertTime=-1.f; SetActorHiddenInGame(true); SetActorTickEnabled(false);
        return;
    }
    if (Before!=Progress.Encode())
    {
        HintTime=0.f;
        if (Progress.Stage==EStage::Beam) SoundInstrument(ESound::Clasp);
        WriteSave();
    }
    UE_LOG(LogTemp,Display,TEXT("Chart room action=%d stage=%d port=%d split=%d catches=%d%d lights=%u"),int(A),
        int(Progress.Stage),int(Progress.Port),int(Progress.Split),int(Progress.TwoOnCatch),int(Progress.OneOnCatch),Progress.Beacons);
    RenderState(0.f);
}

void ACoastMapRoom::Steer(float Across,float Up)
{
    if (!IsCurrent() || SevenProgress.Active || InsertTime>=0.f || Progress.Stage!=EStage::Sailing) return;
    Hand.X=FMath::Clamp(Hand.X+Across,-1.,1.);
    Hand.Y=FMath::Clamp(Hand.Y+Up,-1.,1.);
}

void ACoastMapRoom::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    HintTime=FMath::Max(0.f,HintTime-Dt);
    if (InsertTime>=0.f)
    {
        InsertTime+=Dt;
        if (InsertTime>=2.2f) InsertTime=-1.f;
    }
    if (!SevenProgress.Active && Progress.Stage==EStage::Sailing && InsertTime<0.f)
    {
        auto* PC=Player.Get();
        const float Across=float(PC->IsInputKeyDown(EKeys::Right))-float(PC->IsInputKeyDown(EKeys::Left));
        const float Up=float(PC->IsInputKeyDown(EKeys::Up))-float(PC->IsInputKeyDown(EKeys::Down));
        Steer(Across*Dt,Up*Dt);
    }
    RenderState(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bRunningReview) AdvanceReview(Dt);
#endif
}

void ACoastMapRoom::Aim(FVector Eye,FVector At,float Angle)
{
    Camera->SetRelativeLocationAndRotation(Eye,(At-Eye).Rotation());
    Camera->SetFieldOfView(Angle);
}

void ACoastMapRoom::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();
    Super::EndPlay(Reason);
}

FText ACoastMapRoom::Instruction() const
{
    if (SevenProgress.Active) return SevenInstruction();
    if (bReadOnly || bSaveFailed) return LOCTEXT("SaveUnavailable","This visit can continue. Progress could not be saved.");
    if (InsertTime>=0.f) return FText::GetEmpty();
    if (HintTime>0.f) return Hint;
    if (Progress.Stage==EStage::Scan) return LOCTEXT("Find","The reader is looking for a shape with two windows.");
    if (Progress.Stage==EStage::Shutter)
    {
        if (!Progress.Split) return LOCTEXT("High","Three can reach the brass ring. Could the same crew work the two catches?");
        if (Progress.OneOnCatch) return LOCTEXT("WaitingTwo","One holds the single dot. Two can take the pair.");
        if (Progress.TwoOnCatch) return LOCTEXT("WaitingOne","Two holds the pair. One can take the single dot.");
        return LOCTEXT("Floor","Give each friend a catch with matching dots.");
    }
    if (Progress.Stage==EStage::Beam) return LOCTEXT("Light","The shutter is open. Lift the paper ferry into the light.");
    // Past the overlook the map room names the next place, and at the end the whole story.
    if (CoastChapters::LaterCount()>0 && Available(EAction::Courtyard) && CoastChapters::CompleteCached(21))
    {
        if (CoastChapters::StoryCompleteCached())
            return LOCTEXT("StoryDone","The coast performance is saved, and every place on your map stays open. Show the opened places to visit any of them again.");
        if (const int32 Next=CoastChapters::NextOpenCached())
            return FText::Format(LOCTEXT("NextPlace","Next on your map: {0}."),CoastChapters::ButtonLabel(Next));
    }
    if (Available(EAction::Courtyard))
        return CoastChapters::CompleteCached(9) ?
            (CoastChapters::CompleteCached(10) ?
                (CoastChapters::CompleteCached(12) ?
                    (CoastChapters::CompleteCached(15) ?
                        (CoastChapters::CompleteCached(18) ?
                            (CoastChapters::CompleteCached(20) ?
                                (CoastChapters::CompleteCached(21) ?
                                    LOCTEXT("HomeYardSurvey","The garden keeps its two voices, and the shared map shows the inlet path with its bend, one step past the old map.") :
                                    LOCTEXT("HomeYardGarden","The garden keeps its two voices, and the overlook gate is open. Twenty-One is waiting where the old map ends.")) :
                                LOCTEXT("HomeYardBridge","Eighteen's bridge joins the market to the garden. Twenty is waiting on the garden sound path.")) :
                            LOCTEXT("HomeYardHarbor","Fifteen's portable harbor rides the quay cart. Eighteen is waiting at the dry lock between the market and the garden.")) :
                        LOCTEXT("HomeYardCrates","Twelve's crates stand across the loading bay. Fifteen is packing a portable harbor at the quay workbench.")) :
                    LOCTEXT("HomeYardDuet","Nine keeps your harbor phrase and Ten keeps both verses. Twelve is waiting beside a little crane in the dry loading bay.")) :
                LOCTEXT("HomeYardKept","Nine is keeping your harbor phrase. Ten is waiting at the two listening windows across the quay.")) :
            LOCTEXT("HomeYardBench","Eight is trying to shade the courtyard screen, and Nine is waiting at the listening bench.");
    if (Progress.Beacons==3) return LOCTEXT("HomeRail","Both harbor lights are on. Seven has a paper theatre to try.");
    return LOCTEXT("Course","Steer the shadow of the ferry to the two little harbor lights.");
}
FText ACoastMapRoom::SevenInstruction() const
{
    const auto& S=SevenProgress;
    if (bSevenReadOnly || bSevenWriteFailed)
        return LOCTEXT("RailWrite","The theatre is open for this visit. Your choice could not be saved.");
    if (!S.Split)
        return S.Favorite>=0 ? FText::Format(LOCTEXT("Kept","Your paper theatre keeps outline {0}. Split Seven to bring it back."),S.Favorite+1) :
            LOCTEXT("MeetSeven","Seven spots five stops and two feet. Can one crew take both jobs?");
    if (!S.FiveHolding && !S.TwoBracing) return LOCTEXT("TwoJobs","Five can hold the rail. Two can steady its pair of feet.");
    if (!S.FiveHolding) return LOCTEXT("WaitFive","Two has the feet. Five can hold the rail.");
    if (!S.TwoBracing) return LOCTEXT("WaitTwo","Five has the rail. Two can steady its feet.");
    if (!S.AtStop()) return LOCTEXT("MovingShadow","Watch the paper boat and its shadow as the carriage settles.");
    if (S.Seen==FCoastSevenPuzzle::AllStops)
        return S.Favorite==S.Stop ? FText::Format(LOCTEXT("YourOutline","Outline {0} is yours. Try another size or rejoin Seven to reset."),S.Stop+1) :
            LOCTEXT("ChooseOutline","You found all five sizes. Which outline will you keep for your theatre?");
    int Count=0;
    for (int I=0;I<FCoastSevenPuzzle::Stops;++I) if (S.Seen&(1u<<I)) ++Count;
    return FText::Format(LOCTEXT("CompareStops","Stop {0} of 5. You have seen {1} sizes. Which way makes the shadow larger?"),S.Stop+1,Count);
}
#undef LOCTEXT_NAMESPACE
