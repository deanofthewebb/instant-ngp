#include "CoastEightCourtyard.h"
#include "CoastMapRoom.h"
#include "CoastSaveSlot.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/SWidget.h"

#define LOCTEXT_NAMESPACE "CoastEightCourtyard"
using Action=FCoastEightPuzzle::EAction;

ACoastEightCourtyard::ACoastEightCourtyard()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    Tags.Add(TEXT("CoastExcursion"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Harbor paving")));
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Courtyard camera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    // Far enough back that both Fours at their handwheels and the joined Eight stay inside a 4:3 frame.
    Lens->SetRelativeLocation({17,-322,171});
    Lens->SetRelativeRotation((FVector(0,36,126)-Lens->GetRelativeLocation()).Rotation());
    Lens->SetFieldOfView(58);
}
bool ACoastEightCourtyard::Enter(ACoastMapRoom& Room)
{
    auto* World=Room.GetWorld();
    auto* Controller=World ? World->GetFirstPlayerController() : nullptr;
    if (!Controller || Controller->GetViewTarget()!=&Room || !Room.HasSavedCourtyardInvitation()) return false;
    if (TActorIterator<ACoastEightCourtyard> It{World}; It) {It->Open(Room);return true;}
    // The open promenade along the map room's water-facing wall. +Y looks over the bay.
    if (auto* Yard=World->SpawnActor<ACoastEightCourtyard>(FVector(21830,-6500,28),FRotator(0,180,0)))
    {
        Yard->Open(Room);return true;
    }
    return false;
}
bool ACoastEightCourtyard::IsCurrent() const
{
    return Player.IsValid() && Player->GetViewTarget()==this;
}
void ACoastEightCourtyard::Open(ACoastMapRoom& Room)
{
    MapRoom=&Room;Player=GetWorld()->GetFirstPlayerController(); Slot=CoastSaveSlot(TEXT("LoreCoastEightCanopy01"));
    FCoastEightPuzzle Saved;
    if (UGameplayStatics::DoesSaveGameExist(Slot,0))
    {
        if (Restore(Slot,Saved)) {Puzzle=Saved;bWriteFailed=false;}
        else bReadOnly=true;
    }
    if (!Panel.IsValid())
    {
        Build();BuildCast();EnableInput(Player.Get());Controls();
    }
    for (int I=0;I<2;++I) Depth[I]=FCoastEightPuzzle::DepthCm[Puzzle.Stop[I]];
    Pose=-1;SetActorHiddenInGame(false);SetActorTickEnabled(true);
    Player->SetViewTarget(this);Draw(0.f);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bReview=FParse::Param(FCommandLine::Get(),TEXT("LoreCoastEightReview"));
    ReviewStep=0;ReviewTime=0.f;
#endif
}
bool ACoastEightCourtyard::HasSavedShade()
{
    const auto Name=CoastSaveSlot(TEXT("LoreCoastEightCanopy01"));
    FCoastEightPuzzle Saved;
    return UGameplayStatics::DoesSaveGameExist(Name,0) && Restore(Name,Saved) && Saved.HasKeepsake();
}
bool ACoastEightCourtyard::Restore(const FString& Name,FCoastEightPuzzle& Into)
{
    TArray<uint8> Bytes;FCoastEightPuzzle::FRecord Record{};
    if (!UGameplayStatics::LoadDataFromSlot(Bytes,Name,0) || Bytes.Num()!=int32(Record.size())) return false;
    FMemory::Memcpy(Record.data(),Bytes.GetData(),Record.size());
    return FCoastEightPuzzle::Decode(Record,Into);
}
void ACoastEightCourtyard::Write()
{
    if (bReadOnly) return;
    const auto Record=Puzzle.Encode();TArray<uint8> Bytes;
    Bytes.Append(Record.data(),Record.size());bWriteFailed=!UGameplayStatics::SaveDataToSlot(Bytes,Slot,0);
}
void ACoastEightCourtyard::Use(Action A)
{
    if (!IsCurrent() || !Puzzle.Use(A)) return;
    Write();Draw(0.f);
}
void ACoastEightCourtyard::Back()
{
    if (!IsCurrent() || !MapRoom.IsValid()) return;
    Player->SetViewTarget(MapRoom.Get());SetActorHiddenInGame(true);SetActorTickEnabled(false);
}
void ACoastEightCourtyard::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!IsCurrent()) return;
    Draw(Dt);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (bReview) Review(Dt);
#endif
}
void ACoastEightCourtyard::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();Super::EndPlay(Reason);
}
FText ACoastEightCourtyard::Hint() const
{
    if (bReadOnly || bWriteFailed) return LOCTEXT("Store","The rollers work for this visit. Your canopy could not be saved.");
    if (Puzzle.Locked) return LOCTEXT("Keep","Your shade is up. Rejoin Eight to leave it in the courtyard or start another practice.");
    if (!Puzzle.Split)
        return Puzzle.HasKeepsake() ? LOCTEXT("Return","Your shade is still here. Eight can open the rollers for another try.") :
            LOCTEXT("Meet","Sunlight has washed the paper ferry off its outdoor screen. Eight sees a roller on each side.");
    if (Puzzle.Crews!=3) return LOCTEXT("Pairs","Each Four can reach one handwheel. Give them opposite rollers.");
    if (Puzzle.Can(Action::Keep)) return LOCTEXT("Choice","The ferry reads on both halves and you can still see the harbor. Keep this shade or try another width.");
    if (Puzzle.Stop[0]==4 || Puzzle.Stop[1]==4) return LOCTEXT("Vista","The low hem crosses a harbor sight ring. Wind that edge back and look through again.");
    return LOCTEXT("Shade","Pull a wheel down to unroll, or up to wind it. Where does the sun leave the paper ferry?");
}
#undef LOCTEXT_NAMESPACE
