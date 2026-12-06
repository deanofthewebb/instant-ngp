#include "CoastRoleSession.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CoastCrewDock.h"
#include "CoastExplorerComponent.h"
#include "CoastGameMode.h"
#include "CoastNumberEncounter.h"
#include "Components/AudioComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/InputComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Commands/InputChord.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"

#define LOCTEXT_NAMESPACE "CoastSiblings"
using EChapter = FCoastRoleProgress::EChapter;

namespace
{
const TCHAR* StorySlot = TEXT("LoreCoastSiblings01");
const FVector BenchBoat(613, -1475, 46.3);
const FVector QuayBell(510, -225, 77);
FText SiblingName(ECoastSibling Role)
{
    return Role == ECoastSibling::Explorer ? LOCTEXT("Explorer", "Explorer") : LOCTEXT("Navigator", "Navigator");
}
}

ACoastRoleSession::ACoastRoleSession()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("StoryRoot")));
    Lens = CreateDefaultSubobject<UCameraComponent>(TEXT("OpeningCamera"));
    Lens->SetupAttachment(GetRootComponent());
    Lens->SetConstraintAspectRatio(false);
    Lens->bOverrideAspectRatioAxisConstraint = true;
    Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainYFOV);
    Companion = CreateDefaultSubobject<UCoastExplorerComponent>(TEXT("SiblingCompanion"));
    Companion->SetupAttachment(GetRootComponent());
    Boat = CreateDefaultSubobject<USceneComponent>(TEXT("FoldedBoat"));
    Boat->SetupAttachment(GetRootComponent());
    Boat->SetRelativeLocation(BenchBoat);
    Boat->SetRelativeRotation(FRotator(0, 72, 0));
    Hull = CreateDefaultSubobject<UDynamicMeshComponent>(TEXT("PaperHull"));
    Hull->SetupAttachment(Boat);
    for (int Side = 0; Side < 2; ++Side)
    {
        auto* Flap = CreateDefaultSubobject<UDynamicMeshComponent>(Side ? TEXT("SeawardFold") : TEXT("ShorewardFold"));
        Flap->SetupAttachment(Boat);
        Flaps.Add(Flap);
    }
    Recorder = CreateDefaultSubobject<UDynamicMeshComponent>(TEXT("SoundPostcard"));
    Recorder->SetupAttachment(GetRootComponent());
    Recorder->SetRelativeLocation(FVector(490, -255, 0));
    Bands = CreateDefaultSubobject<UDynamicMeshComponent>(TEXT("BrassSignalBands"));
    Bands->SetupAttachment(GetRootComponent());
    Bands->SetRelativeLocation(FVector(FCoastNumberPuzzle::SignalPostX,80,0));
    Bell = CreateDefaultSubobject<UAudioComponent>(TEXT("QuaysideBell"));
    Bell->SetupAttachment(GetRootComponent());
    Bell->SetRelativeLocation(QuayBell);
    Bell->bAutoActivate = false;
}

bool ACoastRoleSession::ShouldStart(const UWorld& World)
{
    const TCHAR* Cmd = FCommandLine::Get();
    return World.GetNetMode() != NM_DedicatedServer && !FParse::Param(Cmd, TEXT("LoreCoastReview")) &&
        !FParse::Param(Cmd, TEXT("LoreCoastCrewReview")) && !FParse::Param(Cmd, TEXT("LoreCoastRecord"));
}

void ACoastRoleSession::BeginPlay()
{
    Super::BeginPlay();
    BuildPaperBoat();
    LoadProgress();
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this, &ACoastRoleSession::Suspend);
    TActorIterator<ACoastCrewDock> Board(GetWorld());
    if (Board) Dock = *Board;
    TActorIterator<ACoastNumberEncounter> Lantern(GetWorld());
    if (Lantern) Signal = *Lantern;
}

FName ACoastRoleSession::RoleKey(ECoastSibling Sibling)
{
    return Sibling == ECoastSibling::Explorer ? FName(TEXT("Explorer")) : FName(TEXT("Sibling"));
}

void ACoastRoleSession::ApplyRoles()
{
    Player->SetExplorerRole(RoleKey(Story.Lead));
    const bool Loaded = Companion->LoadRole(RoleKey(Story.Partner()));
    Companion->SetVisibility(Loaded && HasMetSibling());
}

bool ACoastRoleSession::AtMission() const
{
    return Driver.IsValid() && Player.IsValid() && ((Driver->GetViewTarget() == Player.Get() &&
        Player->IsAtSignal()) || (Dock.IsValid() && Driver->GetViewTarget() == Dock.Get()));
}

bool ACoastRoleSession::EarnedFive() const { return Dock.IsValid() && Dock->HasFive(); }
bool ACoastRoleSession::DuringCut() const { return Player.IsValid() && Player->IsFerryAnswerPlaying(); }

bool ACoastRoleSession::CanOpenCrewAlbum() const
{
    return Driver.IsValid() && Player.IsValid() && !IsChoosing() && HandoffLeft <= 0.f &&
        !DuringCut() && (!Signal.IsValid() || !Signal->IsChangingShape());
}

void ACoastRoleSession::Choose(ECoastSibling Sibling)
{
    if (!Story.Choose(Sibling)) return;
    ShowChapter(false);
    SaveProgress();
}

void ACoastRoleSession::Advance()
{
    if (HandoffLeft > 0.f) { FinishHandover(); return; }
    if (Story.Discover())
    {
        if (Story.Lead == ECoastSibling::Navigator && Story.Step() <= 2) PlayHarbourSound(Story.Step() == 2);
        ShowChapter(false);
        SaveProgress();
    }
    else if (Story.Meet())
    {
        ShowChapter(true);
        SaveProgress();
    }
}

void ACoastRoleSession::ShowChapter(bool TravelToEntrance)
{
    if (!Driver.IsValid() || !Player.IsValid()) return;
    Boat->SetWorldLocationAndRotation(BenchBoat,FRotator(0,72,0));
    const bool Quay = Story.Lead == ECoastSibling::Navigator;
    if (HasMetSibling())
    {
        ApplyRoles();
        const auto& Place = Story.Places[Story.Index()];
        if (TravelToEntrance) Player->RestorePierPosition(FVector2D(Place.X, Place.Y));
        const auto& Other = Story.Places[1 - Story.Index()];
        Companion->SetWorldLocation(FVector(Other.X, Other.Y, 0));
        Driver->SetViewTarget(Place.AtDock && Dock.IsValid() && Dock->HasShoreCrew()
            ? static_cast<AActor*>(Dock.Get()) : static_cast<AActor*>(Player.Get()));
        return;
    }
    if (!IsChoosing())
    {
        ApplyRoles();
        Companion->SetVisibility(false);
    }
    FVector Eye(110,-2370,158), Aim(-60,-490,174);
    float Fov = 54.f;
    if (!IsChoosing() && Quay)
    {
        const FVector Chart = Recorder->GetComponentLocation()+FVector(0,0,73);
        Eye = Chart+FVector(-45,-55,44);
        Aim = Chart;
        Fov = 47.f;
        if (Story.Step()==1) { Eye=FVector(400,-402,138); Aim=FVector(526,-246,45); }
        if (Story.Step()==2) { Eye=FVector(436,-434,143); Aim=FVector(660,565,-20); }
        if (Story.Step()==3) { Eye=Chart+FVector(-39,-48,41); Aim=Chart-FVector(6,0,0); }
    }
    else if (!IsChoosing())
    {
        Eye = BenchBoat+FVector(-48,-44,34);
        Aim = BenchBoat+FVector(0,0,5);
        Fov = 42.f;
        if (Story.Step()==2)
        {
            Eye=FVector(-146,-864,123); Aim=FVector(102,-88,250); Fov=53.f;
            const FVector Direction=(Aim-Eye).GetSafeNormal();
            const FRotator BoatYaw(0, Direction.Rotation().Yaw-90., 0);
            const FVector Window(5,0,5);
            Boat->SetWorldLocationAndRotation(Eye+Direction*41.-BoatYaw.RotateVector(Window),BoatYaw);
        }
    }
    Lens->SetWorldLocationAndRotation(Eye,(Aim-Eye).Rotation());
    Lens->SetFieldOfView(Fov);
    Driver->SetViewTarget(this);
}

void ACoastRoleSession::Handover()
{
    if (HandoffLeft>0.f || DuringCut() || (Signal.IsValid() && Signal->IsChangingShape())) return;
    RememberPlace();
    if (!Story.HandOver(AtMission(), EarnedFive())) return;
    const bool First = !Story.Bridged;
    Story.Bridged = true;
    SaveProgress();
    if (First && Driver.IsValid())
    {
        const FVector Eye(-154,-255,150), Aim(FCoastNumberPuzzle::SignalPostX,80,163);
        Lens->SetWorldLocationAndRotation(Eye,(Aim-Eye).Rotation());
        Lens->SetFieldOfView(37.f);
        Driver->SetViewTarget(this);
        PlayHarbourSound(false);
        HandoffLeft = .42f;
        if (Driver->PlayerCameraManager)
            Driver->PlayerCameraManager->StartCameraFade(.3f,0.f,.12f,FLinearColor::Black);
    }
    else FinishHandover();
}

void ACoastRoleSession::FinishHandover()
{
    HandoffLeft = 0.f;
    ShowChapter(true);
    Response = FText::Format(LOCTEXT("TakingLead", "{0}: My turn. I'll take it from here."), SiblingName(Story.Lead));
    SpeechLeft = HasMetSibling() ? 4.f : 0.f;
}

void ACoastRoleSession::Ask()
{
    if (HandoffLeft>0.f || DuringCut() || !Story.Call()) return;
    SaveProgress();
    if (!HasMetSibling())
    {
        Response = Story.Lead == ECoastSibling::Explorer
            ? LOCTEXT("NavigatorAnswers", "Navigator: The one with three brass bands. I can see it from the quay!")
            : LOCTEXT("ExplorerAnswers", "Explorer: I see it! Look for the two little windows in my paper ferry.");
        SpeechLeft = 12.f;
        return;
    }
    Response = FText::Format(LOCTEXT("RadioHint", "{0}: {1}"), SiblingName(Story.Partner()), Hint());
    SpeechLeft = 8.f;
}

FText ACoastRoleSession::Hint() const
{
    if (Dock.IsValid() && Driver.IsValid() && Driver->GetViewTarget() == Dock.Get())
        return EarnedFive() ? LOCTEXT("FiveCrew", "Five has a place with us. Where shall we go next?")
            : Story.Partner() == ECoastSibling::Explorer ? LOCTEXT("FiveShapes", "See the five empty berths? Try the pair beside the trio.")
            : LOCTEXT("FiveCount", "Count who is waiting and who is aboard. They should always make five.");
    if (Dock.IsValid() && Dock->HasShoreCrew()) return LOCTEXT("FoundDock", "Look down the timber jetty. The five little berth lamps are waiting.");
    if (!AtMission()) return Story.Partner() == ECoastSibling::Navigator
        ? LOCTEXT("Wayfinder", "Follow the brass stripes through the hall. They run right up to the lantern.")
        : LOCTEXT("PaperWay", "Through the paper windows I can see three little friends below the lantern.");
    if (Signal.IsValid() && Signal->CanReach()) return LOCTEXT("ReachHint", "Three is tall enough. See the handle beside that raised hand?");
    if (Signal.IsValid() && Signal->CanPlace()) return LOCTEXT("PlaceHint", "Match this group to its dots, then give the other group a turn.");
    if (Signal.IsValid() && Signal->CanSplit() && !Signal->CanJoin()) return LOCTEXT("SplitHint", "Can we stand on both sets of marks at the same time?");
    return LOCTEXT("JoinHint", "Two small friends can join. What might happen if their third friend joins too?");
}

void ACoastRoleSession::LoadProgress()
{
    if (!UGameplayStatics::DoesSaveGameExist(StorySlot, 0)) return;
    TArray<uint8> Data;
    FCoastRoleProgress::FRecord Record{};
    if (UGameplayStatics::LoadDataFromSlot(Data, StorySlot, 0) && Data.Num() == int32(Record.size()))
    {
        FMemory::Memcpy(Record.data(), Data.GetData(), Record.size());
        if (FCoastRoleProgress::Decode(Record, Story)) { LastSaved = Record; return; }
    }
    bUnreadable = true;
    UE_LOG(LogTemp, Warning, TEXT("Lore Coast sibling progress is unreadable; preserving the saved file."));
}

void ACoastRoleSession::SaveProgress()
{
    if (bUnreadable) return;
    const auto Record = Story.Encode();
    TArray<uint8> Bytes;
    if (LastSaved == Record && !bSaveFailed) return;
    Bytes.Append(Record.data(), int32(Record.size()));
    bSaveFailed = !UGameplayStatics::SaveDataToSlot(Bytes, StorySlot, 0);
    if (!bSaveFailed) LastSaved = Record;
    if (bSaveFailed) UE_LOG(LogTemp, Warning, TEXT("Lore Coast sibling progress could not be saved."));
}

void ACoastRoleSession::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (!Driver.IsValid())
    {
        auto* PC = GetWorld()->GetFirstPlayerController();
        auto* Pawn = PC ? Cast<ACoastViewPawn>(PC->GetPawn()) : nullptr;
        if (!PC || !PC->IsLocalController() || !Pawn || !GetWorld()->GetGameViewport()) return;
        Driver = PC;
        Player = Pawn;
        bKnewFive = EarnedFive();
        PaperOpen = Story.Projects[0] > 0 ? 1.f : 0.f;
        EnableInput(PC);
        for (const auto Role : {ECoastSibling::Explorer, ECoastSibling::Navigator})
        {
            FInputKeyBinding Binding(FInputChord(Role == ECoastSibling::Explorer ? EKeys::One : EKeys::Two), IE_Pressed);
            Binding.KeyDelegate.GetDelegateForManualSet().BindUObject(this, &ACoastRoleSession::Choose, Role);
            Binding.bConsumeInput = false;
            InputComponent->KeyBindings.Add(MoveTemp(Binding));
        }
        InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ACoastRoleSession::Advance);
        InputComponent->BindKey(EKeys::H, IE_Pressed, this, &ACoastRoleSession::Ask);
        InputComponent->BindKey(EKeys::V, IE_Pressed, this, &ACoastRoleSession::Handover);
        InputComponent->BindKey(EKeys::C, IE_Pressed, this, &ACoastRoleSession::Stay);
        InputComponent->BindKey(EKeys::P, IE_Pressed, this, &ACoastRoleSession::Revisit);
        ShowChapter(HasMetSibling());
        AddControls();
    }
    if (HandoffLeft > 0.f)
    {
        HandoffLeft -= Seconds;
        if (HandoffLeft <= 0.f) FinishHandover();
        else return;
    }
    if (ChimeTime >= 0.f)
    {
        ChimeTime += Seconds;
        if (ChimeTime > 2.35f) { Bell->Stop(); ChimeTime = -1.f; }
    }
    if (Story.Projects[0] > 0)
        PaperOpen = FMath::Min(1.f, PaperOpen + Seconds * 1.5f);
    const float Fold = FMath::SmoothStep(0.f, 1.f, PaperOpen) * 60.f;
    for (int32 I = 0; I < Flaps.Num(); ++I)
        Flaps[I]->SetRelativeRotation(FRotator(0, 0, I == 0 ? -Fold : Fold));
    SpeechLeft = FMath::Max(0.f, SpeechLeft - Seconds);
    if (!HasMetSibling() || !Player.IsValid()) return;
    if (!bKnewFive && EarnedFive())
    {
        bKnewFive = true;
        Response = LOCTEXT("Unlocked", "Five is aboard! Either sibling can lead anywhere on the pier now.");
        SpeechLeft = 9.f;
    }
    const FVector Old = Companion->GetComponentLocation();
const FVector Pos = Player->GetActorLocation();
    const FVector Dest(FMath::Clamp(Pos.X + 115., -230., 230.), FMath::Clamp(Pos.Y + 145., -2520., -520.), 0);
    const FVector Next = FMath::VInterpConstantTo(Old, Dest, Seconds, 170.f);
    Companion->SetWorldLocation(Next);
    Companion->MoveBy(FVector2D(Next.X - Old.X, Next.Y - Old.Y));
    SincePositionSave += Seconds;
    if (SincePositionSave >= 3.f) { SincePositionSave = 0.f; Suspend(); }
}

void ACoastRoleSession::EndPlay(const EEndPlayReason::Type Reason)
{
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.RemoveAll(this);
    Suspend();
    if (Panel.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Panel.ToSharedRef());
    Panel.Reset();
    Super::EndPlay(Reason);
}

void ACoastRoleSession::Stay()
{
    if (!Story.Offered) return;
    Story.Offered = false;
    SpeechLeft = 0.f;
    SaveProgress();
}

void ACoastRoleSession::Revisit()
{
    if (DuringCut() || (Signal.IsValid() && Signal->IsChangingShape())) return;
    RememberPlace();
    if (!Story.RevisitProject()) return;
    ShowChapter(false);
    SaveProgress();
}

void ACoastRoleSession::RememberPlace()
{
    if (HandoffLeft > 0.f || !HasMetSibling() || !Player.IsValid() || !Driver.IsValid()) return;
    const FVector Feet = Player->GetActorLocation();
    const FVector Other = Companion->GetComponentLocation();
    const bool InDock = Dock.IsValid() && Driver->GetViewTarget() == Dock.Get();
    Story.Places[Story.Index()] = {FMath::RoundToInt(Feet.X), FMath::RoundToInt(Feet.Y), InDock};
    Story.Places[1 - Story.Index()] = {FMath::RoundToInt(Other.X), FMath::RoundToInt(Other.Y), InDock};
}

void ACoastRoleSession::Suspend()
{
    if (IsChoosing()) return;
    RememberPlace();
    SaveProgress();
}

#undef LOCTEXT_NAMESPACE
