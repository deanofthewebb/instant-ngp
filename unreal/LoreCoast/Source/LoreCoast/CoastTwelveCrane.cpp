#include "CoastTwelveCrane.h"
#include "CoastSeed.h"
#include "CoastMapRoom.h"
#include "CoastNineBench.h"
#include "CoastSaveSlot.h"
#include "CoastTenWindows.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#define LOCTEXT_NAMESPACE "CoastTwelveCrane"
using Action=FCoastTwelvePuzzle::EAction;

namespace
{
const TCHAR* CraneSlotName=TEXT("LoreCoastTwelveCrane01");
}

ACoastTwelveCrane::ACoastTwelveCrane()
{
    PrimaryActorTick.bCanEverTick=true;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Loading bay")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Loading bay camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // About 59 degrees across a 4:3 iPad (vertical field held against 16:9): Twelve on the
    // near apron, both crates at the beam's tips, and the far plinths across the dry bay.
    Lens->SetRelativeLocation({0,-460,270});
    Lens->SetRelativeRotation((FVector(0,60,66)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(74);
    Cue=CreateDefaultSubobject<UAudioComponent>(TEXT("Crane sounds"));
    Cue->SetupAttachment(GetRootComponent());
    Cue->bAutoActivate=false;
    Cue->SetVolumeMultiplier(.7f);
}

bool ACoastTwelveCrane::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    // Twelve follows Ten's kept duet.
    if (!Controller || Controller->GetViewTarget()!=&Room || !Room.HasSavedCourtyardInvitation() ||
        !ACoastNineBench::HasSavedPhrase() || !ACoastTenWindows::HasSavedDuet()) return false;
    if (TActorIterator<ACoastTwelveCrane> It{World}; It) {It->Open(Room);return true;}
    if (auto* Bay=World->SpawnActor<ACoastTwelveCrane>(FVector(21830,-10200,28),FRotator(0,180,0)))
    {
        Bay->Open(Room);return true;
    }
    return false;
}

void ACoastTwelveCrane::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController();Slot=CoastSaveSlot(CraneSlotName);
    FCoastTwelvePuzzle Saved;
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
    Pose=-1;Busy=0.f;Drop=1.f;
    SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastTwelveReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}

bool ACoastTwelveCrane::HasSavedCrates()
{
    const auto Name=CoastSaveSlot(CraneSlotName);
    FCoastTwelvePuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.Complete();
}

bool ACoastTwelveCrane::Restore(const FString& Name,FCoastTwelvePuzzle& Into)
{
    TArray<uint8> Bytes;FCoastTwelvePuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastTwelvePuzzle::Decode(Record,Into);
}

void ACoastTwelveCrane::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}

bool ACoastTwelveCrane::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}

bool ACoastTwelveCrane::Can(Action A) const
{
    if (!IsCurrent()) return false;
    if (A==Action::Back) return true;
    // Nothing else moves while the crane rolls or the crates settle.
    if (Busy>0.f) return false;
    return Puzzle.Can(A,true);
}

void ACoastTwelveCrane::Use(Action A)
{
    if (!Can(A)) return;
    if (A==Action::Back) {Back();return;}
    const int Tried=Puzzle.TriedCount();
    Puzzle.Use(A,true);
    if (A==Action::Crank) Busy=2.7f;
    if (A==Action::Release) {Busy=1.3f;Drop=0.f;}
    Sound(A,Puzzle.TriedCount()>Tried);Write();Draw(0.f);
    UE_LOG(LogTemp,Display,TEXT("Twelve crane action=%d split=%d seated=%d%d marks=%d,%d torque=%d far=%d delivered=%d regrouped=%d tried=%d"),
        int(A),int(Puzzle.Split),int(Puzzle.Seated[0]),int(Puzzle.Seated[1]),Puzzle.Mark[0],Puzzle.Mark[1],Puzzle.Torque(),
        int(Puzzle.Far),int(Puzzle.Delivered),int(Puzzle.Regrouped),Puzzle.TriedCount());
}

void ACoastTwelveCrane::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    if (Cue) Cue->Stop();
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}

void ACoastTwelveCrane::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    Busy=FMath::Max(0.f,Busy-Dt);
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}

void ACoastTwelveCrane::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}

FText ACoastTwelveCrane::Hint() const
{
    const auto& P=Puzzle;
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The crane works for this visit. Your crates could not be saved.");
    if (Busy>0.f && Drop<1.f) return LOCTEXT("Lowering","The hooks let go. Both crates settle on their plinths.");
    if (Busy>0.f)
        return P.Far ? LOCTEXT("Across","The handwheel turns and the crane rolls across the dry bay.") :
            LOCTEXT("Home","The handwheel turns and the crane rolls back to the near apron.");
    if (!P.Split)
    {
        if (P.Complete())
            return FText::Format(LOCTEXT("Done","The crates stand on their plinths, and Twelve has tested {0} uneven placements. Split Twelve to try more."),
                FText::AsNumber(P.TriedCount()));
        if (P.Testing())
            return LOCTEXT("Test","Twelve is whole again. Split Twelve and seat the two Sixes on different marks. Which way will the beam tip?");
        return LOCTEXT("Meet","Twelve has found a little hand-crane in the dry loading bay. Its beam has two arms. Could Twelve become two friends, one for each arm?");
    }
    if (!P.Seated[0] && !P.Seated[1])
        return P.Delivered && !P.Regrouped ? LOCTEXT("Rejoin","Both Sixes are off the crane. Rejoin Twelve before testing the balance.") :
            LOCTEXT("Two","Two Sixes: 6 + 6 = 12. Send one Six to each arm of the crane.");
    if (!P.Crewed())
        return P.Delivered && !P.Regrouped ? LOCTEXT("StepOff","Let the other Six step off too, then rejoin Twelve.") :
            LOCTEXT("One","One Six tips the beam toward her arm. The crane will not roll until the other arm is crewed.");
    if (P.Torque()!=0)
        return P.Testing() ? LOCTEXT("Tipped","The beam tips toward the Six sitting farther out. Try another placement, or make it level again.") :
            LOCTEXT("Uneven","The beam tips toward the Six sitting farther out. Move a Six so both sit on the same mark.");
    if (!P.Delivered)
        return P.Far ? LOCTEXT("Release","Both crates hang over their plinths. Release them.") :
            LOCTEXT("Level","Level! Turn the handwheel to carry both crates across the dry bay.");
    if (P.Far) return LOCTEXT("Back","The crates are exhibit cases now. Turn the handwheel to bring the crane back.");
    if (!P.Regrouped) return LOCTEXT("Off","The crane is home. Let both Sixes step off, then rejoin Twelve.");
    return LOCTEXT("Steady","Level: the same push on each arm. Move one Six to test an uneven placement.");
}

FText ACoastTwelveCrane::Reading() const
{
    const auto& P=Puzzle;
    if (!P.Split) return P.Testing() ? FText::Format(LOCTEXT("Tried","Uneven placements tested: {0}"),FText::AsNumber(P.TriedCount())) : FText::GetEmpty();
    auto Arm=[&](int Side)
    {
        return P.Seated[Side] ? FText::Format(LOCTEXT("Push","6 × {0} = {1}"),FText::AsNumber(P.Mark[Side]),FText::AsNumber(P.Push(Side))) :
            LOCTEXT("Empty","empty");
    };
    const FText Balance=P.Torque()==0 ? LOCTEXT("IsLevel","is level") : P.Torque()>0 ? LOCTEXT("TipsLeft","tips left") : LOCTEXT("TipsRight","tips right");
    return FText::Format(LOCTEXT("Arms","Left arm {0} · right arm {1} · the beam {2}"),Arm(0),Arm(1),Balance);
}

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void ACoastTwelveCrane::SeedComplete()
{
    using A=FCoastTwelvePuzzle::EAction;
    FCoastTwelvePuzzle Seeded;
    CoastSeedSave(Seeded,{A::Begin,A::Regroup,A::LeftArm,A::RightArm,A::Crank,A::Release,A::Crank,A::LeftArm,A::RightArm,A::Regroup,A::Regroup,A::LeftArm,A::RightArm,A::LeftOut,A::RightOut,A::LeftArm,A::RightArm,A::Regroup},CoastSaveSlot(CraneSlotName),TEXT("Twelve"));
}
#endif

#undef LOCTEXT_NAMESPACE
