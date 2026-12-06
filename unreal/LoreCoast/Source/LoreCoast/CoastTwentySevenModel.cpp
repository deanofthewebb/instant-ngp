#include "CoastTwentySevenModel.h"
#include "CoastChapters.h"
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

#define LOCTEXT_NAMESPACE "CoastTwentySevenModel"
using Action=FCoastTwentySevenPuzzle::EAction;

namespace
{
const TCHAR* ModelSlotName=TEXT("LoreCoastTwentySevenModel01");
}

ACoastTwentySevenModel::ACoastTwentySevenModel()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Chart table")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Chart table camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9): the chart table with
    // the model at the front, the wall chart behind it, Eighteen's side on the left and the Nine's
    // on the right. The camera sits low so that tall Twenty-Seven does not lean at the frame's side.
    Lens->SetRelativeLocation({0,-430,190});
    Lens->SetRelativeRotation((FVector(0,30,45)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Chart table sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.7f);
}

bool ACoastTwentySevenModel::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    if (!Controller || Controller->GetViewTarget()!=&Room || !CoastChapters::Unlocked(27)) return false;
    if (TActorIterator<ACoastTwentySevenModel> It{World}; It) {It->Open(Room);return true;}
    if (auto* Table=World->SpawnActor<ACoastTwentySevenModel>(FVector(21830,-19900,28),FRotator(0,180,0)))
    {
        Table->Open(Room);return true;
    }
    return false;
}

void ACoastTwentySevenModel::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(ModelSlotName);
    FCoastTwentySevenPuzzle Saved;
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
    Pose=-1;Busy=0.f;Refused=-1;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastTwentySevenReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastTwentySevenModel::HasSavedLayers()
{
    const auto Name=CoastSaveSlot(ModelSlotName);
    FCoastTwentySevenPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastTwentySevenModel::Restore(const FString& Name,FCoastTwentySevenPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastTwentySevenPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastTwentySevenPuzzle::Decode(Record,Into);
}

void ACoastTwentySevenModel::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastTwentySevenModel::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastTwentySevenModel::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while a layer is on its way or the friends change places.
    if (Busy>0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastTwentySevenModel::Use(Action A)
{
    if (!Can(A))
    {
        // A try the rules turn down changes nothing; the panel says why.
        if (IsCurrent() && Busy<=0.f && A!=Action::Begin) Refused=int(A);
        return;
    }
    if (A==Action::Back) {Back();return;}
    const bool WasAssembled=Puzzle.Assembled,WasRevealed=Puzzle.Revealed;
    Refused=-1;
    Puzzle.Use(A,true);
    switch (A)
    {
    case Action::Regroup: case Action::Divide: Busy=.9f; break;
    case Action::LiftBed: case Action::LiftShore: case Action::LiftHill: Busy=.6f; break;
    case Action::SlideBed: case Action::SlideShore: case Action::SlideHill: Busy=1.f; break;
    case Action::Reverse: Busy=1.7f; break;
    default: break;
    }
    Sound(A,(Puzzle.Assembled && !WasAssembled) || (Puzzle.Revealed && !WasRevealed));Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Twenty-Seven model action=%d parts=%d lifted=%d seen=%u layers=%d stack=%d,%d,%d assembled=%d revealed=%d"),
        int(A),Puzzle.Parts,Puzzle.Lifted,Puzzle.Seen,Puzzle.Height,Puzzle.Stack[0],Puzzle.Stack[1],Puzzle.Stack[2],
        int(Puzzle.Assembled),int(Puzzle.Revealed));
}

void ACoastTwentySevenModel::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    if (Cue) Cue->Stop();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastTwentySevenModel::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    Busy=FMath::Max(0.f,Busy-Dt);
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}

void ACoastTwentySevenModel::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastTwentySevenModel::LayerName(int Layer)
{
    return Layer==FCoastTwentySevenPuzzle::Bed ? LOCTEXT("Bed","the seabed") :
        Layer==FCoastTwentySevenPuzzle::Shore ? LOCTEXT("Shore","the shore") : LOCTEXT("Hill","the hilltops");
}

FText ACoastTwentySevenModel::Hint() const
{
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The model works for this visit. Your layers could not be saved.");
    if (Refused>=0)
    {
        // The last key asked for something the rules turn down. Say why; nothing was changed.
        const Action Asked=static_cast<Action>(Refused);
        if (Asked==Action::Regroup) return LOCTEXT("NoJoin","Nine can only rejoin a whole Eighteen. Rejoin Eighteen first.");
        if (Asked==Action::Divide) return LOCTEXT("NoDivide","Only Eighteen can split in two again. Split Twenty-Seven into Eighteen and Nine first.");
        if (Asked==Action::Reverse)
            return P.Cube() ? LOCTEXT("NoTurn","Turning the whole cube over takes all twenty-seven. Rejoin Twenty-Seven first.") :
                LOCTEXT("NoCube","The model needs all three layers before Twenty-Seven can turn it over.");
        if (P.Parts!=3) return LOCTEXT("NoNine","Each layer needs its own Nine. Split until there are three Nines.");
        const int Wanted=FCoastTwentySevenPuzzle::LayerFor(Asked);
        const bool Lifting=Asked==Action::LiftBed || Asked==Action::LiftShore || Asked==Action::LiftHill;
        if (Lifting) return LOCTEXT("NoLift","That layer is on the model. Pull it off to look at it again.");
        return P.OnModel(Wanted) ? LOCTEXT("NoPull","Only the top layer pulls off. Take the layer above it away first.") :
            LOCTEXT("NoSlide","A layer is looked at before it goes on the model. Lift it first.");
    }
    if (P.Parts==1)
    {
        if (P.Cube())
        {
            if (P.RouteShows())
                return P.Revealed ? LOCTEXT("Found","The low route is found: three path cells cross the seabed from bank to bank. It lay beneath the top view all along. Every layer still pulls apart.") :
                    LOCTEXT("OnTop","The seabed is on top, so its path already shows. Reverse the stack and watch where the path goes.");
            if (P.Stack[1]==FCoastTwentySevenPuzzle::Route)
                return LOCTEXT("Middle","Reversing swaps the top and the bottom, and the middle layer stays in the middle. The seabed is in the middle. Split up and stack the layers in another order.");
            return P.Revealed ? LOCTEXT("Hidden","The route is beneath the top view again: nine cells show and eighteen lie under them. Reverse the stack to bring it back.") :
                LOCTEXT("Whole","Twenty-Seven is whole and so is the cube: three wide, three deep, three high. From above only the top nine cells show. Reverse the stack to see what lies at the bottom.");
        }
        if (P.Height>0) return LOCTEXT("Part","The model is not a cube yet. Split Twenty-Seven so each Nine can add its layer.");
        return LOCTEXT("Meet","Twenty-Seven has found three loose layers of an inlet model beside the chart table. Could Twenty-Seven become three friends, one for each layer?");
    }
    if (P.Parts==2)
        return P.Cube() ? LOCTEXT("TwoCube","Eighteen and Nine: 18 + 9 = 27. The cube is whole. Rejoin Twenty-Seven to turn it over, or split Eighteen to pull layers off.") :
            LOCTEXT("Two","Eighteen and Nine: 18 + 9 = 27. There are three layers and only two friends. Could Eighteen split again?");
    if (P.Lifted==FCoastTwentySevenPuzzle::Bed)
        return LOCTEXT("SeeBed","The seabed layer: six cells of water and a path of three across the middle. Slide it onto the model, or put it down.");
    if (P.Lifted==FCoastTwentySevenPuzzle::Shore)
        return LOCTEXT("SeeShore","The shore layer: land at the four corners and five cells of water. Slide it onto the model, or put it down.");
    if (P.Lifted==FCoastTwentySevenPuzzle::Hill)
        return LOCTEXT("SeeHill","The hilltop layer: two banks of three land cells and a channel of three between them. Slide it onto the model, or put it down.");
    if (P.Cube())
        return LOCTEXT("Cube","9 + 9 + 9 = 27 cells: three wide, three deep and three high, and no more. From above only the top nine show. Rejoin Twenty-Seven to reverse the stack.");
    if (P.Height==0)
        return P.Seen==0u ? LOCTEXT("Three","Three Nines: 9 + 9 + 9 = 27. Each Nine has one layer of nine cells. Lift a layer to look at it before it goes on the model.") :
            LOCTEXT("First","A layer that has been looked at can slide onto the model. Which layer should lie at the bottom?");
    return FText::Format(LOCTEXT("More","{0} of 27 cells are on the model, and the chart shows only the top nine. Look at each layer, then slide it on. The top layer can be pulled off again."),
        FText::AsNumber(P.CellsOn()));
}

FText ACoastTwentySevenModel::Reading() const
{
    const auto& P=Puzzle;
    if (P.Parts==1 && P.Height==0 && P.Seen==0u) return FText::GetEmpty();
    const int Looked=int(P.HasSeen(0))+int(P.HasSeen(1))+int(P.HasSeen(2));
    if (P.Height==0) return FText::Format(LOCTEXT("ReadNone","Layers looked at {0} of 3 · on the model 0 of 3 = 0 of 27 cells"),FText::AsNumber(Looked));
    return FText::Format(LOCTEXT("Read","Layers looked at {0} of 3 · on the model {1} of 3 = {2} of 27 cells · from above 9 show and {3} lie beneath · on top: {4}"),
        FText::AsNumber(Looked),FText::AsNumber(P.Height),FText::AsNumber(P.CellsOn()),FText::AsNumber(P.Beneath()),LayerName(P.Top()));
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastTwentySevenModel::SeedComplete()
{
    using A=FCoastTwentySevenPuzzle::EAction;
    FCoastTwentySevenPuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::Divide,A::LiftBed,A::SlideBed,A::LiftShore,A::SlideShore,A::LiftHill,A::SlideHill,A::Divide,A::Regroup,A::Reverse},CoastSaveSlot(ModelSlotName),TEXT("Twenty-Seven"));
}
#endif

#undef LOCTEXT_NAMESPACE
