#include "CoastPlayerController.h"
#include "CoastMapRoom.h"
#include "CoastEightCourtyard.h"
#include "CoastNineBench.h"
#include "CoastTenWindows.h"
#include "CoastTwelveCrane.h"
#include "CoastFifteenHarbor.h"
#include "CoastEighteenLock.h"
#include "CoastTwentyGarden.h"
#include "CoastTwentyOneOverlook.h"
#include "CoastChapters.h"

#include "CoastNumberEncounter.h"
#include "CoastCrewDock.h"
#include "CoastGameMode.h"
#include "CoastPlayRecording.h"
#include "CoastRoleSession.h"
#include "SCoastCrewAlbum.h"
#include "Components/InputComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CoreDelegates.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "CoastPier"

void ACoastPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (IsLocalController())
    {
        bShowMouseCursor = true;
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        SetInputMode(Mode);
        FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this, &ACoastPlayerController::CancelCameraTouch);
        AddPierControls();
        AddCrewAlbumEntrance();
    }
}

void ACoastPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindTouch(IE_Pressed, this, &ACoastPlayerController::TouchStarted);
    InputComponent->BindTouch(IE_Repeat, this, &ACoastPlayerController::TouchMoved);
    InputComponent->BindTouch(IE_Released, this, &ACoastPlayerController::TouchEnded);
    InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ACoastPlayerController::SkipAnswer);
    InputComponent->BindKey(EKeys::Home, IE_Pressed, this, &ACoastPlayerController::ReturnToSignal);
    InputComponent->BindKey(EKeys::J, IE_Pressed, this, &ACoastPlayerController::Join);
    InputComponent->BindKey(EKeys::K, IE_Pressed, this, &ACoastPlayerController::Split);
    InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ACoastPlayerController::UseSignal);
    InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &ACoastPlayerController::SwitchGroup);
    InputComponent->BindKey(EKeys::I, IE_Pressed, this, &ACoastPlayerController::OpenCrewAlbum);
}

void ACoastPlayerController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (!HasPierView()) { CancelCameraTouch(); return; }
    if (CameraFinger.IsSet())
    {
        float X, Y;
        bool bDown;
        GetInputTouchState(CameraFinger.GetValue(), X, Y, bDown);
        if (!bDown)
        {
            CancelCameraTouch();
        }
    }
    if (auto* View = Cast<ACoastViewPawn>(GetPawn()))
    {
        const FVector2D Keys(IsInputKeyDown(EKeys::D) - IsInputKeyDown(EKeys::A),
                             IsInputKeyDown(EKeys::W) - IsInputKeyDown(EKeys::S));
        FVector2D Input = Keys.GetSafeNormal() + HeldTravel;
        if (!Input.IsNearlyZero())
        {
            if (Input.SizeSquared() > 1.0)
            {
                Input.Normalize();
            }
            Input *= 145.0f * DeltaSeconds;
            View->Travel(Input.X, Input.Y);
        }
    }
}

void ACoastPlayerController::TouchStarted(ETouchIndex::Type Finger, FVector Location)
{
    if (!HasPierView()) return;
    if (!CameraFinger.IsSet())
    {
        CameraFinger = Finger;
        TouchAnchor = FVector2D(Location.X, Location.Y);
        PreviousTouch = TouchAnchor;
        HeldTravel = FVector2D::ZeroVector;
    }
}

void ACoastPlayerController::TouchMoved(ETouchIndex::Type Finger, FVector Location)
{
    if (!HasPierView() || !CameraFinger.IsSet() || CameraFinger.GetValue() != Finger)
    {
        return;
    }
    const FVector2D Current(Location.X, Location.Y);
    const FVector2D Drag = Current - PreviousTouch;
    PreviousTouch = Current;
    int32 Width, Height;
    GetViewportSize(Width, Height);
    if (auto* View = Cast<ACoastViewPawn>(GetPawn()); View && Height > 0)
    {
        const float CmPerPixel = 245.0f / Height;
        View->Travel(Drag.X * CmPerPixel, -Drag.Y * CmPerPixel);

        // Small swipes position the camera precisely. A longer drag keeps walking
        // while held, so the approach can be crossed without repeated swipes.
        const FVector2D Offset = (Current - TouchAnchor) / static_cast<double>(Height);
        const double Walk = FMath::Clamp((Offset.Size() - 0.04) / 0.10, 0.0, 1.0);
        HeldTravel = FVector2D(Offset.X, -Offset.Y).GetSafeNormal() * Walk;
    }
}

void ACoastPlayerController::TouchEnded(ETouchIndex::Type Finger, FVector Location)
{
    if (CameraFinger.IsSet() && CameraFinger.GetValue() == Finger)
    {
        CancelCameraTouch();
    }
}

void ACoastPlayerController::CancelCameraTouch()
{
    CameraFinger.Reset();
    HeldTravel = FVector2D::ZeroVector;
}

void ACoastPlayerController::FlushPressedKeys()
{
    Super::FlushPressedKeys();
    CancelCameraTouch();
}

void ACoastPlayerController::ReturnToSignal()
{
    if (!HasPierView()) return;
    CancelCameraTouch();
    if (auto* View = Cast<ACoastViewPawn>(GetPawn()))
    {
        View->ReturnToSignal();
    }
}

ACoastNumberEncounter* ACoastPlayerController::FindNearbyEncounter()
{
    const auto* View = Cast<ACoastViewPawn>(GetPawn());
    if (!HasPierView() || !View || !View->IsAtSignal())
    {
        return nullptr;
    }
    if (!Encounter.IsValid())
    {
        TActorIterator<ACoastNumberEncounter> FirstSignal(GetWorld());
        if (FirstSignal)
        {
            Encounter = *FirstSignal;
        }
    }
    return Encounter.Get();
}

void ACoastPlayerController::Join()
{
    SkipAnswer();
    if (ACoastNumberEncounter* Target = FindNearbyEncounter(); Target && Target->CanJoin())
    {
        LoreCoastPlayRecording::OnManualJoin(*GetWorld());
        Target->Join();
    }
}

void ACoastPlayerController::Split()
{
    SkipAnswer();
    if (ACoastNumberEncounter* Target = FindNearbyEncounter())
    {
        Target->Split();
    }
}

void ACoastPlayerController::UseSignal()
{
    SkipAnswer();
    if (ACoastNumberEncounter* Target = FindNearbyEncounter())
    {
        if (Target->CanReach())
        {
            Target->Reach();
        }
        else if (Target->CanPlace())
        {
            Target->Place();
        }
    }
}

void ACoastPlayerController::SwitchGroup()
{
    SkipAnswer();
    if (ACoastNumberEncounter* Target = FindNearbyEncounter())
    {
        if (Target->CanChooseSide()) Target->ChooseOtherSide();
        else Target->SwitchGroup();
    }
}

bool ACoastPlayerController::HasPierView() const
{
    // A second dock camera owns its own lens, input and controls while active.
    return !CrewAlbum.IsValid() && GetPawn() && GetViewTarget() == GetPawn();
}

bool ACoastPlayerController::IsCutVisible() const
{
    const auto* Pawn = Cast<ACoastViewPawn>(GetPawn());
    return Pawn && Pawn->FerryAnswer().Shot() != FCoastFerryAnswer::EShot::Play;
}

void ACoastPlayerController::SkipAnswer()
{
    if (!HasPierView()) return;
    if (auto* View = Cast<ACoastViewPawn>(GetPawn())) View->SkipFerryAnswer();
}

void ACoastPlayerController::AddPierControls()
{
    UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport)
    {
        return;
    }

    auto ActionButton = [this](FText Label, const FLinearColor& Color,
        bool (ACoastNumberEncounter::*CanAct)() const,
        void (ACoastPlayerController::*Act)())
    {
        return SNew(SBox)
            .MinDesiredWidth(88.0f)
            .MinDesiredHeight(52.0f)
            .Padding(FMargin(3.0f, 6.0f, 3.0f, 0.0f))
            .Visibility_Lambda([this, CanAct]
            {
                ACoastNumberEncounter* Target = FindNearbyEncounter();
                return Target && (Target->*CanAct)() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
            })
            [
                SNew(SButton)
                .IsFocusable(false)
                .HAlign(HAlign_Center)
                .VAlign(VAlign_Center)
                .ButtonColorAndOpacity(Color)
                .OnClicked_Lambda([this, Act]
                {
                    (this->*Act)();
                    return FReply::Handled();
                })
                [
                    SNew(STextBlock)
                    .ColorAndOpacity(FLinearColor::White)
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold", 17))
                    .Text(Label)
                ]
            ];
    };
    const FLinearColor Coral(0.92f, 0.38f, 0.26f);
    const FLinearColor SeaGlass(0.36f, 0.72f, 0.69f);
    const FLinearColor Sand(0.98f, 0.76f, 0.38f);

    PierControls = SNew(SSafeZone)
        .Visibility_Lambda([this] {
            return HasPierView() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
        })
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Bottom)
        .Padding(12.0f)
        [
            SNew(SBorder)
            .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor(FLinearColor(0.015f, 0.05f, 0.065f, 0.95f))
            .Padding(FMargin(22, 12))
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [
                        SNew(STextBlock)
                        .ColorAndOpacity(FLinearColor(1.0f, 0.95f, 0.82f))
                        .Font(FCoreStyle::GetDefaultFontStyle("Regular", 17))
                        .Visibility_Lambda([this] { return IsCutVisible() ? EVisibility::Collapsed : EVisibility::Visible; })
                        .WrapTextAt(365.0f)
                        .Text_Lambda([this]
                        {
                            ACoastNumberEncounter* Target = FindNearbyEncounter();
                            if (Target)
                            {
                                return Target->GetObjective();
                            }
#if PLATFORM_IOS
                            return LOCTEXT("ApproachTouch", "Drag up and hold to follow the canopy to the shore lantern.");
#else
                            return LOCTEXT("ApproachKeys", "Use WASD to follow the canopy to the shore lantern.");
#endif
                        })
                    ]
                    + SHorizontalBox::Slot().AutoWidth().Padding(10, 0, 0, 0)
                    [
                        SNew(SBox).MinDesiredHeight(44.0f)
                        [
                            SNew(SButton)
                            .IsFocusable(false)
                            .ContentPadding(FMargin(10, 0))
                            .HAlign(HAlign_Center)
                            .VAlign(VAlign_Center)
                            .Text_Lambda([this]
                            {
                                if (IsCutVisible()) return LOCTEXT("SkipFerry", "Skip");
                                return FindNearbyEncounter() ? LOCTEXT("Recenter", "Reset view") :
                                    LOCTEXT("ViewSignal", "View signal");
                            })
                            .OnClicked_Lambda([this]
                            {
                                if (IsCutVisible()) SkipAnswer();
                                else ReturnToSignal();
                                return FReply::Handled();
                            })
                        ]
                    ]
                ]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [
                    // Keep the action row in place while a transformation temporarily locks inputs.
                    SNew(SBox).MinDesiredHeight(52.0f)
                    .Visibility_Lambda([this]
                    {
                        return !IsCutVisible() && FindNearbyEncounter()
                            ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
                    })
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth()
                        [ActionButton(LOCTEXT("Join", "Join"), Coral,
                            &ACoastNumberEncounter::CanJoin, &ACoastPlayerController::Join)]
                        + SHorizontalBox::Slot().AutoWidth()
                        [ActionButton(LOCTEXT("Split", "Split"), SeaGlass,
                            &ACoastNumberEncounter::CanSplit, &ACoastPlayerController::Split)]
                        + SHorizontalBox::Slot().AutoWidth()
                        [ActionButton(LOCTEXT("Switch", "Switch"), SeaGlass,
                            &ACoastNumberEncounter::CanSwitchGroup, &ACoastPlayerController::SwitchGroup)]
                        + SHorizontalBox::Slot().AutoWidth()
                        [ActionButton(LOCTEXT("OtherSide", "Other side"), SeaGlass,
                            &ACoastNumberEncounter::CanChooseSide, &ACoastPlayerController::SwitchGroup)]
                        + SHorizontalBox::Slot().AutoWidth()
                        [ActionButton(LOCTEXT("Reach", "Reach"), Sand,
                            &ACoastNumberEncounter::CanReach, &ACoastPlayerController::UseSignal)]
                        + SHorizontalBox::Slot().AutoWidth()
                        [ActionButton(LOCTEXT("Place", "Place"), Sand,
                            &ACoastNumberEncounter::CanPlace, &ACoastPlayerController::UseSignal)]
                    ]
                ]
            ]
        ];
    Viewport->AddViewportWidgetContent(PierControls.ToSharedRef());
}

bool ACoastPlayerController::CanOpenCrewAlbum()
{
    if (!IsLocalController() || CrewAlbum.IsValid() || !GetWorld() ||
        !ACoastRoleSession::ShouldStart(*GetWorld())) return false;

    if (!AlbumRole.IsValid())
    {
        TActorIterator<ACoastRoleSession> FirstRole(GetWorld());
        if (FirstRole) AlbumRole = *FirstRole;
    }
    if (!AlbumDock.IsValid())
    {
        TActorIterator<ACoastCrewDock> FirstDock(GetWorld());
        if (FirstDock) AlbumDock = *FirstDock;
    }
    // The role session knows the opening selector, handoff and ferry cut. The
    // dock and its paper case own the player's earned crew.
    return AlbumRole.IsValid() && AlbumRole->CanOpenCrewAlbum() && AlbumDock.IsValid();
}

void ACoastPlayerController::AddCrewAlbumEntrance()
{
    UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
    // Automated reviews retain their existing framing and action order.
    if (!Viewport || !ACoastRoleSession::ShouldStart(*GetWorld())) return;
    AlbumEntrance = SNew(SSafeZone)
        .Visibility_Lambda([this]
        {
            return CanOpenCrewAlbum() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
        })
        .HAlign(HAlign_Right)
        .VAlign(VAlign_Bottom)
        .Padding(18.f)
        [
            SNew(SBox).MinDesiredWidth(104.f).MinDesiredHeight(52.f)
            [
                SNew(SButton)
                .IsFocusable(false)
                .HAlign(HAlign_Center)
                .VAlign(VAlign_Center)
                .ContentPadding(FMargin(12.f, 8.f))
                .ButtonColorAndOpacity(FLinearColor(.05f, .18f, .21f, .96f))
                .OnClicked_Lambda([this]
                {
                    OpenCrewAlbum();
                    return FReply::Handled();
                })
                [
                    SNew(STextBlock)
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
                    .ColorAndOpacity(FLinearColor(1.f, .95f, .82f))
#if PLATFORM_IOS
                    .Text(LOCTEXT("AlbumTouch", "Crew album"))
#else
                    .Text(LOCTEXT("AlbumKeys", "Crew album [I]"))
#endif
                ]
            ]
        ];
    Viewport->AddViewportWidgetContent(AlbumEntrance.ToSharedRef(), 10);
}

void ACoastPlayerController::OpenCrewAlbum()
{
    if (!CanOpenCrewAlbum() || !FSlateApplication::IsInitialized()) return;
    UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport) return;

    bAlbumOwnsPause = !UGameplayStatics::IsGamePaused(GetWorld());
    if (bAlbumOwnsPause && !SetPause(true))
    {
        bAlbumOwnsPause = false;
        return;
    }
    PreviousAlbumFocus = FSlateApplication::Get().GetKeyboardFocusedWidget();
    bAlbumPreviousCursor = bShowMouseCursor;
    FlushPressedKeys();
    FSlateApplication::Get().ReleaseAllPointerCapture();
    SetIgnoreMoveInput(true);
    SetIgnoreLookInput(true);
    bAlbumInputSuppressed = true;

    bool AtSevenTheatre=false, HasSeven=false;
    ACoastMapRoom::SevenAlbumState(GetWorld(),AtSevenTheatre,HasSeven);
    CrewAlbum = SNew(SCoastCrewAlbum)
        .HasShoreCrew(AlbumDock->HasShoreCrew())
        .HasFive(AlbumDock->HasFive())
        .HasSix(AlbumDock->HasSix())
        .AtSevenTheatre(AtSevenTheatre)
        .HasSeven(HasSeven)
        .HasEight(HasSeven && ACoastEightCourtyard::HasSavedShade())
        .HasNine(HasSeven && ACoastNineBench::HasSavedPhrase())
        .HasTen(HasSeven && ACoastNineBench::HasSavedPhrase() && ACoastTenWindows::HasSavedDuet())
        .HasTwelve(HasSeven && ACoastNineBench::HasSavedPhrase() && ACoastTenWindows::HasSavedDuet() && ACoastTwelveCrane::HasSavedCrates())
        .HasFifteen(HasSeven && ACoastNineBench::HasSavedPhrase() && ACoastTenWindows::HasSavedDuet() && ACoastTwelveCrane::HasSavedCrates() &&
            ACoastFifteenHarbor::HasSavedExhibit())
        .HasEighteen(HasSeven && ACoastNineBench::HasSavedPhrase() && ACoastTenWindows::HasSavedDuet() && ACoastTwelveCrane::HasSavedCrates() &&
            ACoastFifteenHarbor::HasSavedExhibit() && ACoastEighteenLock::HasSavedBridge())
        .HasTwenty(HasSeven && ACoastNineBench::HasSavedPhrase() && ACoastTenWindows::HasSavedDuet() && ACoastTwelveCrane::HasSavedCrates() &&
            ACoastFifteenHarbor::HasSavedExhibit() && ACoastEighteenLock::HasSavedBridge() && ACoastTwentyGarden::HasSavedTrail())
        .HasTwentyOne(HasSeven && ACoastNineBench::HasSavedPhrase() && ACoastTenWindows::HasSavedDuet() && ACoastTwelveCrane::HasSavedCrates() &&
            ACoastFifteenHarbor::HasSavedExhibit() && ACoastEighteenLock::HasSavedBridge() && ACoastTwentyGarden::HasSavedTrail() &&
            ACoastTwentyOneOverlook::HasSavedSurvey())
        .LaterKept(CoastChapters::LaterKept())
        .OnClosed(FSimpleDelegate::CreateUObject(this, &ACoastPlayerController::CloseCrewAlbum));
    Viewport->AddViewportWidgetContent(CrewAlbum.ToSharedRef(), 100);
    bShowMouseCursor = true;
    FInputModeUIOnly Mode;
    Mode.SetWidgetToFocus(CrewAlbum.ToSharedRef());
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    SetInputMode(Mode);
    FSlateApplication::Get().SetKeyboardFocus(CrewAlbum.ToSharedRef(), EFocusCause::SetDirectly);
}

void ACoastPlayerController::CloseCrewAlbum()
{
    DismissCrewAlbum(true);
}

void ACoastPlayerController::DismissCrewAlbum(bool RestoreInput)
{
    if (!CrewAlbum.IsValid()) return;
    if (GetWorld() && GetWorld()->GetGameViewport())
    {
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(CrewAlbum.ToSharedRef());
    }
    CrewAlbum.Reset();
    if (FSlateApplication::IsInitialized()) FSlateApplication::Get().ReleaseAllPointerCapture();
    FlushPressedKeys();
    if (bAlbumInputSuppressed)
    {
        // Balance only this modal's suppression; never reset another owner's.
        SetIgnoreMoveInput(false);
        SetIgnoreLookInput(false);
        bAlbumInputSuppressed = false;
    }
    bShowMouseCursor = bAlbumPreviousCursor;
    if (RestoreInput)
    {
        // Normal play has one input mode, installed by BeginPlay above.
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        SetInputMode(Mode);
        if (FSlateApplication::IsInitialized())
        {
            if (TSharedPtr<SWidget> PriorFocus = PreviousAlbumFocus.Pin())
                FSlateApplication::Get().SetKeyboardFocus(PriorFocus, EFocusCause::SetDirectly);
            else
                FSlateApplication::Get().SetAllUserFocusToGameViewport(EFocusCause::SetDirectly);
        }
    }
    PreviousAlbumFocus.Reset();
    if (bAlbumOwnsPause && GetWorld()) SetPause(false);
    bAlbumOwnsPause = false;
}

void ACoastPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
    DismissCrewAlbum(false);
    if (AlbumEntrance.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
    {
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(AlbumEntrance.ToSharedRef());
    }
    AlbumEntrance.Reset();
    if (PierControls.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
    {
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(PierControls.ToSharedRef());
    }
    PierControls.Reset();
    Super::EndPlay(Reason);
}

#undef LOCTEXT_NAMESPACE
