#include "CoastTwentyFivePanel.h"
#include "CoastSeed.h"
#include "CoastChapters.h"
#include "CoastMapRoom.h"
#include "CoastNineBench.h"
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

#define LOCTEXT_NAMESPACE "CoastTwentyFivePanel"
using Action=FCoastTwentyFivePuzzle::EAction;

namespace
{
const TCHAR* PanelSlotName=TEXT("LoreCoastTwentyFivePanel01");
}

ACoastTwentyFivePanel::ACoastTwentyFivePanel()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Inlet chart table")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Story panel camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9): the chart table and
    // Twenty on the left, Five in the middle and the story panel beside the inlet path on the right.
    Lens->SetRelativeLocation({0,-430,190});
    Lens->SetRelativeRotation((FVector(0,30,45)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Voice=CreateDefaultSubobject<UAudioComponent>(TEXT("Story panel cues"));
    Voice->SetupAttachment(GetRootComponent());
    Voice->bAutoActivate=false;
    Voice->SetVolumeMultiplier(.78f);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Chart table sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.66f);
}

bool ACoastTwentyFivePanel::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    if (!Controller || Controller->GetViewTarget()!=&Room || !CoastChapters::Unlocked(25)) return false;
    if (TActorIterator<ACoastTwentyFivePanel> It{World}; It) {It->Open(Room);return true;}
    if (auto* Table=World->SpawnActor<ACoastTwentyFivePanel>(FVector(21830,-18500,28),FRotator(0,180,0)))
    {
        Table->Open(Room);return true;
    }
    return false;
}

void ACoastTwentyFivePanel::Offer()
{
    // The windows take their cues from Nine's kept harbor phrase. Without one, the panel offers its own.
    FCoastTwentyFivePuzzle::FPhrase Phrase;
    bNinePhrase=ACoastNineBench::SavedPhrase(Phrase);
    if (bNinePhrase) Puzzle.Offer(Phrase);
}

void ACoastTwentyFivePanel::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(PanelSlotName);
    FCoastTwentyFivePuzzle Saved;
    bReadOnly=false;
    if (UGameplayStatics::DoesSaveGameExist(Slot,0))
    {
        if (Restore(Slot,Saved)) {Puzzle=Saved;bWriteFailed=false;}
        else bReadOnly=true;
    }
    Offer();
    if (!Panel.IsValid())
    {
        Build();BuildCast();EnableInput(Player.Get());Controls();
    }
    if (!Puzzle.Active) Puzzle.Use(Action::Begin,true);
    Pose=-1;Busy=0.f;HopClock=-1.f;StepClock=-1.f;PlayClock=-1.f;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastTwentyFiveReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastTwentyFivePanel::HasSavedPanel()
{
    const auto Name=CoastSaveSlot(PanelSlotName);
    FCoastTwentyFivePuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastTwentyFivePanel::Restore(const FString& Name,FCoastTwentyFivePuzzle& Into)
{
    TArray<uint8> Bytes;FCoastTwentyFivePuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastTwentyFivePuzzle::Decode(Record,Into);
}

void ACoastTwentyFivePanel::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastTwentyFivePanel::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastTwentyFivePanel::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while tiles fly to the panel or Twenty-Five reads it.
    if (PlayClock>=0.f || Busy>0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastTwentyFivePanel::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    const bool WasSplit=Puzzle.Split;
    const int Visited=Puzzle.Cursor;
    Puzzle.Use(A,true);
    // Rejoined around a finished panel, Twenty-Five reads it through; later it can read it again.
    if (A==Action::Play || (A==Action::Regroup && WasSplit && Puzzle.Ready())) Play(A==Action::Regroup);
    else Preview(A,Visited);
    // The five tiles of a lot fly between the chart table and the panel while Twenty hops.
    if (A==Action::Lay || A==Action::Lift) {Busy=.95f;HopClock=0.f;}
    // Five hops as she steps to another window.
    else if (Puzzle.Split && WasSplit && Puzzle.Cursor!=Visited) StepClock=0.f;
    Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Twenty-Five panel action=%d split=%d tiles=%d window=%d dressed=%d filled=%d ready=%d played=%d"),
        int(A),int(Puzzle.Split),Puzzle.TilesLaid(),Puzzle.Cursor,Puzzle.DressedCount(),Puzzle.Filled(),int(Puzzle.Ready()),
        int(Puzzle.Played));
}

void ACoastTwentyFivePanel::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    StopPlaying();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastTwentyFivePanel::Tick(float Dt)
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

void ACoastTwentyFivePanel::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastTwentyFivePanel::CueName(FCoastTwentyFivePuzzle::ESound Sound)
{
    using S=FCoastTwentyFivePuzzle::ESound;
    return Sound==S::Knock ? LOCTEXT("Knock","a rope knock") : Sound==S::Slap ? LOCTEXT("Slap","a water slap") :
        Sound==S::Reply ? LOCTEXT("Reply","the ferry’s reply") : LOCTEXT("Rest","a quiet beat");
}

FText ACoastTwentyFivePanel::Hint() const
{
    using D=FCoastTwentyFivePuzzle::EDetail;
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The panel works for this visit. Your story panel could not be saved.");
    if (PlayClock>=0.f) return LOCTEXT("Playing","Twenty-Five reads the panel row by row: four tiles and one window in every row.");
    if (!P.Split)
    {
        if (P.Complete())
            return LOCTEXT("Done","The story panel hangs beside the inlet path: twenty tiles and five windows. Twenty-Five can play it again, and each of you can still change your own part.");
        if (P.Laid>0) return LOCTEXT("Half","Twenty-Five is whole again, but the panel is not finished. Split Twenty-Five so Twenty and Five can go on.");
        return LOCTEXT("Meet","Twenty-Five has a story panel to fill: five places across and five down, with five windows kept free. Could Twenty-Five become two friends, one for the tiles and one for the windows?");
    }
    if (!P.Tiled())
    {
        if (P.Laid==0) return LOCTEXT("Two","Twenty and Five: 20 + 5 = 25. Twenty lays the story tiles five at a time, one in every row. The windows stay free for Five.");
        return FText::Format(LOCTEXT("Laying","{0} of 20 tiles are on the panel. Keep counting in fives. Five can start on the windows when all twenty are laid."),
            FText::AsNumber(P.TilesLaid()));
    }
    if (P.Ready()) return LOCTEXT("Rejoin","Twenty tiles and five windows: 20 + 5 = 25. Rejoin Twenty-Five to read the whole panel.");
    const FText Which=FText::AsNumber(P.Cursor+1);
    if (P.Dressed(P.Cursor))
        return FText::Format(LOCTEXT("Change","Window {0} has its shadow and its cue. Explorer, you can still change the shadow. Five can step on to the next window."),Which);
    if (P.Detail[P.Cursor]!=D::None) return FText::Format(LOCTEXT("NeedCue","Window {0} has its shadow. Navigator, attach its sound cue."),Which);
    if (P.Attached[P.Cursor]) return FText::Format(LOCTEXT("NeedShadow","Window {0} has its cue. Explorer, choose its shadow: the ferry, the lantern or the gull."),Which);
    return bNinePhrase ?
        FText::Format(LOCTEXT("Window","Five is at window {0}. Explorer, choose its shadow. Navigator, attach its sound cue from Nine’s harbor phrase."),Which) :
        FText::Format(LOCTEXT("WindowOwn","Five is at window {0}. Explorer, choose its shadow. Navigator, attach its sound cue from the harbor phrase."),Which);
}

FText ACoastTwentyFivePanel::Reading() const
{
    const auto& P=Puzzle;
    if (!P.Split && P.Laid==0) return FText::GetEmpty();
    const FText Count=FText::Format(LOCTEXT("Read","Tiles 5 × {0} = {1} of 20 · windows {2} of 5 · {3} of 25 places filled"),
        FText::AsNumber(P.Laid),FText::AsNumber(P.TilesLaid()),FText::AsNumber(P.DressedCount()),FText::AsNumber(P.Filled()));
    if (!P.Split || !P.Tiled()) return Count;
    // The Navigator sees which cue waits for the window Five is visiting.
    return FText::Format(LOCTEXT("ReadWindow","{0} · window {1}’s cue is {2}"),Count,FText::AsNumber(P.Cursor+1),
        CueName(P.Attached[P.Cursor] ? P.Cue[P.Cursor] : P.Offered[P.Cursor]));
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastTwentyFivePanel::SeedComplete()
{
    using A=FCoastTwentyFivePuzzle::EAction;
    FCoastTwentyFivePuzzle Seeded;
    // The cues come from Nine's own seeded save, as on a real visit.
    FCoastTwentyFivePuzzle::FPhrase Phrase;
    if (ACoastNineBench::SavedPhrase(Phrase)) Seeded.Offer(Phrase);
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::Lay,A::Lay,A::Lay,A::Lay,A::Ferry,A::Attach,A::Lantern,A::Attach,A::Gull,A::Attach,A::Lantern,A::Attach,A::Ferry,A::Attach,A::Regroup},CoastSaveSlot(PanelSlotName),TEXT("Twenty-Five"));
}
#endif

#undef LOCTEXT_NAMESPACE
