#include "CoastRoleSession.h"
#include "CoastCrewFilm.h"
#include "CoastCabCaseReview.h"
#include "CoastLanternFilm.h"
#include "CoastCameraReview.h"
#include "CoastSaveSlot.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CoastCrewDock.h"
#include "CoastExplorerComponent.h"
#include "CoastGameMode.h"
#include "CoastNumberEncounter.h"
#include "CoastPlayRecording.h"
#include "Components/AudioComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Commands/InputChord.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"

#define LOCTEXT_NAMESPACE "CoastSiblings"
using EChapter = FCoastRoleProgress::EChapter;

namespace
{

const FVector BenchBoat(613, -1475, 46.3);
const FVector QuayBell(510, -225, 77);
constexpr double LanternBridgeSeconds = .30;

// The playable camera sits 238 cm landward of the lead and 64 cm to +X.
// Preserve the helper's current flank while there is room; near either edge
// take the inward flank instead of clamping both people onto the same mark.
FVector CompanionBerth(const FVector& Lead, const FVector& Other)
{
    constexpr double Spacing = 122.;
    double Side = Other.X > Lead.X ? 1. : -1.;
    if (Lead.X > 230. - Spacing) Side = -1.;
    if (Lead.X < -230. + Spacing) Side = 1.;
    return FVector(Lead.X + Side * Spacing, FMath::Clamp(Lead.Y + 38., -2520., -520.), 0);
}

FVector CompanionStep(const FVector& Lead, const FVector& Old, float Seconds)
{
    const FVector Berth = CompanionBerth(Lead, Old);
    // A shortcut can move the player the entire length of the hall in one tick.
    if (FVector::DistSquared2D(Lead, Old) > FMath::Square(390.)) return Berth;
    const double Side = FMath::Sign(Berth.X - Lead.X);
    FVector Target = Berth;
    // Cross on the harbor side of the lead, clear of both the feet and the
    // camera. The open apron extends beyond the last playable approach mark.
    if ((Old.X - Lead.X) * Side < 66.)
    {
        Target.Y = Lead.Y + 112.;
        if (Old.Y < Target.Y - 3.) Target.X = Old.X;
    }
    return FMath::VInterpConstantTo(Old, Target, Seconds, 170.f);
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
    Handset = CreateDefaultSubobject<UDynamicMeshComponent>(TEXT("PortableFieldRecorder"));
    Handset->SetupAttachment(Recorder);
    Handset->SetRelativeLocationAndRotation(FVector(16, -4, 72.55), FRotator(0, -14, 0));
    auto* DeskLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ReadingLamp"));
    DeskLight->SetupAttachment(Recorder);
    DeskLight->SetRelativeLocation(FVector(-12, 14, 101));
    DeskLight->IntensityUnits = ELightUnits::Lumens;
    DeskLight->SetIntensity(14.f);
    DeskLight->SetAttenuationRadius(90.f);
    DeskLight->SetSourceRadius(4.f);
    DeskLight->SetCastShadows(false);
    DeskLight->SetSpecularScale(.24f);
    DeskLight->SetLightColor(FLinearColor(FColor(255, 236, 205)));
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
    return World.GetNetMode() != NM_DedicatedServer && !LoreCoastCrewFilm::IsRequested() && !LoreCoastLanternFilm::IsRequested() && !LoreCoastCabCaseReview::IsRequested() &&
        !FParse::Param(Cmd, TEXT("LoreCoastReview")) &&
        !FParse::Param(Cmd, TEXT("LoreCoastCrewReview")) && !FParse::Param(Cmd, TEXT("LoreCoastRecord"));
}

void ACoastRoleSession::BeginPlay()
{
    Super::BeginPlay();
    LoadDisplayNames();
    BuildPaperBoat();
    StorySlot = CoastSaveSlot(TEXT("LoreCoastSiblings01"));
    LoadProgress();
    FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this, &ACoastRoleSession::Suspend);
    TActorIterator<ACoastCrewDock> Board(GetWorld());
    if (Board) Dock = *Board;
    TActorIterator<ACoastNumberEncounter> Lantern(GetWorld());
    if (Lantern) Signal = *Lantern;
    LoreCoastCameraReview::StartIfRequested(*this);
}

FName ACoastRoleSession::RoleKey(ECoastSibling Sibling)
{
    return Sibling == ECoastSibling::Explorer ? FName(TEXT("Explorer")) : FName(TEXT("Sibling"));
}

void ACoastRoleSession::LoadDisplayNames()
{
    if (!UCoastExplorerComponent::IsRequested()) return;
    const FString Folder = UCoastExplorerComponent::RoleDataDirectory();
    for (ECoastSibling Role : {ECoastSibling::Explorer, ECoastSibling::Navigator})
    {
        const FString Path = Folder / (RoleKey(Role).ToString() + TEXT(".display"));
        const int64 Bytes = IFileManager::Get().FileSize(*Path);
        if (Bytes <= 0 || Bytes > 256) continue;
        FString Value;
        if (!FFileHelper::LoadFileToString(Value, *Path)) continue;
        Value.TrimStartAndEndInline();
        if (Value.IsEmpty() || Value.Len() > 48) continue;
        bool Clean = true;
        for (TCHAR C : Value)
            if (FChar::IsControl(C)) { Clean = false; break; }
        if (Clean) DisplayNames[static_cast<int32>(Role)] = FText::AsCultureInvariant(Value);
    }
}

FText ACoastRoleSession::RoleDisplayName(ECoastSibling Sibling) const
{
    const FText& Display = DisplayNames[static_cast<int32>(Sibling)];
    if (!Display.IsEmpty()) return Display;
    return Sibling == ECoastSibling::Explorer ? LOCTEXT("Explorer", "Explorer") : LOCTEXT("Navigator", "Navigator");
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
bool ACoastRoleSession::DuringCut() const
{
    const auto* View = Driver.IsValid() ? Driver->GetViewTarget() : nullptr;
    return (Player.IsValid() && Player->IsFerryAnswerPlaying()) || (View && View->ActorHasTag(TEXT("CoastExcursion")));
}

bool ACoastRoleSession::CanOpenCrewAlbum() const
{
    return Driver.IsValid() && Player.IsValid() && !IsChoosing() && !InPortrait() && HandoffLeft <= 0.f &&
        !DuringCut() && (!Signal.IsValid() || !Signal->IsChangingShape()) &&
        (!Dock.IsValid() || !Dock->IsQuayChanging());
}

void ACoastRoleSession::Choose(ECoastSibling Sibling)
{
    if (InPortrait() || !Story.Choose(Sibling)) return;
    const double ReturnBy = FPlatformTime::Seconds() + RadioInsertSeconds;
    ShowChapter(false);
    SaveProgress();
    BeginPortrait(Sibling, false, ReturnBy);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    if (FParse::Param(FCommandLine::Get(),TEXT("LoreCoastStoryRecord")))
    {
        const auto* Lead = Player.IsValid() ? Player->FindComponentByClass<UCoastExplorerComponent>() : nullptr;
        LoreCoastPlayRecording::OnManualStoryChoice(*GetWorld(), Lead && Lead->HasRole() && Companion->HasRole());
    }
#endif
}

void ACoastRoleSession::Advance()
{
    if (InPortrait()) { FinishPortrait(); return; }
    if (HandoffLeft > 0.f) { FinishHandover(true); return; }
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
        const FVector Lead = Player->GetActorLocation();
        const FVector Saved(Other.X, Other.Y, 0);
        // Restore the helper beside the incoming playable sibling before the
        // first presented frame, including older saves with coincident feet.
        Companion->SetWorldLocation(CompanionBerth(Lead, Saved));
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
        // Stand on the pier, lean over the lectern and look across the microphones to the chart.
        Eye = Chart+FVector(6,-59,39);
        Aim = Chart+FVector(2,0,1);
        Fov = 54.f;
        if (Story.Step()==1) { Eye=FVector(400,-402,138); Aim=FVector(526,-246,45); }
        if (Story.Step()==2) { Eye=FVector(436,-434,143); Aim=FVector(660,565,-20); }
        if (Story.Step()==3) { Eye=Chart+FVector(-9,-56,40); Aim=Chart-FVector(2,0,0); }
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
    if (InPortrait() || HandoffLeft>0.f || DuringCut() || (Signal.IsValid() && Signal->IsChangingShape())) return;
    if (Dock.IsValid() && Dock->IsQuayChanging() && Story.CanHandOver(AtMission(),EarnedFive()))
    {
        bHandoverAfterQuay=true;
        return;
    }
    HandoffStarted = FPlatformTime::Seconds();
    RememberPlace();
    if (!Story.HandOver(AtMission(), EarnedFive())) return;
    if (Dock.IsValid()) Dock->SuspendQuay();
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
        HandoffLeft = LanternBridgeSeconds;
        if (Driver->PlayerCameraManager)
            Driver->PlayerCameraManager->StartCameraFade(.3f,0.f,.12f,FLinearColor::Black);
    }
    else FinishHandover();
}

void ACoastRoleSession::FinishHandover(bool SkipPortrait)
{
    HandoffLeft = 0.f;
    ShowChapter(true);
    Response = FText::Format(LOCTEXT("TakingLead", "{0}: My turn. I'll take it from here."), RoleDisplayName(Story.Lead));
    SpeechLeft = HasMetSibling() ? 4.f : 0.f;
    if (!SkipPortrait) BeginPortrait(Story.Lead, false, HandoffStarted + RadioInsertSeconds);
}

void ACoastRoleSession::Ask()
{
    if (InPortrait() || HandoffLeft>0.f || DuringCut() || !Story.Call()) return;
    const double ReturnBy = FPlatformTime::Seconds() + RadioInsertSeconds;
    SaveProgress();
    if (!HasMetSibling())
    {
        Response = FText::Format(Story.Lead == ECoastSibling::Explorer
            ? LOCTEXT("NavigatorAnswersNamed", "{0}: The one with three brass bands. I can see it from the quay!")
            : LOCTEXT("ExplorerAnswersNamed", "{0}: I see it! Look for the two little windows in my paper ferry."),
            RoleDisplayName(Story.Partner()));
        SpeechLeft = 12.f;
    }
    else
    {
        Response = FText::Format(LOCTEXT("RadioHint", "{0}: {1}"), RoleDisplayName(Story.Partner()), Hint());
        SpeechLeft = 8.f;
    }
    BeginPortrait(Story.Partner(), false, ReturnBy);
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
        BindPortraitReview();
        ShowChapter(HasMetSibling());
        AddControls();
    }
    if (bHandoverAfterQuay && (!Dock.IsValid() || !Dock->IsQuayChanging()))
    {
        bHandoverAfterQuay=false;
        Handover();
    }
    if (HandoffLeft > 0.f)
    {
        HandoffLeft = FMath::Max(0., HandoffStarted + LanternBridgeSeconds - FPlatformTime::Seconds());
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
    if (InPortrait())
    {
        UpdatePortrait();
        if (InPortrait()) return;
    }
    SpeechLeft = FMath::Max(0.f, SpeechLeft - Seconds);
    if (!HasMetSibling() || !Player.IsValid()) return;
    if (!bKnewFive && EarnedFive())
    {
        bKnewFive = true;
        Response = LOCTEXT("Unlocked", "Five is aboard! Either sibling can lead anywhere on the pier now.");
        SpeechLeft = 9.f;
    }
    const FVector Old = Companion->GetComponentLocation();
    const FVector Next = CompanionStep(Player->GetActorLocation(), Old, Seconds);
    Companion->SetWorldLocation(Next);
    const FVector2D Step(Next.X - Old.X, Next.Y - Old.Y);
    if (Step.SizeSquared() <= FMath::Square(170. * Seconds + .01)) Companion->MoveBy(Step);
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
    if (InPortrait() || DuringCut() || !Story.Offered) return;
    Story.Offered = false;
    SpeechLeft = 0.f;
    SaveProgress();
}

void ACoastRoleSession::Revisit()
{
    if (InPortrait() || DuringCut() || (Signal.IsValid() && Signal->IsChangingShape())) return;
    RememberPlace();
    if (!Story.RevisitProject()) return;
    ShowChapter(false);
    SaveProgress();
}

void ACoastRoleSession::RememberPlace()
{
    if (InPortrait() || HandoffLeft > 0.f || !HasMetSibling() || !Player.IsValid() || !Driver.IsValid()) return;
    if (const AActor* View = Driver->GetViewTarget(); View && View->ActorHasTag(TEXT("CoastExcursion"))) return;
    const FVector Feet = Player->GetActorLocation();
    const FVector Other = Companion->GetComponentLocation();
    const bool InDock = Dock.IsValid() && Driver->GetViewTarget() == Dock.Get();
    Story.Places[Story.Index()] = {FMath::RoundToInt(Feet.X), FMath::RoundToInt(Feet.Y), InDock};
    Story.Places[1 - Story.Index()] = {FMath::RoundToInt(Other.X), FMath::Clamp(FMath::RoundToInt(Other.Y), -2520, -520), InDock};
}

void ACoastRoleSession::Suspend()
{
    if (IsChoosing()) return;
    RememberPlace();
    SaveProgress();
}

#undef LOCTEXT_NAMESPACE
