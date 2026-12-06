#include "CoastTwentyFourTrolley.h"
#include "CoastChapters.h"
#include "CoastMapRoom.h"
#include "CoastSaveSlot.h"
#include "CoastSeed.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#define LOCTEXT_NAMESPACE "CoastTwentyFourTrolley"
using Action=FCoastTwentyFourPuzzle::EAction;
using EMisfit=FCoastTwentyFourPuzzle::EMisfit;

namespace
{
const TCHAR* TrolleySlotName=TEXT("LoreCoastTwentyFourTrolley01");
}

ACoastTwentyFourTrolley::ACoastTwentyFourTrolley()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Workshop doors")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Workshop camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9): the turning mat in front,
    // the workshop's back wall with the wide hatch, the side passage and the tall door, and through
    // the openings the delivery lane and the inlet. The camera sits low so that the 8-tall outline
    // and the tall door do not lean.
    Lens->SetRelativeLocation({0,-430,190});
    Lens->SetRelativeRotation((FVector(0,30,45)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Workshop sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.7f);
}

bool ACoastTwentyFourTrolley::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    // Twenty-Four follows the main mission before it.
    if (!Controller || Controller->GetViewTarget()!=&Room || !CoastChapters::Unlocked(24)) return false;
    if (TActorIterator<ACoastTwentyFourTrolley> It{World}; It) {It->Open(Room);return true;}
    if (auto* Trolley=World->SpawnActor<ACoastTwentyFourTrolley>(FVector(21830,-17100,28),FRotator(0,180,0)))
    {
        Trolley->Open(Room);return true;
    }
    return false;
}

void ACoastTwentyFourTrolley::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(TrolleySlotName);
    FCoastTwentyFourPuzzle Saved;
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
    Pose=-1;Busy=0.f;Trip=1.f;Route=0;bFitted=false;bFresh=false;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastTwentyFourReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastTwentyFourTrolley::HasSavedTemplates()
{
    const auto Name=CoastSaveSlot(TrolleySlotName);
    FCoastTwentyFourPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastTwentyFourTrolley::Restore(const FString& Name,FCoastTwentyFourPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastTwentyFourPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastTwentyFourPuzzle::Decode(Record,Into);
}

void ACoastTwentyFourTrolley::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastTwentyFourTrolley::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastTwentyFourTrolley::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while a Twelve is in the passage or the trolley is on its way to a door.
    if (Busy>0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastTwentyFourTrolley::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    const bool Had[2]={Puzzle.Passed[0],Puzzle.Passed[1]};
    bool Earned=false;
    Puzzle.Use(A,true);
    switch (A)
    {
    case Action::UnbarWide: case Action::UnbarTall:
        // A Twelve walks the side passage to the bar and back.
        Route=A==Action::UnbarWide ? 1 : 2;Trip=0.f;bFitted=true;bFresh=true;Busy=5.15f; break;
    case Action::TryWide: case Action::TryTall:
    {
        // The trolley rolls to the door: through to the lane and back if its outline fits, otherwise to the frame and back.
        const int Door=Puzzle.TriedDoor();
        bFitted=Puzzle.TriedMisfit()==EMisfit::None;bFresh=bFitted && !Had[Door];Earned=bFresh;
        Route=3+Door;Trip=0.f;Busy=bFitted ? 3.95f : 2.55f; break;
    }
    default: break;
    }
    Sound(A,Earned);Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Twenty-Four trolley action=%d split=%d outline=%dx%d bars=%d%d templates=%d%d tried=%d misfit=%d"),
        int(A),int(Puzzle.Split),Puzzle.Wide(),Puzzle.Tall(),int(Puzzle.Unbarred[0]),int(Puzzle.Unbarred[1]),
        int(Puzzle.Passed[0]),int(Puzzle.Passed[1]),Puzzle.TriedDoor(),int(Puzzle.TriedMisfit()));
}

void ACoastTwentyFourTrolley::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    if (Cue) Cue->Stop();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastTwentyFourTrolley::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    Busy=FMath::Max(0.f,Busy-Dt);
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}

void ACoastTwentyFourTrolley::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastTwentyFourTrolley::Hint() const
{
    using TwentyFour=FCoastTwentyFourPuzzle;
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The doors work for this visit. Your templates could not be saved.");
    auto DoorName=[](int Door) { return Door ? LOCTEXT("TallDoor","tall door") : LOCTEXT("WideHatch","wide hatch"); };
    if (Busy>0.f && (Route==1 || Route==2) && Trip<1.f)
        return FText::Format(LOCTEXT("Passage","A Twelve is 2 wide, so it fits the side passage. On the lane side it lifts the bar of the {0}."),DoorName(Route-1));
    // The last try at a door: a misfit names the two numbers that did not agree.
    const int Tried=P.TriedDoor();
    if (Tried>=0 && !P.Split)
    {
        if (Busy>0.f && Route>=3 && Outbound())
            return FText::Format(LOCTEXT("Rolling","To the {0}: the trolley is {1} wide and {2} tall, and the door is {3} wide and {4} tall. Will it fit?"),
                DoorName(Tried),FText::AsNumber(P.Wide()),FText::AsNumber(P.Tall()),FText::AsNumber(TwentyFour::DoorWide(Tried)),
                FText::AsNumber(TwentyFour::DoorTall(Tried)));
        switch (P.TriedMisfit())
        {
        case EMisfit::TooWide:
            return FText::Format(LOCTEXT("TooWide","Too wide: the trolley is {0} wide and the {1} is only {2} wide. Back on the turning mat, try another outline."),
                FText::AsNumber(P.Wide()),DoorName(Tried),FText::AsNumber(TwentyFour::DoorWide(Tried)));
        case EMisfit::TooTall:
            return FText::Format(LOCTEXT("TooTall","Too tall: the trolley is {0} tall and the {1} is only {2} tall. Back on the turning mat, try another outline."),
                FText::AsNumber(P.Tall()),DoorName(Tried),FText::AsNumber(TwentyFour::DoorTall(Tried)));
        default: break;
        }
        if (P.Complete())
            return FText::Format(LOCTEXT("FitsBoth","It fits: {0} wide and {1} tall goes through the {2}. Both templates are kept, and the delivery lane to the inlet is open."),
                FText::AsNumber(P.Wide()),FText::AsNumber(P.Tall()),DoorName(Tried));
        return FText::Format(LOCTEXT("Fits","It fits: {0} wide and {1} tall goes through the {2}, and that outline is kept as its template. Now find the outline for the {3}."),
            FText::AsNumber(P.Wide()),FText::AsNumber(P.Tall()),DoorName(Tried),DoorName(1-Tried));
    }
    if (P.Split)
    {
        if (P.Unbarred[0] && P.Unbarred[1]) return LOCTEXT("BarsUp","Both bars are up. Rejoin Twenty-Four on the trolley and take it to the doors.");
        if (P.Unbarred[0] || P.Unbarred[1])
            return FText::Format(LOCTEXT("OneBar","One bar is up. The other Twelve can take the side passage to the {0}."),DoorName(P.Unbarred[0] ? 1 : 0));
        return LOCTEXT("Two","Two Twelves: 12 + 12 = 24. Each Twelve is 2 wide and 6 tall, just right for the side passage. Send one to each door’s bar.");
    }
    if (P.Complete())
        return FText::Format(LOCTEXT("Done","Both templates are kept: {0} wide and {1} tall for the wide hatch, {2} wide and {3} tall for the tall door. The display trolley can reach the inlet whenever you like."),
            FText::AsNumber(TwentyFour::Wide(TwentyFour::Template(0))),FText::AsNumber(TwentyFour::Tall(TwentyFour::Template(0))),
            FText::AsNumber(TwentyFour::Wide(TwentyFour::Template(1))),FText::AsNumber(TwentyFour::Tall(TwentyFour::Template(1))));
    if (!P.Unbarred[0] && !P.Unbarred[1])
        return LOCTEXT("Meet","Twenty-Four’s display trolley must reach the delivery lane, but both doors are barred from the lane side and the side passage is only 2 wide. Could Twenty-Four become two friends who fit?");
    if (!P.Unbarred[0] || !P.Unbarred[1])
        return FText::Format(LOCTEXT("OneOpen","The {0} is open and the {1} is still barred. Try an outline at the open door, or split Twenty-Four again to lift the other bar."),
            DoorName(P.Unbarred[0] ? 0 : 1),DoorName(P.Unbarred[0] ? 1 : 0));
    if (P.Passed[0] || P.Passed[1])
        return FText::Format(LOCTEXT("OneKept","One template is kept. The same 24 cells make four outlines: which one fits the {0} in width and in height?"),
            DoorName(P.Passed[0] ? 1 : 0));
    return LOCTEXT("Whole","The same 24 cells make four outlines on the turning mat: 4 by 6, 6 by 4, 3 by 8 and 8 by 3. The trolley passes a door only if it fits in width and in height. Which outline fits which door?");
}

FText ACoastTwentyFourTrolley::Reading() const
{
    using TwentyFour=FCoastTwentyFourPuzzle;
    const auto& P=Puzzle;
    auto DoorState=[&](int Door)
    {
        return P.Passed[Door] ? LOCTEXT("Kept","template kept") : P.Unbarred[Door] ? LOCTEXT("Unbarred","open") : LOCTEXT("Barred","barred");
    };
    if (P.Split)
        return FText::Format(LOCTEXT("ReadTwelves","Each Twelve {0} wide, {1} tall · side passage {2} wide · wide hatch {3} · tall door {4}"),
            FText::AsNumber(TwentyFour::TwelveWide),FText::AsNumber(TwentyFour::TwelveTall),FText::AsNumber(TwentyFour::PassageWide),DoorState(0),DoorState(1));
    return FText::Format(LOCTEXT("Read","Trolley {0} wide, {1} tall: {0} × {1} = 24 · wide hatch {2} wide, {3} tall: {4} · tall door {5} wide, {6} tall: {7}"),
        FText::AsNumber(P.Wide()),FText::AsNumber(P.Tall()),FText::AsNumber(TwentyFour::DoorWide(0)),FText::AsNumber(TwentyFour::DoorTall(0)),DoorState(0),
        FText::AsNumber(TwentyFour::DoorWide(1)),FText::AsNumber(TwentyFour::DoorTall(1)),DoorState(1));
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastTwentyFourTrolley::SeedComplete()
{
    using A=FCoastTwentyFourPuzzle::EAction;
    FCoastTwentyFourPuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::UnbarWide,A::UnbarTall,A::Regroup,A::Low,A::TryWide,A::Tower,A::TryTall,A::Stand},CoastSaveSlot(TrolleySlotName),TEXT("Twenty-Four"));
}
#endif

#undef LOCTEXT_NAMESPACE
