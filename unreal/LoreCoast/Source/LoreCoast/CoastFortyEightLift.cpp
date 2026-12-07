#include "CoastFortyEightLift.h"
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

#define LOCTEXT_NAMESPACE "CoastFortyEightLift"
using Action=FCoastFortyEightPuzzle::EAction;

namespace
{
const TCHAR* LiftSlotName=TEXT("LoreCoastFortyEightLift01");
}

ACoastFortyEightLift::ACoastFortyEightLift()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Moon Deck lift")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Lift camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9): the quay in front, a cart lift
    // at each side with its board of marks, Moon Deck between them at the top of the lifts, and the moon
    // over the terrace behind. The camera sits low so that the lift frames do not lean.
    Lens->SetRelativeLocation({0,-430,190});
    Lens->SetRelativeRotation((FVector(0,30,45)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Lift sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.7f);
}

bool ACoastFortyEightLift::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    // Forty-Eight follows the main mission before it.
    if (!Controller || Controller->GetViewTarget()!=&Room || !CoastChapters::Unlocked(48)) return false;
    if (TActorIterator<ACoastFortyEightLift> It{World}; It) {It->Open(Room);return true;}
    if (auto* Lift=World->SpawnActor<ACoastFortyEightLift>(FVector(21830,-31100,28),FRotator(0,180,0)))
    {
        Lift->Open(Room);return true;
    }
    return false;
}

void ACoastFortyEightLift::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(LiftSlotName);
    FCoastFortyEightPuzzle Saved;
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
    Pose=-1;Busy=0.f;Rattle=0.f;Last=-1;Shown[0]=Shown[1]=-1;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastFortyEightReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastFortyEightLift::HasSavedStations()
{
    const auto Name=CoastSaveSlot(LiftSlotName);
    FCoastFortyEightPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastFortyEightLift::Restore(const FString& Name,FCoastFortyEightPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastFortyEightPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastFortyEightPuzzle::Decode(Record,Into);
}

void ACoastFortyEightLift::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastFortyEightLift::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastFortyEightLift::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while a platform is on its way, a project rolls to its station or a refused one rocks.
    if (Busy>0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastFortyEightLift::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    const int Had=Puzzle.Delivered();
    const bool WasReached=Puzzle.Reached;
    Puzzle.Use(A,true);
    const int Used=FCoastFortyEightPuzzle::LiftFor(A);
    if (Used>=0) Last=Used;
    switch (A)
    {
    // One turn of a wheel takes a little under a second.
    case Action::RaiseCase: case Action::RaiseKit: case Action::LowerCase: case Action::LowerKit: Busy=1.05f; break;
    case Action::UnloadCase: case Action::UnloadKit:
        // At the top the project rolls onto the deck. Below it, the project rocks on the platform and stays aboard.
        if (Puzzle.RefusedLift()>=0) {Rattle=.7f;Busy=.8f;}
        else Busy=1.7f;
        break;
    default: break;
    }
    Sound(A,Puzzle.Delivered()>Had || (Puzzle.Reached && !WasReached));Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Forty-Eight lift action=%d split=%d hold=%d%d marks=%d,%d unloaded=%d%d reached=%d refused=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.Hold[0]),int(Puzzle.Hold[1]),Puzzle.MarksUp(0),Puzzle.MarksUp(1),
        int(Puzzle.Unloaded[0]),int(Puzzle.Unloaded[1]),int(Puzzle.Reached),Puzzle.RefusedLift());
}

void ACoastFortyEightLift::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    if (Cue) Cue->Stop();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastFortyEightLift::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    Busy=FMath::Max(0.f,Busy-Dt);
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}

void ACoastFortyEightLift::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastFortyEightLift::Hint() const
{
    using FortyEight=FCoastFortyEightPuzzle;
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The lifts work for this visit. Your stations could not be saved.");
    auto Project=[](int Which) { return Which ? LOCTEXT("Kit","sound kit") : LOCTEXT("Case","paper-theatre case"); };
    if (!P.Split)
    {
        if (P.Complete())
            return LOCTEXT("Done","Both projects have reached Moon Deck, and Forty-Eight is whole again: 24 + 24 = 48. The lifts stay ready for the carts whenever you like.");
        if (P.Delivered()>0 || P.MarksUp(0)>0 || P.MarksUp(1)>0)
            return LOCTEXT("Half","Forty-Eight is whole again, but a project is still below Moon Deck. Split Forty-Eight so that each Twenty-Four can hold a wheel.");
        return LOCTEXT("Meet","The paper-theatre case and the sound kit wait on two lift platforms below Moon Deck. Each lift has its own wheel, and one friend cannot hold two wheels. Could Forty-Eight become two friends, one for each wheel?");
    }
    // The last try to unload below the deck: the hint names the two numbers that did not agree.
    const int Early=P.RefusedLift();
    if (Early>=0)
        return FText::Format(LOCTEXT("Early","Not yet: the platform is at mark {0} and Moon Deck is at mark 24. A platform unloads only at the top, so the {1} stays aboard. {2} marks to go."),
            FText::AsNumber(P.MarksUp(Early)),Project(Early),FText::AsNumber(FortyEight::Marks-P.MarksUp(Early)));
    if (P.Delivered()==2)
        return LOCTEXT("Clear","Both projects are at their stations on Moon Deck, and both lifts are clear. Rejoin Forty-Eight.");
    if (!P.Hold[0] && !P.Hold[1])
    {
        if (P.Delivered()==0) return LOCTEXT("Two","Two Twenty-Fours: 24 + 24 = 48. Send one to each lift’s wheel.");
        return FText::Format(LOCTEXT("Other","The {0} is on Moon Deck. Send a Twenty-Four to the other lift’s wheel for the {1}."),
            Project(P.Unloaded[0] ? 0 : 1),Project(P.Unloaded[0] ? 1 : 0));
    }
    // Speak of the lift whose wheel was used last, unless its project is already on the deck and the other is in hand.
    int Lift=Last>=0 && P.Hold[Last] ? Last : P.Hold[0] ? 0 : 1;
    if (P.Unloaded[Lift] && P.Hold[1-Lift]) Lift=1-Lift;
    if (P.Unloaded[Lift])
        return FText::Format(LOCTEXT("OneUp","The {0} is at its station on Moon Deck. Now the {1}: send the other Twenty-Four to its lift’s wheel."),
            Project(Lift),Project(1-Lift));
    if (P.AtDeck(Lift))
        return Lift ? LOCTEXT("LevelKit","Three eights make 24: the platform is level with Moon Deck. Roll the sound kit onto the deck.") :
            LOCTEXT("LevelCase","Four sixes make 24: the platform is level with Moon Deck. Roll the paper-theatre case onto the deck.");
    if (P.Turned[Lift]==0)
        return FText::Format(LOCTEXT("First","This wheel lifts its platform {0} marks a turn, and Moon Deck is 24 marks up. How many turns will the {1} need?"),
            FText::AsNumber(FortyEight::Step(Lift)),Project(Lift));
    return FText::Format(LOCTEXT("More","{0} of 24 marks, counting in {1}. {2} marks to go: how many more turns?"),
        FText::AsNumber(P.MarksUp(Lift)),Lift ? LOCTEXT("Eights","eights") : LOCTEXT("Sixes","sixes"),
        FText::AsNumber(FortyEight::Marks-P.MarksUp(Lift)));
}

FText ACoastFortyEightLift::Reading() const
{
    using FortyEight=FCoastFortyEightPuzzle;
    const auto& P=Puzzle;
    if (!P.Split && P.Delivered()==0 && P.MarksUp(0)==0 && P.MarksUp(1)==0) return FText::GetEmpty();
    auto Board=[&](int Which)
    {
        return FText::Format(LOCTEXT("Board","{0} × {1} = {2} of 24 marks"),FText::AsNumber(FortyEight::Step(Which)),
            FText::AsNumber(P.Turned[Which]),FText::AsNumber(P.MarksUp(Which)));
    };
    return FText::Format(LOCTEXT("Read","Case lift {0} · kit lift {1} · on Moon Deck: {2} of 2 projects"),
        Board(0),Board(1),FText::AsNumber(P.Delivered()));
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastFortyEightLift::SeedComplete()
{
    using A=FCoastFortyEightPuzzle::EAction;
    FCoastFortyEightPuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::CaseWheel,A::RaiseCase,A::RaiseCase,A::RaiseCase,A::RaiseCase,A::UnloadCase,
        A::KitWheel,A::RaiseKit,A::RaiseKit,A::RaiseKit,A::UnloadKit,A::Regroup},CoastSaveSlot(LiftSlotName),TEXT("Forty-Eight"));
}
#endif

#undef LOCTEXT_NAMESPACE
