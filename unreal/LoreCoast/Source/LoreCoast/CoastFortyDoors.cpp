#include "CoastFortyDoors.h"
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

#define LOCTEXT_NAMESPACE "CoastFortyDoors"
using Action=FCoastFortyPuzzle::EAction;

namespace
{
const TCHAR* DoorsSlotName=TEXT("LoreCoastFortyDoors01");
}

ACoastFortyDoors::ACoastFortyDoors()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Festival pavilion")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Pavilion camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9): both doors, the two
    // strips of twenty cue lamps along the front, the join between them and Forty behind it.
    // The camera sits low so that the Twenties at the doors do not lean at the frame's sides.
    Lens->SetRelativeLocation({0,-430,190});
    Lens->SetRelativeRotation((FVector(0,30,45)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Pavilion cues"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.72f);
}

bool ACoastFortyDoors::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    if (!Controller || Controller->GetViewTarget()!=&Room || !CoastChapters::Unlocked(40)) return false;
    if (TActorIterator<ACoastFortyDoors> It{World}; It) {It->Open(Room);return true;}
    if (auto* Pavilion=World->SpawnActor<ACoastFortyDoors>(FVector(21830,-26900,28),FRotator(0,180,0)))
    {
        Pavilion->Open(Room);return true;
    }
    return false;
}

void ACoastFortyDoors::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(DoorsSlotName);
    FCoastFortyPuzzle Saved;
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
    Pose=-1;RunClock=-1.f;RunKind=ERun::None;bPremiere=false;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastFortyReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastFortyDoors::HasSavedRehearsal()
{
    const auto Name=CoastSaveSlot(DoorsSlotName);
    FCoastFortyPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastFortyDoors::Restore(const FString& Name,FCoastFortyPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastFortyPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastFortyPuzzle::Decode(Record,Into);
}

void ACoastFortyDoors::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastFortyDoors::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastFortyDoors::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while a run of cue lamps plays.
    if (RunClock>=0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastFortyDoors::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    const bool WasComplete=Puzzle.Complete();
    Puzzle.Use(A,true);
    Perform(A);
    bPremiere=!WasComplete && Puzzle.Complete();
    Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Forty doors action=%d split=%d doors=%d%d cues=%d,%d held=%d%d opener=%d played=%u refused=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.AtDoor[0]),int(Puzzle.AtDoor[1]),Puzzle.CuesReady(0),Puzzle.CuesReady(1),
        int(Puzzle.Held[0]),int(Puzzle.Held[1]),Puzzle.Opener,Puzzle.Played,Puzzle.RefusedTest());
}

void ACoastFortyDoors::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    StopRun();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastFortyDoors::StopRun()
{
    if (Cue) Cue->Stop();
    RunClock=-1.f;bPremiere=false;
}

bool ACoastFortyDoors::RunSounding() const
{
    return RunClock>=0.f && RunClock<RunBeat*RunCount;
}

void ACoastFortyDoors::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    if (RunClock>=0.f)
    {
        RunClock+=Dt;
        // The lamps come to rest; the last chime is left to ring out.
        if (RunClock>=RunLength) {RunClock=-1.f;bPremiere=false;}
    }
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}

void ACoastFortyDoors::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastFortyDoors::OpeningName(int Opening)
{
    return Opening==0 ? LOCTEXT("PaperName","paper") : LOCTEXT("SoundName","sound");
}

FText ACoastFortyDoors::Hint() const
{
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The pavilion works for this visit. Your rehearsal could not be saved.");
    if (RunSounding())
    {
        if (RunKind==ERun::Show)
            return FText::Format(LOCTEXT("Showing","Forty plays the whole show. The {0} opening begins and the {1} opening follows: twenty cues and twenty more make forty."),
                OpeningName(P.Opener),OpeningName(1-P.Opener));
        if (RunKind==ERun::Test)
            return FText::Format(LOCTEXT("Testing","A light runs along the {0} opening, from its door toward the join in the middle."),OpeningName(RunOpening));
        return FText::Format(LOCTEXT("Rehearsing","Five more {0} cues: {1} of 20."),OpeningName(RunOpening),FText::AsNumber(P.CuesReady(RunOpening)));
    }
    // A join tested too early is refused, and the hint names the numbers.
    if (const int Short=P.ShortOpening(); Short>=0)
    {
        const int Tested=P.RefusedTest()-1;
        if (Short==Tested)
            return FText::Format(LOCTEXT("ShortHere","The light stops at cue {0}. The join is at cue 20, so the {1} opening needs {2} more cues before the join can hold."),
                FText::AsNumber(P.CuesReady(Short)),OpeningName(Short),FText::AsNumber(FCoastFortyPuzzle::Cues-P.CuesReady(Short)));
        return FText::Format(LOCTEXT("ShortThere","The {0} opening reaches the join with all 20 cues, but the {1} opening is only at cue {2} of 20. A join needs both sides."),
            OpeningName(Tested),OpeningName(Short),FText::AsNumber(P.CuesReady(Short)));
    }
    if (!P.Split)
    {
        if (P.Complete())
            return FText::Format(LOCTEXT("Done","The show can be entered from either side. Tonight the {0} opening begins, and the {1} opening is kept. Change it whenever you like, or play all forty cues again."),
                OpeningName(P.Opener),OpeningName(1-P.Opener));
        if (P.JoinHolds())
            return FText::Format(LOCTEXT("Whole","Forty is whole again, and the join holds from both doors. Tonight the {0} opening begins. Play the whole show: twenty cues and twenty more."),
                OpeningName(P.Opener));
        if (P.Rehearsed[0]>0 || P.Rehearsed[1]>0)
            return LOCTEXT("Half","Forty is whole again, but the two openings are not joined yet. Split Forty so each Twenty can hold a door.");
        return LOCTEXT("Meet","Forty has come to the festival pavilion, which has a door on each side: the paper door and the sound door. Could Forty become two friends, one for each door?");
    }
    if (P.JoinHolds()) return LOCTEXT("Rejoin","The join holds from both doors: 20 + 20 = 40 cues. Rejoin Forty to play the whole show.");
    if (P.BothReady())
    {
        for (int D=0;D<2;++D)
        {
            if (!P.Held[D]) continue;
            return P.AtDoor[1-D] ? FText::Format(LOCTEXT("OtherDoor","The join holds from the {0} door. Test it from the {1} door too."),OpeningName(D),OpeningName(1-D)) :
                FText::Format(LOCTEXT("OtherDoorAway","The join holds from the {0} door. Send a Twenty to the {1} door to test it from there too."),OpeningName(D),OpeningName(1-D));
        }
        return P.AtDoor[0] || P.AtDoor[1] ? LOCTEXT("TestNow","Both openings reach the middle, twenty cues each. Test the join from one door, and then from the other.") :
            LOCTEXT("TestAway","Both openings reach the middle, twenty cues each. Send a Twenty to a door to test the join.");
    }
    if (!P.AtDoor[0] && !P.AtDoor[1] && P.Rehearsed[0]==0 && P.Rehearsed[1]==0)
        return LOCTEXT("Two","Two Twenties: 20 + 20 = 40. Send a Twenty to each door.");
    // Guide the opening that still needs cues and has its Twenty at the door, the paper door first.
    for (int D=0;D<2;++D)
    {
        if (!P.AtDoor[D] || P.Ready(D)) continue;
        if (P.Rehearsed[D]>0)
            return FText::Format(LOCTEXT("Counting","{0} of 20 {1} cues are rehearsed. Keep counting in fives."),FText::AsNumber(P.CuesReady(D)),OpeningName(D));
        return D==0 ? LOCTEXT("StartPaper","A Twenty holds the paper door. Explorer, rehearse the paper opening five cues at a time: four fives make twenty.") :
            LOCTEXT("StartSound","A Twenty holds the sound door. Navigator, rehearse the sound opening five cues at a time: four fives make twenty.");
    }
    const int Needs=P.Ready(0) ? 1 : 0;
    return FText::Format(LOCTEXT("NeedsTwenty","The {0} opening is at cue {1} of 20. It needs a Twenty at the {0} door."),OpeningName(Needs),FText::AsNumber(P.CuesReady(Needs)));
}

FText ACoastFortyDoors::Reading() const
{
    const auto& P=Puzzle;
    if (!P.Split && P.Rehearsed[0]==0 && P.Rehearsed[1]==0) return FText::GetEmpty();
    auto Fives=[&](int D)
    {
        return FText::Format(LOCTEXT("Fives","5 × {0} = {1} of 20"),FText::AsNumber(P.Rehearsed[D]),FText::AsNumber(P.CuesReady(D)));
    };
    const FText Join=P.JoinHolds() ? LOCTEXT("JoinBoth","holds from both doors") : P.Held[0] ? LOCTEXT("JoinPaper","holds from the paper door") :
        P.Held[1] ? LOCTEXT("JoinSound","holds from the sound door") : LOCTEXT("JoinNone","is not tested yet");
    const FText Line=FText::Format(LOCTEXT("Read","Paper opening {0} · sound opening {1} · the join {2} · tonight the {3} opening begins"),
        Fives(0),Fives(1),Join,OpeningName(P.Opener));
    if (P.Played==0) return Line;
    return FText::Format(LOCTEXT("ReadPlayed","{0} · all 40 cues played from {1}"),Line,
        P.Played==3u ? LOCTEXT("PlayedBoth","both doors") : P.Played==1u ? LOCTEXT("PlayedPaper","the paper door") : LOCTEXT("PlayedSound","the sound door"));
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastFortyDoors::SeedComplete()
{
    using A=FCoastFortyPuzzle::EAction;
    FCoastFortyPuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::PaperDoor,A::RehearsePaper,A::RehearsePaper,A::RehearsePaper,A::RehearsePaper,A::SoundDoor,A::RehearseSound,A::RehearseSound,A::RehearseSound,A::RehearseSound,A::TestPaper,A::TestSound,A::Regroup,A::Play},CoastSaveSlot(DoorsSlotName),TEXT("Forty"));
}
#endif

#undef LOCTEXT_NAMESPACE
