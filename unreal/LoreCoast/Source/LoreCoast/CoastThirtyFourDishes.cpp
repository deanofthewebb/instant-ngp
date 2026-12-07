#include "CoastThirtyFourDishes.h"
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

#define LOCTEXT_NAMESPACE "CoastThirtyFourDishes"
using Action=FCoastThirtyFourPuzzle::EAction;

namespace
{
const TCHAR* DishesSlotName=TEXT("LoreCoastThirtyFourDishes01");
}

ACoastThirtyFourDishes::ACoastThirtyFourDishes()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Inlet listening dishes")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Inlet camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9), looking up the inlet:
    // the west bank and its dish on the left, the east bank and its dish on the right, the five
    // buoys down the middle and the trace board over the water at the back.
    Lens->SetRelativeLocation({0,-430,190});
    Lens->SetRelativeRotation((FVector(0,30,45)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Voice=CreateDefaultSubobject<UAudioComponent>(TEXT("Inlet recording"));
    Voice->SetupAttachment(GetRootComponent());
    Voice->bAutoActivate=false;
    Voice->SetVolumeMultiplier(.8f);
    // The recording is heard left and right, so this voice is never placed in the world.
    Voice->bAllowSpatialization=false;
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Inlet feedback"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.66f);
}

bool ACoastThirtyFourDishes::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    if (!Controller || Controller->GetViewTarget()!=&Room || !CoastChapters::Unlocked(34)) return false;
    if (TActorIterator<ACoastThirtyFourDishes> It{World}; It) {It->Open(Room);return true;}
    if (auto* Inlet=World->SpawnActor<ACoastThirtyFourDishes>(FVector(21830,-22700,28),FRotator(0,180,0)))
    {
        Inlet->Open(Room);return true;
    }
    return false;
}

void ACoastThirtyFourDishes::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(DishesSlotName);
    FCoastThirtyFourPuzzle Saved;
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
    Pose=-1;PlayClock=-1.f;Busy=0.f;Refused=-1;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastThirtyFourReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastThirtyFourDishes::HasSavedStereo()
{
    const auto Name=CoastSaveSlot(DishesSlotName);
    FCoastThirtyFourPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastThirtyFourDishes::Restore(const FString& Name,FCoastThirtyFourPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastThirtyFourPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastThirtyFourPuzzle::Decode(Record,Into);
}

void ACoastThirtyFourDishes::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastThirtyFourDishes::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastThirtyFourDishes::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while a Seventeen is on its way, a dish turns or the recording plays.
    if (Busy>0.f || PlayClock>=0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastThirtyFourDishes::Use(Action A)
{
    if (!Can(A))
    {
        // A try the rules turn down changes nothing; the panel says why.
        if (IsCurrent() && Busy<=0.f && PlayClock<0.f && A!=Action::Begin) Refused=int(A);
        return;
    }
    if (A==Action::Back) {Back();return;}
    Refused=-1;
    Puzzle.Use(A,true);
    switch (A)
    {
    case Action::Regroup: case Action::WestDish: case Action::EastDish: Busy=.9f; break;
    case Action::WestFarther: case Action::WestNearer: case Action::EastFarther: case Action::EastNearer: Busy=.35f; break;
    case Action::Record: Busy=.6f; break;
    default: break;
    }
    if (A==Action::Compare) Play();
    else Sound(A);
    Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Thirty-Four dishes action=%d split=%d dishes=%d%d aims=%d,%d agree=%d recorded=%d compared=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.AtDish[0]),int(Puzzle.AtDish[1]),Puzzle.Aim[0],Puzzle.Aim[1],Puzzle.Agree(),
        int(Puzzle.Recorded),int(Puzzle.Compared));
}

void ACoastThirtyFourDishes::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    StopPlaying();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastThirtyFourDishes::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    Busy=FMath::Max(0.f,Busy-Dt);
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

void ACoastThirtyFourDishes::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastThirtyFourDishes::Hint() const
{
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The dishes work for this visit. Your recording could not be saved.");
    if (PlayClock>=0.f)
        return LOCTEXT("Playing","The west channel plays on the left and the east channel on the right: seventeen marks each, thirty-four in all. Do they ring together?");
    if (Refused>=0)
    {
        // The last key asked for something the rules turn down. Say why; nothing was changed.
        const Action Asked=static_cast<Action>(Refused);
        if (Asked==Action::Compare)
            return P.Recorded ? LOCTEXT("NoCompare","Comparing takes both channels in one head. Rejoin Thirty-Four first.") :
                LOCTEXT("NoChannels","There is nothing to compare yet. Match the two traces and record them first.");
        if (Asked==Action::Record)
        {
            if (P.Recorded) return LOCTEXT("HasRecording","Both channels are already recorded. Thirty-Four, rejoined, compares them.");
            return P.BothListening() ? FText::Format(LOCTEXT("NoRecord","The channels would not line up: only {0} of 17 marks agree. Turn the dishes until every mark agrees."),
                FText::AsNumber(P.Agree())) : LOCTEXT("NoListeners","A recording needs a Seventeen listening at each dish.");
        }
        if (!P.Split) return LOCTEXT("NoSeventeen","Each dish needs its own Seventeen. Split Thirty-Four first.");
        return P.AtDish[FCoastThirtyFourPuzzle::DishFor(Asked)] ? LOCTEXT("NoBuoy","That is the last buoy on that side. Turn the dish the other way.") :
            LOCTEXT("NoTurn","A dish turns only with its own Seventeen listening at it.");
    }
    if (!P.Split)
    {
        if (P.Complete())
            return LOCTEXT("Done","The inlet's stereo recording is saved: 17 + 17 = 34 marks that ring together. The bell is the fourth buoy, and that is where the next signal should be tested.");
        if (P.Recorded) return LOCTEXT("Carry","Thirty-Four carries both channels: 17 + 17 = 34 marks. Compare them, west on the left and east on the right.");
        return LOCTEXT("Meet","Thirty-Four has found a listening dish on each bank of the inlet. A bell rings at one of the five buoys. Could Thirty-Four become two friends, one for each dish?");
    }
    if (!P.AtDish[0] && !P.AtDish[1])
        return P.Recorded ? LOCTEXT("TwoDone","Two Seventeens: 17 + 17 = 34. The channels are recorded. Rejoin Thirty-Four to compare them, or listen again.") :
            LOCTEXT("Two","Two Seventeens: 17 + 17 = 34. Send one to the dish on each bank: the amber west dish on the left, the teal east dish on the right.");
    if (!P.BothListening())
        return LOCTEXT("One","This dish draws what it hears on the board, in its own colour: seventeen marks, one for each of its Seventeen's cells. The other dish needs its Seventeen too.");
    if (P.Matched())
        return P.Recorded ? LOCTEXT("Kept","All seventeen marks agree, and both channels are recorded. Rejoin Thirty-Four to compare them.") :
            LOCTEXT("Match","All seventeen marks agree: both dishes point at the bell. Record the two channels.");
    if (P.Aim[0]==P.Aim[1])
        return FText::Format(LOCTEXT("SameBuoy","Both dishes point at the same buoy, but only {0} of 17 marks agree. The bell is not there. Try another buoy."),
            FText::AsNumber(P.Agree()));
    return FText::Format(LOCTEXT("Turn","{0} of 17 marks agree. A dish that points away from the bell loses rings: the west dish from the end, the east dish from the beginning. Turn each dish until its trace is whole."),
        FText::AsNumber(P.Agree()));
}

FText ACoastThirtyFourDishes::Reading() const
{
    const auto& P=Puzzle;
    if (!P.Split && !P.Recorded) return FText::GetEmpty();
    const FText Aims=FText::Format(LOCTEXT("Aims","West dish: buoy {0} of 5 · east dish: buoy {1} of 5"),
        FText::AsNumber(P.Aim[0]+1),FText::AsNumber(P.Aim[1]+1));
    if (!P.Split) return FText::Format(LOCTEXT("ReadKept","{0} · recorded: 17 + 17 = 34 marks"),Aims);
    if (!P.BothListening()) return FText::Format(LOCTEXT("ReadOne","{0} · both dishes must listen before the traces can be compared"),Aims);
    return FText::Format(LOCTEXT("Read","{0} · {1} of 17 marks agree"),Aims,FText::AsNumber(P.Agree()));
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastThirtyFourDishes::SeedComplete()
{
    using A=FCoastThirtyFourPuzzle::EAction;
    FCoastThirtyFourPuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::WestDish,A::EastDish,A::WestFarther,A::WestFarther,A::EastFarther,A::Record,A::Regroup,A::Compare},CoastSaveSlot(DishesSlotName),TEXT("Thirty-Four"));
}
#endif

#undef LOCTEXT_NAMESPACE
