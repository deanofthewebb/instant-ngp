#include "CoastThirtyCanopy.h"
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

#define LOCTEXT_NAMESPACE "CoastThirtyCanopy"
using Action=FCoastThirtyPuzzle::EAction;
using ESpot=FCoastThirtyPuzzle::ESpot;
using ERefusal=FCoastThirtyPuzzle::ERefusal;

namespace
{
const TCHAR* CanopySlotName=TEXT("LoreCoastThirtyCanopy01");
}

ACoastThirtyCanopy::ACoastThirtyCanopy()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Rehearsal pavilion")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Pavilion camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9), looking in from the inlet
    // at the stage: both masts with their marks and handwheels, the two halves of the canopy and the
    // ridge pole between them. The camera sits low so that the Fifteens at the wheels do not lean.
    Lens->SetRelativeLocation({0,-430,190});
    Lens->SetRelativeRotation((FVector(0,30,45)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Pavilion sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.7f);
}

bool ACoastThirtyCanopy::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    if (!Controller || Controller->GetViewTarget()!=&Room || !CoastChapters::Unlocked(30)) return false;
    if (TActorIterator<ACoastThirtyCanopy> It{World}; It) {It->Open(Room);return true;}
    if (auto* Pavilion=World->SpawnActor<ACoastThirtyCanopy>(FVector(21830,-21300,28),FRotator(0,180,0)))
    {
        Pavilion->Open(Room);return true;
    }
    return false;
}

void ACoastThirtyCanopy::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(CanopySlotName);
    FCoastThirtyPuzzle Saved;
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
    Pose=-1;Busy=0.f;RehearseClock=-1.f;TryClock=-1.f;MissClock=-1.f;PropSeen[0]=PropSeen[1]=-1;PropTime[0]=PropTime[1]=1.f;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastThirtyReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastThirtyCanopy::HasSavedPavilion()
{
    const auto Name=CoastSaveSlot(CanopySlotName);
    FCoastThirtyPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastThirtyCanopy::Restore(const FString& Name,FCoastThirtyPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastThirtyPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastThirtyPuzzle::Decode(Record,Into);
}

void ACoastThirtyCanopy::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastThirtyCanopy::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastThirtyCanopy::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while a half is on its way, a prop travels or Thirty rehearses.
    if (Busy>0.f || RehearseClock>=0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastThirtyCanopy::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    const bool WasJoined=Puzzle.Joined,WasComplete=Puzzle.Complete();
    Puzzle.Use(A,true);
    const bool Refused=Puzzle.Refused()!=ERefusal::None;
    switch (A)
    {
    case Action::RaiseLeft: case Action::LowerLeft: case Action::RaiseRight: case Action::LowerRight: Busy=.8f; break;
    case Action::Latch:
        // A refused latch shakes red at the front of the ridge pole and stays open.
        Busy=1.f;
        if (Refused) {MissClock=0.f;Busy=1.2f;}
        break;
    case Action::Rehearse: RehearseClock=0.f; break;
    case Action::ScreenLeft: case Action::ScreenCentre: case Action::ScreenRight:
    case Action::TrayLeft: case Action::TrayCentre: case Action::TrayRight:
        // A prop that is set down travels and stands up; a refused one goes out to the spot it asked for and comes back.
        Busy=1.45f;
        if (Refused)
        {
            TryProp=FCoastThirtyPuzzle::MovesScreen(A) ? 0 : 1;TrySpot=FCoastThirtyPuzzle::SpotFor(A);TryClock=0.f;Busy=TryLength+.15f;
        }
        break;
    default: break;
    }
    Sound(A,(Puzzle.Joined && !WasJoined) || (Puzzle.Complete() && !WasComplete));Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Thirty canopy action=%d split=%d hold=%d%d halves=%d,%d joined=%d rehearsed=%d screen=%d tray=%d refused=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.Hold[0]),int(Puzzle.Hold[1]),Puzzle.MarksUp(0),Puzzle.MarksUp(1),int(Puzzle.Joined),
        int(Puzzle.Rehearsed),int(Puzzle.Screen),int(Puzzle.Tray),int(Puzzle.Refused()));
}

void ACoastThirtyCanopy::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    if (Cue) Cue->Stop();
    RehearseClock=-1.f;
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastThirtyCanopy::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    Busy=FMath::Max(0.f,Busy-Dt);
    if (RehearseClock>=0.f)
    {
        RehearseClock+=Dt;
        // Thirty holds the last beat a moment before the stage is free again.
        if (RehearseClock>=RehearseBeat*RehearseBeats+.9f) RehearseClock=-1.f;
    }
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}

void ACoastThirtyCanopy::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastThirtyCanopy::SpotName(ESpot Spot)
{
    return Spot==ESpot::Left ? LOCTEXT("SpotLeft","front left") : Spot==ESpot::Right ? LOCTEXT("SpotRight","front right") :
        Spot==ESpot::Centre ? LOCTEXT("SpotCentre","front centre") : LOCTEXT("SpotWaiting","waiting by the step");
}

FText ACoastThirtyCanopy::Hint() const
{
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The pavilion works for this visit. Your layout could not be saved.");
    if (RehearseClock>=0.f) return LOCTEXT("Rehearsing","Thirty rehearses beneath the big top: five, ten, fifteen on the left, and five, ten, fifteen on the right.");
    if (!P.Split)
    {
        if (P.Rehearsed)
        {
            if (P.Refused()==ERefusal::Blocks)
                return LOCTEXT("Blocks","The centre spot lies on the sight line between the stage and the inlet. From the water, nobody could see the show. Choose a side.");
            if (P.Refused()==ERefusal::Taken) return LOCTEXT("Taken","The other prop already stands on that side. One spot holds one prop.");
            if (P.Complete())
                return LOCTEXT("Done","The rehearsal pavilion is open, and the inlet can see the stage. The paper screen and the sound tray can still trade sides, and Thirty can rehearse again.");
            if (P.Placed(P.Screen) || P.Placed(P.Tray)) return LOCTEXT("OneMore","One prop stands at the front. Bring the other to the free side.");
            return LOCTEXT("Furnish","A good rehearsal. Now bring the paper screen and the sound tray up to the front of the stage, and keep the view from the inlet clear.");
        }
        if (P.Joined) return LOCTEXT("ReadyRehearse","The roofline is joined: 15 + 15 = 30. Thirty stands beneath the big top. Time for a rehearsal.");
        if (P.MarksUp()>0) return LOCTEXT("Half","Thirty is whole again, but the roofline is not joined yet. Split Thirty so each Fifteen can hold a handwheel.");
        return LOCTEXT("Meet","Thirty has found a little big top lying slack beside the inlet, with a handwheel at each mast. Could Thirty become two friends, one for each wheel?");
    }
    if (P.Joined)
        return P.Complete() ? LOCTEXT("OpenSplit","The pavilion is open, and two Fifteens are looking around. Rejoin Thirty to rehearse again.") :
            P.Rehearsed ? LOCTEXT("PropsSplit","The rehearsal is done. Rejoin Thirty to bring the paper screen and the sound tray up to the stage.") :
            LOCTEXT("Latched","The ridge is latched and the big top stands. Rejoin Thirty for a rehearsal beneath it.");
    if (P.Refused()==ERefusal::Uneven)
        return FText::Format(LOCTEXT("Uneven","The roofline is uneven: {0} marks on the left and {1} on the right. The latch closes only with both halves at fifteen."),
            FText::AsNumber(P.MarksUp(0)),FText::AsNumber(P.MarksUp(1)));
    if (P.Refused()==ERefusal::Low)
        return FText::Format(LOCTEXT("Low","The roofline is level, but both halves stand at {0}. The ridge latch sits at mark fifteen."),FText::AsNumber(P.MarksUp(0)));
    if (P.AtRidge())
        return P.Hold[0] && P.Hold[1] ? LOCTEXT("ReadyLatch","Both halves stand at fifteen: 15 + 15 = 30. Try the ridge latch.") :
            LOCTEXT("BothHold","Both halves stand at fifteen. Both Fifteens hold their wheels while the ridge is latched.");
    if (!P.Hold[0] && !P.Hold[1])
        return P.MarksUp()>0 ? LOCTEXT("BackToWheels","The halves wait where the wheels left them. Send a Fifteen back to a handwheel.") :
            LOCTEXT("Two","Two Fifteens: 15 + 15 = 30. Send a Fifteen to each handwheel.");
    if (P.MarksUp()==0) return LOCTEXT("First","A Fifteen holds a handwheel. One turn raises that half five marks: three fives make fifteen.");
    // One half is done and its Fifteen still holds the wheel, while the other wheel stands alone.
    for (int Side=0;Side<2;++Side)
        if (P.Hold[Side] && !P.Hold[1-Side] && P.Half[Side]==FCoastThirtyPuzzle::Turns)
            return Side==0 ? LOCTEXT("NowRight","The left half stands at fifteen. The right handwheel needs its Fifteen too.") :
                LOCTEXT("NowLeft","The right half stands at fifteen. The left handwheel needs its Fifteen too.");
    return FText::Format(LOCTEXT("More","{0} of 15 marks on the left and {1} of 15 on the right. Keep counting in fives, and try the ridge latch whenever you like."),
        FText::AsNumber(P.MarksUp(0)),FText::AsNumber(P.MarksUp(1)));
}

FText ACoastThirtyCanopy::Reading() const
{
    const auto& P=Puzzle;
    if (!P.Split && !P.Joined && P.MarksUp()==0) return FText::GetEmpty();
    if (P.Joined)
        return FText::Format(LOCTEXT("ReadJoined","Roofline joined: 15 + 15 = 30 marks · paper screen {0} · sound tray {1}"),
            SpotName(P.Screen),SpotName(P.Tray));
    auto Half=[&](int Side)
    {
        return FText::Format(LOCTEXT("HalfMarks","5 × {0} = {1} of 15"),FText::AsNumber(P.Half[Side]),FText::AsNumber(P.MarksUp(Side)));
    };
    return FText::Format(LOCTEXT("Read","Left half {0} · right half {1} · roofline {2} of 30 marks"),Half(0),Half(1),FText::AsNumber(P.MarksUp()));
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastThirtyCanopy::SeedComplete()
{
    using A=FCoastThirtyPuzzle::EAction;
    FCoastThirtyPuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::LeftWheel,A::RaiseLeft,A::RaiseLeft,A::RaiseLeft,A::RightWheel,A::RaiseRight,A::RaiseRight,A::RaiseRight,A::Latch,A::Regroup,A::Rehearse,A::ScreenLeft,A::TrayRight},CoastSaveSlot(CanopySlotName),TEXT("Thirty"));
}
#endif

#undef LOCTEXT_NAMESPACE
