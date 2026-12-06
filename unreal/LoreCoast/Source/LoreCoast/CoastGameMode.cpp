#include "CoastGameMode.h"

#include "Camera/CameraComponent.h"
#include "CoastNumberEncounter.h"
#include "CoastPlayerController.h"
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
}

ACoastViewPawn::ACoastViewPawn()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("ViewRoot")));
    PierCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("PierCamera"));
    PierCamera->SetupAttachment(GetRootComponent());
    PierCamera->SetRelativeLocation(FVector(0, 0, 132));
    PierCamera->SetFieldOfView(92.0f);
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
    ViewOffset.X = FMath::Clamp(ViewOffset.X - RightCm, -200.0, 200.0);
    ViewOffset.Y = FMath::Clamp(ViewOffset.Y + ForwardCm, -25.0, 65.0);
    UpdateView();
}

void ACoastViewPawn::ReturnToSignal()
{
    ViewOffset = FVector2D::ZeroVector;
    UpdateView();
}

void ACoastViewPawn::UpdateView()
{
    // The promenade surface is at Z=0; its south edge is Y=-470.
    // Keep the pawn on the open approach, clear of the seawall and the pressure pads.
    const FVector Feet(ViewOffset.X, -415.0 + ViewOffset.Y, 0);
    SetActorLocationAndRotation(Feet, FRotator::ZeroRotator);
    const FVector LookAt(ViewOffset.X * 0.03, 0, 116);
    PierCamera->SetWorldRotation((LookAt - PierCamera->GetComponentLocation()).Rotation());
}
