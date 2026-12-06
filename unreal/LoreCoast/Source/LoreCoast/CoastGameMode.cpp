#include "CoastGameMode.h"

#include "Camera/CameraComponent.h"
#include "CoastNumberEncounter.h"
#include "CoastPlayerController.h"
#include "CoastReviewCapture.h"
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
    Super::StartPlay();
    LoreCoastReview::StartIfRequested(*GetWorld());
}

ACoastViewPawn::ACoastViewPawn()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("ViewRoot")));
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
    UpdateView();
}

void ACoastViewPawn::Travel(float RightCm, float ForwardCm)
{
    // The camera faces +Y, so moving screen-right decreases world X.
    FeetXY.X = FMath::Clamp(FeetXY.X - RightCm, -230.0, 230.0);
    FeetXY.Y = FMath::Clamp(FeetXY.Y + ForwardCm, -2520.0, -520.0);
    UpdateView();
}

void ACoastViewPawn::ReturnToSignal()
{
    FeetXY = FVector2D(155, -540);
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
    const FVector LookAt(0, 0, FMath::Lerp(116.0, 278.0, Approach));
    PierCamera->SetWorldRotation((LookAt - PierCamera->GetComponentLocation()).Rotation());
}
