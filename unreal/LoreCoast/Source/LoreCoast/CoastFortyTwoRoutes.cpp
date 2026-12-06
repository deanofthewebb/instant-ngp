#include "CoastFortyTwoRoutes.h"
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

#define LOCTEXT_NAMESPACE "CoastFortyTwoRoutes"
using Action=FCoastFortyTwoPuzzle::EAction;

namespace
{
const TCHAR* RoutesSlotName=TEXT("LoreCoastFortyTwoRoutes01");
}

ACoastFortyTwoRoutes::ACoastFortyTwoRoutes()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Festival-cart depot")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Depot camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9): the depot pad in the
    // middle, both roads of twenty-one markers along the front, the scouts behind them and the
    // arrival mat in front of the depot shed. The camera sits low so the scouts at the roads' ends
    // do not lean at the frame's sides.
    Lens->SetRelativeLocation({0,-430,190});
    Lens->SetRelativeRotation((FVector(0,30,45)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Depot sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.7f);
}

bool ACoastFortyTwoRoutes::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    if (!Controller || Controller->GetViewTarget()!=&Room || !CoastChapters::Unlocked(42)) return false;
    if (TActorIterator<ACoastFortyTwoRoutes> It{World}; It) {It->Open(Room);return true;}
    if (auto* Depot=World->SpawnActor<ACoastFortyTwoRoutes>(FVector(21830,-28300,28),FRotator(0,180,0)))
    {
        Depot->Open(Room);return true;
    }
    return false;
}

void ACoastFortyTwoRoutes::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(RoutesSlotName);
    FCoastFortyTwoPuzzle Saved;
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
    Pose=-1;RunClock=-1.f;RunKind=ERun::None;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastFortyTwoReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastFortyTwoRoutes::HasSavedDeliveries()
{
    const auto Name=CoastSaveSlot(RoutesSlotName);
    FCoastFortyTwoPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastFortyTwoRoutes::Restore(const FString& Name,FCoastFortyTwoPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastFortyTwoPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastFortyTwoPuzzle::Decode(Record,Into);
}

void ACoastFortyTwoRoutes::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastFortyTwoRoutes::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastFortyTwoRoutes::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while seven markers are being counted.
    if (RunClock>=0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastFortyTwoRoutes::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    const bool HadArrived=Puzzle.Arrived;
    Puzzle.Use(A,true);
    Perform(A);
    Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Forty-Two routes action=%d split=%d scouted=%d,%d roads=%d,%d moved=%d,%d refused=%d,%d arrived=%d first=%d"),
        int(A),int(Puzzle.Split),Puzzle.MarkersScouted(0),Puzzle.MarkersScouted(1),Puzzle.RoadOf[0],Puzzle.RoadOf[1],
        Puzzle.MarkersMoved(0),Puzzle.MarkersMoved(1),Puzzle.RefusedCargo(),Puzzle.RefusedRoad(),int(Puzzle.Arrived),
        int(Puzzle.Arrived && !HadArrived));
}

void ACoastFortyTwoRoutes::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    StopRun();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastFortyTwoRoutes::StopRun()
{
    if (Cue) Cue->Stop();
    RunClock=-1.f;
}

bool ACoastFortyTwoRoutes::RunSounding() const
{
    return RunClock>=0.f && RunClock<RunBeat*FCoastFortyTwoPuzzle::PerSeven;
}

int ACoastFortyTwoRoutes::SoundingMarker() const
{
    return RunSounding() ? RunFirst+FMath::FloorToInt(RunClock/RunBeat) : -1;
}

void ACoastFortyTwoRoutes::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    if (RunClock>=0.f)
    {
        RunClock+=Dt;
        // The count comes to rest; its last sound is left to ring out.
        if (RunClock>=RunLength) RunClock=-1.f;
    }
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}

void ACoastFortyTwoRoutes::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastFortyTwoRoutes::RoadName(int Road)
{
    return Road==FCoastFortyTwoPuzzle::West ? LOCTEXT("WestName","west") : LOCTEXT("EastName","east");
}

FText ACoastFortyTwoRoutes::CargoName(int Cargo)
{
    return Cargo==FCoastFortyTwoPuzzle::Paper ? LOCTEXT("PaperName","paper screen") : LOCTEXT("SoundName","sound cart");
}

FText ACoastFortyTwoRoutes::Hint() const
{
    using FortyTwo=FCoastFortyTwoPuzzle;
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The depot works for this visit. Your deliveries could not be saved.");
    if (RunSounding())
    {
        if (RunKind==ERun::Scout)
            return FText::Format(LOCTEXT("Scouting","The Twenty-One counts seven markers along the {0} road: {1} of 21."),
                RoadName(RunRoad),FText::AsNumber(P.MarkersScouted(RunRoad)));
        return FText::Format(LOCTEXT("Steering","The {0} rolls seven markers along the {1} road: {2} of 21. There is no hurry."),
            CargoName(RunCargo),RoadName(RunRoad),FText::AsNumber(P.MarkersMoved(RunCargo)));
    }
    // A road that does not suit a cargo is refused, and the hint names the two numbers.
    if (const int Way=P.RefusedRoad(); Way>=0)
    {
        if (P.RefusedCargo()==FortyTwo::Paper)
            return FText::Format(LOCTEXT("TooBumpy","The {0} road has {1} bumps and the {2} road has {3}. The paper screen is fragile, so it takes the road with fewer bumps."),
                RoadName(Way),FText::AsNumber(FortyTwo::Bumps(Way)),RoadName(1-Way),FText::AsNumber(FortyTwo::Bumps(1-Way)));
        return FText::Format(LOCTEXT("TooNarrow","The sound cart is {0} planks wide. The {1} road narrows to {2} planks and the {3} road to {4}, so it takes the road it fits through."),
            FText::AsNumber(FortyTwo::Width(FortyTwo::Sound)),RoadName(Way),FText::AsNumber(FortyTwo::Narrowest(Way)),RoadName(1-Way),
            FText::AsNumber(FortyTwo::Narrowest(1-Way)));
    }
    if (!P.Split)
    {
        if (P.Complete()) return LOCTEXT("Done","Both carts are safe at the pavilion, and Forty-Two is whole on the arrival mat. The atlas board keeps both road choices.");
        if (P.Scouted[0]>0 || P.Scouted[1]>0)
            return LOCTEXT("Half","Forty-Two is whole again, but the deliveries are not finished. Split Forty-Two so each Twenty-One can watch a road.");
        return LOCTEXT("Meet","Forty-Two has come to the festival-cart depot. Two roads lead to the pavilion, the west road and the east road, each with 21 markers. Could Forty-Two become two scouts, one for each road?");
    }
    if (P.BothDelivered())
        return P.Complete() ? LOCTEXT("Again","Both roads are open and both carts are at the pavilion. Rejoin Forty-Two whenever you like.") :
            LOCTEXT("Rejoin","Both carts have arrived: 21 markers and 21 markers. Rejoin Forty-Two on the arrival mat.");
    if (!P.BothScouted())
    {
        if (P.Scouted[0]==0 && P.Scouted[1]==0)
            return LOCTEXT("Two","Two Twenty-Ones: 21 + 21 = 42. Each scouts one road, seven markers at a time: three sevens make twenty-one.");
        return FText::Format(LOCTEXT("Counting","The west road is scouted to marker {0} of 21 and the east road to marker {1} of 21. Scout both to the end before choosing."),
            FText::AsNumber(P.MarkersScouted(0)),FText::AsNumber(P.MarkersScouted(1)));
    }
    if (!P.Chosen(FortyTwo::Paper) && !P.Chosen(FortyTwo::Sound))
        return LOCTEXT("Choose","Both roads are scouted. The paper screen is fragile and needs the smoother road. The sound cart is 4 planks wide and needs a road it fits through. Choose a road for each.");
    for (int C=0;C<2;++C)
        if (!P.Chosen(C))
            return C==FortyTwo::Paper ? LOCTEXT("PaperNext","Explorer, the paper screen still needs its road. It is fragile: count the bumps.") :
                LOCTEXT("SoundNext","Navigator, the sound cart still needs its road. It is 4 planks wide: look at the gates.");
    return LOCTEXT("Steer","Each cart has its road. Steer them seven markers at a time, in any order. There is no hurry.");
}

FText ACoastFortyTwoRoutes::Reading() const
{
    using FortyTwo=FCoastFortyTwoPuzzle;
    const auto& P=Puzzle;
    if (!P.Split && P.Scouted[0]==0 && P.Scouted[1]==0) return FText::GetEmpty();
    auto Scout=[&](int R,const FText& Name)
    {
        const int Count=P.MarkersScouted(R);
        if (Count==0) return FText::Format(LOCTEXT("RoadNone","{0} road: not scouted"),Name);
        return FText::Format(LOCTEXT("RoadSome","{0} road, {1} of 21 markers: {2} bumps, narrowest gate {3} planks"),Name,
            FText::AsNumber(Count),FText::AsNumber(FortyTwo::BumpsTo(R,Count)),FText::AsNumber(FortyTwo::NarrowestTo(R,Count)));
    };
    auto Load=[&](int C)
    {
        if (!P.Chosen(C)) return FText::Format(LOCTEXT("LoadWaits","{0} at the depot"),CargoName(C));
        return FText::Format(LOCTEXT("LoadMoves","{0} on the {1} road, marker {2} of 21"),CargoName(C),RoadName(P.RoadOf[C]),
            FText::AsNumber(P.MarkersMoved(C)));
    };
    const FText Roads=FText::Format(LOCTEXT("Read","{0} · {1}"),Scout(0,LOCTEXT("WestFirst","West")),Scout(1,RoadName(1)));
    if (!P.BothScouted()) return Roads;
    return FText::Format(LOCTEXT("ReadLoads","{0} · {1} · {2}"),Roads,Load(0),Load(1));
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastFortyTwoRoutes::SeedComplete()
{
    using A=FCoastFortyTwoPuzzle::EAction;
    FCoastFortyTwoPuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::ScoutWest,A::ScoutWest,A::ScoutWest,A::ScoutEast,A::ScoutEast,A::ScoutEast,A::PaperWest,A::SoundEast,A::SteerPaper,A::SteerPaper,A::SteerPaper,A::SteerSound,A::SteerSound,A::SteerSound,A::Regroup},CoastSaveSlot(RoutesSlotName),TEXT("Forty-Two"));
}
#endif

#undef LOCTEXT_NAMESPACE
