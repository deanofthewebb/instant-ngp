#include "CoastFifteenHarbor.h"
#include "CoastSeed.h"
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

#define LOCTEXT_NAMESPACE "CoastFifteenHarbor"
using Action=FCoastFifteenPuzzle::EAction;

namespace
{
const TCHAR* HarborSlotName=TEXT("LoreCoastFifteenHarbor01");
}

ACoastFifteenHarbor::ACoastFifteenHarbor()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Quay workbench")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Workbench camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9): the screen and its
    // case on the left, Fifteen in the middle, the sound tray on the right and the cart in front.
    Lens->SetRelativeLocation({0,-330,200});
    Lens->SetRelativeRotation((FVector(0,60,99)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Voice=CreateDefaultSubobject<UAudioComponent>(TEXT("Exhibit phrase"));
    Voice->SetupAttachment(GetRootComponent());
    Voice->bAutoActivate=false;
    Voice->SetVolumeMultiplier(.78f);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Workbench sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.66f);
}

bool ACoastFifteenHarbor::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    // Fifteen follows Twelve's delivered crates.
    if (!Controller || Controller->GetViewTarget()!=&Room || !Room.HasSavedCourtyardInvitation() ||
        !ACoastNineBench::HasSavedPhrase() || !ACoastTenWindows::HasSavedDuet() || !ACoastTwelveCrane::HasSavedCrates()) return false;
    if (TActorIterator<ACoastFifteenHarbor> It{World}; It) {It->Open(Room);return true;}
    if (auto* Bench=World->SpawnActor<ACoastFifteenHarbor>(FVector(21830,-11500,28),FRotator(0,180,0)))
    {
        Bench->Open(Room);return true;
    }
    return false;
}

void ACoastFifteenHarbor::Offer()
{
    FCoastFifteenPuzzle::FPhrase Phrase;
    if (ACoastNineBench::SavedPhrase(Phrase)) Puzzle.Offer(0,Phrase);
    std::array<FCoastFifteenPuzzle::FPhrase,2> Verses;
    if (ACoastTenWindows::SavedVerses(Verses)) {Puzzle.Offer(1,Verses[0]);Puzzle.Offer(2,Verses[1]);}
    Puzzle.Settle();
}

void ACoastFifteenHarbor::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(HarborSlotName);
    FCoastFifteenPuzzle Saved;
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
    Pose=-1;Busy=0.f;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastFifteenReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastFifteenHarbor::HasSavedExhibit()
{
    const auto Name=CoastSaveSlot(HarborSlotName);
    FCoastFifteenPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Confirmed;
}

bool ACoastFifteenHarbor::Restore(const FString& Name,FCoastFifteenPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastFifteenPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastFifteenPuzzle::Decode(Record,Into);
}

void ACoastFifteenHarbor::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastFifteenHarbor::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastFifteenHarbor::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    if (PlayClock>=0.f || Busy>0.f) return false;
    // Rejoined, Fifteen can play the confirmed exhibit's phrase again.
    if (A==Action::Listen && !Puzzle.Split) return Puzzle.Confirmed;
    return Puzzle.Can(A,true);
}

void ACoastFifteenHarbor::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    if (A==Action::Listen && !Puzzle.Split) {Play(Puzzle.Phrase,true);return;}
    const bool WasSplit=Puzzle.Split;
    Puzzle.Use(A,true);
    if (A==Action::Listen) Play(Puzzle.Options[Puzzle.Choice],false);
    else if (A==Action::Regroup && WasSplit && Puzzle.Confirmed && Puzzle.Exhibit()) Play(Puzzle.Phrase,true);
    else
    {
        if (A==Action::Cart) Busy=2.8f;
        Preview(A);
    }
    Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Fifteen harbor action=%d split=%d screen=%d tray=%d folded=%d choice=%d packed=%d from=%d confirmed=%d cart=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.AtScreen),int(Puzzle.AtTray),Puzzle.Folded,Puzzle.Choice,int(Puzzle.Packed),
        Puzzle.PackedFrom,int(Puzzle.Confirmed),int(Puzzle.CartTaken));
}

void ACoastFifteenHarbor::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    StopPlaying();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastFifteenHarbor::Tick(float Dt)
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

void ACoastFifteenHarbor::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastFifteenHarbor::PhraseName(int Choice)
{
    return Choice==0 ? LOCTEXT("NinePhrase","Nine’s harbor phrase") : Choice==1 ? LOCTEXT("TenVerse","Ten’s first verse") :
        LOCTEXT("TenReply","Ten’s reply");
}

FText ACoastFifteenHarbor::Hint() const
{
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The workbench works for this visit. Your exhibit could not be saved.");
    if (PlayClock>=0.f)
        return bFifteenPlaying ? LOCTEXT("FifteenPlays","Fifteen plays the exhibit’s phrase from the sound tray, slot by slot.") :
            FText::Format(LOCTEXT("Checking","Five checks {0} on the tray, slot by slot."),PhraseName(P.Choice));
    if (Busy>0.f) return LOCTEXT("Rolling","The quay cart rolls the portable harbor along the quay.");
    if (P.CartTaken)
        return FText::Format(LOCTEXT("Away","The portable harbor rides the quay cart, and the cart route along the quay is open. Its phrase is {0}."),
            PhraseName(P.PackedFrom));
    if (!P.Split)
    {
        if (P.Confirmed) return LOCTEXT("Confirmed","Fifteen has confirmed the complete exhibit. Take the quay cart, or listen to the phrase again.");
        if (P.Folded>0 || P.Packed) return LOCTEXT("Unfinished","Fifteen is whole again, but the exhibit is not packed yet. Split Fifteen to finish.");
        return LOCTEXT("Meet","Fifteen has a portable harbor to pack: a ten-panel travel screen and a five-slot sound tray. Could Fifteen become two friends, one for each?");
    }
    if (!P.AtScreen && !P.AtTray && P.Folded==0 && !P.Packed)
        return LOCTEXT("Two","Ten and Five: 10 + 5 = 15. Ten can steady the screen, and Five can check the sound tray.");
    if (!P.Cased())
    {
        if (!P.AtScreen) return LOCTEXT("Steady","The screen needs Ten to steady it before it folds.");
        if (P.Folded==0) return LOCTEXT("Fold","Ten steadies the screen. Explorer, fold it into its case two panels at a time.");
        return FText::Format(LOCTEXT("Folding","{0} of 10 panels are in the case. Keep counting in twos."),FText::AsNumber(2*P.Folded));
    }
    if (!P.Packed || (P.AtTray && P.Choice!=P.PackedFrom))
    {
        if (!P.AtTray) return LOCTEXT("Tray","All ten panels are in the case. Now Five can check a phrase on the sound tray.");
        if (P.HeardChoice()) return FText::Format(LOCTEXT("PackIt","Navigator, pack {0} with the screen, or choose another phrase."),PhraseName(P.Choice));
        return LOCTEXT("Choose","Navigator, choose which saved phrase travels with the screen. Five checks it on the tray before it is packed.");
    }
    return FText::Format(LOCTEXT("Rejoin","The screen is cased and {0} is packed. Rejoin Fifteen to confirm the complete exhibit."),PhraseName(P.PackedFrom));
}

FText ACoastFifteenHarbor::Reading() const
{
    const auto& P=Puzzle;
    if (!P.Split && P.Folded==0 && !P.Packed) return FText::GetEmpty();
    const FText Packed=P.Packed ? FText::Format(LOCTEXT("PackedPhrase","packed: {0}"),PhraseName(P.PackedFrom)) : LOCTEXT("NoPhrase","no phrase packed");
    if (P.Split && P.AtTray && !P.CartTaken)
        return FText::Format(LOCTEXT("ReadTray","Screen {0} of 10 panels cased · on the tray: {1} · {2}"),
            FText::AsNumber(2*P.Folded),PhraseName(P.Choice),Packed);
    return FText::Format(LOCTEXT("Read","Screen {0} of 10 panels cased · {1}"),FText::AsNumber(2*P.Folded),Packed);
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastFifteenHarbor::SeedComplete()
{
    using A=FCoastFifteenPuzzle::EAction;
    FCoastFifteenPuzzle Seeded;
    // The saved phrases come from Nine's and Ten's own seeded saves, as on a real visit.
    FCoastFifteenPuzzle::FPhrase Phrase;
    if (ACoastNineBench::SavedPhrase(Phrase)) Seeded.Offer(0,Phrase);
    std::array<FCoastFifteenPuzzle::FPhrase,2> Verses;
    if (ACoastTenWindows::SavedVerses(Verses)) {Seeded.Offer(1,Verses[0]);Seeded.Offer(2,Verses[1]);}
    Seeded.Settle();
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::TenToScreen,A::Fold,A::Fold,A::Fold,A::Fold,A::Fold,A::FiveToTray,A::Listen,A::Pack,A::Regroup},CoastSaveSlot(HarborSlotName),TEXT("Fifteen"));
}
#endif

#undef LOCTEXT_NAMESPACE
