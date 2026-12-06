#include "CoastGameMode.h"
#include "CoastCrewDock.h"
#include "CoastRoleSession.h"
#include "CoastExplorerComponent.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "CoastNumberEncounter.h"
#include "CoastPlayerController.h"
#include "CoastReviewCapture.h"
#include "CoastLanternFilm.h"
#include "CoastAlbumReview.h"
#include "CoastStage.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"

ACoastGameMode::ACoastGameMode()
{
    PlayerControllerClass = ACoastPlayerController::StaticClass();
    DefaultPawnClass = ACoastViewPawn::StaticClass();
}

AActor* ACoastGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    if (AActor* Existing = Super::ChoosePlayerStart_Implementation(Player))
    {
        return Existing;
    }
    return GetWorld()->SpawnActor<APlayerStart>(FVector::ZeroVector, FRotator::ZeroRotator);
}

void ACoastGameMode::StartPlay()
{
    GetWorld()->SpawnActor<ACoastStage>();
    GetWorld()->SpawnActor<ACoastNumberEncounter>();
    // Five berth markers sit on the near timber jetty. Its surface is at Z = -9 cm.
    GetWorld()->SpawnActor<ACoastCrewDock>(FVector(782, 325, -9), FRotator::ZeroRotator);
    if (ACoastRoleSession::ShouldStart(*GetWorld())) GetWorld()->SpawnActor<ACoastRoleSession>();
    Super::StartPlay();
    LoreCoastReview::StartIfRequested(*GetWorld());
    LoreCoastLanternFilm::StartIfRequested(*GetWorld());
    LoreCoastAlbumReview::StartIfRequested(*GetWorld());
}

ACoastViewPawn::ACoastViewPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("ViewRoot")));
    Explorer = CreateDefaultSubobject<UCoastExplorerComponent>(TEXT("LocalExplorer"));
    Explorer->SetupAttachment(GetRootComponent());
    Explorer->SetRelativeRotation(FRotator(0, 180, 0));
    PierCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("PierCamera"));
    PierCamera->SetupAttachment(GetRootComponent());
    PierCamera->SetRelativeLocation(FVector(0, 0, 150));
    PierCamera->SetFieldOfView(65.0f);
    PierCamera->SetAspectRatio(4.0f / 3.0f);
    PierCamera->SetConstraintAspectRatio(false);
    PierCamera->bOverrideAspectRatioAxisConstraint = true;
    PierCamera->SetAspectRatioAxisConstraint(AspectRatio_MaintainYFOV);
}

void ACoastViewPawn::BeginPlay()
{
    Super::BeginPlay();
    SetExplorerRole(FName(TEXT("Explorer")));
}

bool ACoastViewPawn::SetExplorerRole(FName RoleKey)
{
    const bool Loaded = Explorer->LoadRole(RoleKey);
    PierCamera->SetRelativeLocation(Loaded ? FVector(64, -238, 143) : FVector(0, 0, 150));
    UpdateView();
    return Loaded;
}

void ACoastViewPawn::Travel(float RightCm, float ForwardCm)
{
    SkipFerryAnswer();
    const FVector2D Previous = FeetXY;
    const float SpeedScale = Explorer->HasRole() ? .52f : 1.f;
    RightCm *= SpeedScale;
    ForwardCm *= SpeedScale;
    // The camera faces +Y, so moving screen-right decreases world X.
    FeetXY.X = FMath::Clamp(FeetXY.X - RightCm, -230.0, 230.0);
    FeetXY.Y = FMath::Clamp(FeetXY.Y + ForwardCm, -2520.0, -520.0);
    Explorer->MoveBy(FeetXY - Previous);
    UpdateView();
}

void ACoastViewPawn::ReturnToSignal()
{
    SkipFerryAnswer();
    FeetXY = FVector2D(155, -540);
    UpdateView();
}

void ACoastViewPawn::RestorePierPosition(FVector2D Position)
{
    FeetXY.X = FMath::Clamp(Position.X, -230., 230.);
    FeetXY.Y = FMath::Clamp(Position.Y, -2520., -520.);
    UpdateView();
}

bool ACoastViewPawn::IsAtSignal() const
{
    return FeetXY.Y >= -700;
}

void ACoastViewPawn::UpdateView()
{
    // Stay inside the clear aisle. As the player walks through the hall, the
    // view settles from its distant horizon onto the signal behind the units.
    SetActorLocationAndRotation(FVector(FeetXY.X, FeetXY.Y, 0), FRotator::ZeroRotator);
    const double Approach = FMath::Clamp((-FeetXY.Y - 700.0) / 1500.0, 0.0, 1.0);
    FVector LookAt(0, 0, FMath::Lerp(165.0, 278.0, Approach));
    if (Explorer->HasRole())
    {
        const FVector WalkTarget(FeetXY.X, FeetXY.Y + 125, 98);
        LookAt = FMath::Lerp(WalkTarget, LookAt, FMath::Clamp((FeetXY.Y + 900.) / 360., 0., 1.));
    }
    PierCamera->SetWorldRotation((LookAt - PierCamera->GetComponentLocation()).Rotation());
}

void ACoastViewPawn::StartFerryAnswer(ACoastNumberEncounter& Encounter)
{
    if (Answer.Played || !IsAtSignal() || !Encounter.HasReviewedOnePose(1)) return;
    for (TActorIterator<ACoastStage> It(GetWorld()); It; ++It)
    {
        if (!It->HasWaitingFerry()) continue;
        AnswerStage = *It;
        AnswerEncounter = &Encounter;
        SavedCamera = PierCamera->GetRelativeTransform();
        SavedFOV = ViewFOV();
        Answer.Start();
        SetActorTickEnabled(true);
        return;
    }
}

FTransform ACoastViewPawn::ViewTransform() const { return PierCamera->GetComponentTransform(); }
float ACoastViewPawn::ViewFOV() const { return PierCamera->FieldOfView; }

void ACoastViewPawn::AimCut(const FVector& Camera, const FVector& Target, float FieldOfView)
{
    PierCamera->SetWorldLocationAndRotation(Camera, (Target - Camera).Rotation());
    PierCamera->SetFieldOfView(FieldOfView);
    if (auto* PC = Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}

void ACoastViewPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Answer.Active || !AnswerStage.IsValid() || !AnswerEncounter.IsValid())
    {
        EndFerryAnswer();
        return;
    }
    const auto PreviousShot = Answer.Shot();
    Answer.Advance(DeltaSeconds, ReviewLimit);
    if (!Answer.Active)
    {
        EndFerryAnswer();
        return;
    }
    const auto Shot = Answer.Shot();
    if (Shot != PreviousShot)
    {
        const auto Lens = FCoastFerryAnswer::Lens(Shot);
        const FVector Anchor = Shot == FCoastFerryAnswer::EShot::One
            ? AnswerEncounter->DockedOneOrigin() : AnswerStage->FerryPosition();
        AimCut(Anchor + FVector(Lens.X, Lens.Y, Lens.Z),
               Anchor + FVector(Lens.AimX, Lens.AimY, Lens.AimZ), Lens.FOV);
    }
    AnswerEncounter->SetOneSignalTurn(Answer.Turn());
    if (Shot == FCoastFerryAnswer::EShot::Ferry)
    {
        AnswerStage->SetBoardingLamp(Answer.Lamp());
        if (!bHornPlayed && Answer.Seconds >= FCoastFerryAnswer::HornCue)
        {
            HornAudio = AnswerStage->SoundFerryHorn();
            bHornPlayed = true;
        }
    }
}

void ACoastViewPawn::EndFerryAnswer()
{
    Answer.Skip();
    if (AnswerEncounter.IsValid()) AnswerEncounter->SetOneSignalTurn(0);
    if (AnswerStage.IsValid()) AnswerStage->SetBoardingLamp(1);
    if (HornAudio.IsValid()) HornAudio->FadeOut(.08f, 0.f);
    PierCamera->SetRelativeTransform(SavedCamera);
    PierCamera->SetFieldOfView(SavedFOV);
    if (auto* PC = Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    SetActorTickEnabled(false);
}

void ACoastViewPawn::SkipFerryAnswer()
{
    if (Answer.Active) EndFerryAnswer();
}
