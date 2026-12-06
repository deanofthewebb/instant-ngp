#include "CoastEighteenLock.h"
#include "CoastSeed.h"
#include "CoastFifteenHarbor.h"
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

#define LOCTEXT_NAMESPACE "CoastEighteenLock"
using Action=FCoastEighteenPuzzle::EAction;

namespace
{
const TCHAR* LockSlotName=TEXT("LoreCoastEighteenLock01");
}

ACoastEighteenLock::ACoastEighteenLock()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Demonstration lock")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Lock camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9), looking down the dry
    // chamber: both banks, both winches, the two-leaf bridge and the bank path around the lock head.
    Lens->SetRelativeLocation({0,-340,300});
    Lens->SetRelativeRotation((FVector(0,65,10)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Lock sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.7f);
}

bool ACoastEighteenLock::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    // Eighteen follows Fifteen's confirmed exhibit.
    if (!Controller || Controller->GetViewTarget()!=&Room || !Room.HasSavedCourtyardInvitation() ||
        !ACoastNineBench::HasSavedPhrase() || !ACoastTenWindows::HasSavedDuet() || !ACoastTwelveCrane::HasSavedCrates() ||
        !ACoastFifteenHarbor::HasSavedExhibit()) return false;
    if (TActorIterator<ACoastEighteenLock> It{World}; It) {It->Open(Room);return true;}
    if (auto* Lock=World->SpawnActor<ACoastEighteenLock>(FVector(21830,-12900,28),FRotator(0,180,0)))
    {
        Lock->Open(Room);return true;
    }
    return false;
}

void ACoastEighteenLock::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(LockSlotName);
    FCoastEighteenPuzzle Saved;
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
    Pose=-1;Busy=0.f;Trip=1.f;Route=0;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastEighteenReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastEighteenLock::HasSavedBridge()
{
    const auto Name=CoastSaveSlot(LockSlotName);
    FCoastEighteenPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastEighteenLock::Restore(const FString& Name,FCoastEighteenPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastEighteenPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastEighteenPuzzle::Decode(Record,Into);
}

void ACoastEighteenLock::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastEighteenLock::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastEighteenLock::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while a leaf turns or the walker is on the way.
    if (Busy>0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastEighteenLock::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    const bool WasOpened=Puzzle.Opened,WasCycled=Puzzle.Cycled;
    Puzzle.Use(A,true);
    switch (A)
    {
    case Action::Lower: case Action::Raise: Busy=.75f; break;
    case Action::Walk: Busy=2.7f;Route=1;Trip=0.f; break;
    case Action::Cross: Busy=1.8f;Route=2;Trip=0.f; break;
    case Action::LowerAll: case Action::RaiseAll: Busy=1.9f; break;
    default: break;
    }
    Sound(A,(Puzzle.Opened && !WasOpened) || (Puzzle.Cycled && !WasCycled));Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Eighteen lock action=%d split=%d hold=%d%d leaves=%d,%d side=%d opened=%d crossed=%d cycled=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.Hold[0]),int(Puzzle.Hold[1]),Puzzle.Leaf[0],Puzzle.Leaf[1],Puzzle.Side,
        int(Puzzle.Opened),int(Puzzle.Crossed),int(Puzzle.Cycled));
}

void ACoastEighteenLock::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    if (Cue) Cue->Stop();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastEighteenLock::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    Busy=FMath::Max(0.f,Busy-Dt);
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}

void ACoastEighteenLock::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastEighteenLock::Hint() const
{
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The lock works for this visit. Your bridge could not be saved.");
    if (Busy>0.f && Route==1 && Trip<1.f) return LOCTEXT("Walking","The bank path leads around the lock head. It is always open.");
    if (Busy>0.f && Route==2 && Trip<1.f) return LOCTEXT("Crossing","Across the bridge: the market and the garden are joined.");
    if (!P.Split)
    {
        if (P.Complete())
            return P.Level() ? LOCTEXT("Done","The bridge opens both ways. Eighteen can raise and lower it whenever you like, and the bank path is always there.") :
                LOCTEXT("DoneUp","The whole bridge is up, and the bank path still leads around. Eighteen can lower it with all eighteen marks.");
        if (P.Opened)
            return P.RaisedWhole && !P.Level() ? LOCTEXT("UpWhole","The whole bridge is up. Nobody is stranded: the bank path still leads around. Lower it again with all eighteen marks.") :
                LOCTEXT("Whole","Both leaves are level. Eighteen can work both winches at once: raise the whole bridge, then lower it again.");
        if (P.Leaf[0]>0 || P.Leaf[1]>0) return LOCTEXT("Half","Eighteen is whole again, but the bridge is not open yet. Split Eighteen so each Nine can hold a winch.");
        return LOCTEXT("Meet","Eighteen has found a two-leaf bridge over the dry lock, with a winch on each bank. Could Eighteen become two friends, one for each winch?");
    }
    if (P.Level()) return LOCTEXT("Meetup","9 + 9 = 18 marks, and the leaves meet. Cross the bridge, or rejoin Eighteen to work the whole bridge.");
    if (P.Leaf[P.Side]==FCoastEighteenPuzzle::Turns)
        return LOCTEXT("Around","This leaf is level. Walk the bank path around the lock head to the other winch.");
    if (!P.Hold[P.Side])
        return P.Hold[1-P.Side] ? LOCTEXT("OtherBank","A Nine holds the winch on the other bank. The winch on your bank needs its Nine too.") :
            LOCTEXT("Two","Two Nines: 9 + 9 = 18. Send a Nine to the winch on each bank.");
    if (P.Leaf[P.Side]==0) return LOCTEXT("First","The Nine holds this winch. Pay out three marks at a time: three threes make nine.");
    return FText::Format(LOCTEXT("More","{0} of 9 marks are out on this winch. Keep going."),FText::AsNumber(P.MarksOut(P.Side)));
}

FText ACoastEighteenLock::Reading() const
{
    const auto& P=Puzzle;
    if (!P.Split && !P.Opened && P.MarksOut()==0) return FText::GetEmpty();
    auto Winch=[&](int Bank)
    {
        return FText::Format(LOCTEXT("Winch","3 × {0} = {1} of 9"),FText::AsNumber(P.Leaf[Bank]),FText::AsNumber(P.MarksOut(Bank)));
    };
    return FText::Format(LOCTEXT("Read","Market winch {0} · garden winch {1} · bridge {2} of 18 marks · you are on the {3} bank"),
        Winch(0),Winch(1),FText::AsNumber(P.MarksOut()),P.Side==0 ? LOCTEXT("Market","market") : LOCTEXT("Garden","garden"));
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastEighteenLock::SeedComplete()
{
    using A=FCoastEighteenPuzzle::EAction;
    FCoastEighteenPuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::MarketWinch,A::Lower,A::Lower,A::Lower,A::GardenWinch,A::Walk,A::Lower,A::Lower,A::Lower,A::Cross,A::Regroup,A::RaiseAll,A::LowerAll},CoastSaveSlot(LockSlotName),TEXT("Eighteen"));
}
#endif

#undef LOCTEXT_NAMESPACE
