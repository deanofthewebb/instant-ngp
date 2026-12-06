#include "CoastPlayerController.h"

#include "CoastNumberEncounter.h"
#include "CoastGameMode.h"
#include "Components/InputComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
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
        AddPierControls();
    }
}

void ACoastPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindTouch(IE_Pressed, this, &ACoastPlayerController::TouchStarted);
    InputComponent->BindTouch(IE_Repeat, this, &ACoastPlayerController::TouchMoved);
    InputComponent->BindTouch(IE_Released, this, &ACoastPlayerController::TouchEnded);
    InputComponent->BindKey(EKeys::Home, IE_Pressed, this, &ACoastPlayerController::ReturnToSignal);
    InputComponent->BindKey(EKeys::J, IE_Pressed, this, &ACoastPlayerController::Join);
    InputComponent->BindKey(EKeys::K, IE_Pressed, this, &ACoastPlayerController::Split);
}

void ACoastPlayerController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (auto* View = Cast<ACoastViewPawn>(GetPawn()))
    {
        FVector2D Input(IsInputKeyDown(EKeys::D) - IsInputKeyDown(EKeys::A),
                        IsInputKeyDown(EKeys::W) - IsInputKeyDown(EKeys::S));
        if (!Input.IsNearlyZero())
        {
            Input = Input.GetSafeNormal() * (145.0f * DeltaSeconds);
            View->Travel(Input.X, Input.Y);
        }
    }
}

void ACoastPlayerController::TouchStarted(ETouchIndex::Type Finger, FVector Location)
{
    if (!CameraFinger.IsSet())
    {
        CameraFinger = Finger;
        PreviousTouch = FVector2D(Location.X, Location.Y);
    }
}

void ACoastPlayerController::TouchMoved(ETouchIndex::Type Finger, FVector Location)
{
    if (!CameraFinger.IsSet() || CameraFinger.GetValue() != Finger)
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
    }
}

void ACoastPlayerController::TouchEnded(ETouchIndex::Type Finger, FVector Location)
{
    if (CameraFinger.IsSet() && CameraFinger.GetValue() == Finger)
    {
        CameraFinger.Reset();
    }
}

void ACoastPlayerController::ReturnToSignal()
{
    if (auto* View = Cast<ACoastViewPawn>(GetPawn()))
    {
        View->ReturnToSignal();
    }
}

ACoastNumberEncounter* ACoastPlayerController::FindEncounter()
{
    if (!Encounter.IsValid())
    {
        for (TActorIterator<ACoastNumberEncounter> It(GetWorld()); It; ++It)
        {
            Encounter = *It;
            break;
        }
    }
    return Encounter.Get();
}

void ACoastPlayerController::Join()
{
    if (ACoastNumberEncounter* Target = FindEncounter())
    {
        Target->Join();
    }
}

void ACoastPlayerController::Split()
{
    if (ACoastNumberEncounter* Target = FindEncounter())
    {
        Target->Split();
    }
}

void ACoastPlayerController::AddPierControls()
{
    UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
    if (!Viewport)
    {
        return;
    }

    auto ActionButton = [this](bool bJoin)
    {
        return SNew(SBox)
            .MinDesiredWidth(104.0f)
            .MinDesiredHeight(52.0f)
            [
                SNew(SButton)
                .IsFocusable(false)
                .HAlign(HAlign_Center)
                .VAlign(VAlign_Center)
                .ButtonColorAndOpacity(bJoin ? FLinearColor(0.92f, 0.31f, 0.20f) : FLinearColor(0.29f, 0.68f, 0.65f))
                .IsEnabled_Lambda([this, bJoin]
                {
                    ACoastNumberEncounter* Target = FindEncounter();
                    return Target && (bJoin ? Target->CanJoin() : Target->CanSplit());
                })
                .OnClicked_Lambda([this, bJoin]
                {
                    if (bJoin) { Join(); }
                    else { Split(); }
                    return FReply::Handled();
                })
                [
                    SNew(STextBlock)
                    .ColorAndOpacity(FLinearColor(0.01f, 0.025f, 0.035f))
                    .Font(FCoreStyle::GetDefaultFontStyle("Bold", 17))
                    .Text(bJoin ? LOCTEXT("Join", "Join") : LOCTEXT("Split", "Split"))
                ]
            ];
    };

    PierControls = SNew(SSafeZone)
        .Visibility(EVisibility::SelfHitTestInvisible)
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
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 8)
                [
                    SNew(STextBlock)
                    .ColorAndOpacity(FLinearColor(1.0f, 0.95f, 0.82f))
                    .Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
                    .Text_Lambda([this]
                    {
                        ACoastNumberEncounter* Target = FindEncounter();
                        return Target ? Target->GetObjective() : FText::GetEmpty();
                    })
                ]
                + SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)[ActionButton(true)]
                    + SHorizontalBox::Slot().AutoWidth().Padding(6, 0, 0, 0)[ActionButton(false)]
                    + SHorizontalBox::Slot().AutoWidth().Padding(12, 0, 0, 0)
                    [
                        SNew(SButton)
                        .IsFocusable(false)
                        .ContentPadding(FMargin(12, 0))
                        .HAlign(HAlign_Center)
                        .VAlign(VAlign_Center)
                        .Text(LOCTEXT("Recenter", "Reset view"))
                        .OnClicked_Lambda([this]
                        {
                            ReturnToSignal();
                            return FReply::Handled();
                        })
                    ]
                ]
            ]
        ];
    Viewport->AddViewportWidgetContent(PierControls.ToSharedRef());
}

void ACoastPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (PierControls.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
    {
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(PierControls.ToSharedRef());
    }
    PierControls.Reset();
    Super::EndPlay(Reason);
}

#undef LOCTEXT_NAMESPACE
