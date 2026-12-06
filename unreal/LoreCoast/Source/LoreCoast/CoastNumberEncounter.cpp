#include "CoastNumberEncounter.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "CoastNumberEncounter"

namespace
{
    constexpr float UnitSize = 80.0f;
    constexpr float TransitionSeconds = 0.85f;
    const FLinearColor Red(0.71f, 0.035f, 0.055f);
    const FLinearColor Orange(0.99f, 0.30f, 0.025f);
    const FLinearColor Yellow(0.98f, 0.72f, 0.045f);
    const FLinearColor SeaGreen(0.04f, 0.85f, 0.38f);
}

ACoastNumberEncounter::ACoastNumberEncounter()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("PierSignal")));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    ColorMaterial = Material.Object;

    auto MakePart = [&](FName Name, UStaticMesh* Mesh, FVector Position, FVector Size)
    {
        auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(GetRootComponent());
        Part->SetStaticMesh(Mesh);
        Part->SetRelativeLocation(Position);
        Part->SetRelativeScale3D(Size / 100.0);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Part;
    };

    for (int32 Index = 0; Index < FCoastNumberPuzzle::UnitCount; ++Index)
    {
        Units.Add(MakePart(*FString::Printf(TEXT("Unit%d"), Index + 1), Cube.Object,
            GetUnitPosition(Index), FVector(UnitSize - 1.0f)));

        auto* Numeral = CreateDefaultSubobject<UTextRenderComponent>(
            *FString::Printf(TEXT("Numberling%d"), Index + 1));
        Numeral->SetupAttachment(GetRootComponent());
        Numeral->SetHorizontalAlignment(EHTA_Center);
        Numeral->SetVerticalAlignment(EVRTA_TextCenter);
        Numeral->SetWorldSize(28.0f);
        Numeral->SetTextRenderColor(FColor::White);
        Numeral->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
        Numberlings.Add(Numeral);
    }

    DoubleContact = MakePart(TEXT("DoubleContact"), Cube.Object, FVector(-130, 0, 3), FVector(115, 138, 6));
    SingleContact = MakePart(TEXT("SingleContact"), Cube.Object, FVector(130, 0, 3), FVector(115, 138, 6));
    MakePart(TEXT("SignalPost"), Cube.Object, FVector(205, 60, 135), FVector(9, 9, 270));
    MakePart(TEXT("LanternBracket"), Cube.Object, FVector(102, 60, 270), FVector(214, 9, 9));
    Lantern = MakePart(TEXT("Lantern"), Sphere.Object, FVector(0, 50, 250), FVector(33));
    SignalArm = MakePart(TEXT("SemaphoreBlade"), Cube.Object, FVector(205, 60, 275), FVector(12, 12, 90));
    Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("SignalGlow"));
    Glow->SetupAttachment(GetRootComponent());
    Glow->SetRelativeLocation(FVector(0, 30, 250));
    Glow->SetCastShadows(false);
    Glow->SetAttenuationRadius(420);
    Glow->SetIntensity(0.0f);
}

void ACoastNumberEncounter::BeginPlay()
{
    Super::BeginPlay();
    ShowResult();
}

FVector ACoastNumberEncounter::GetUnitPosition(int32 Index) const
{
    const float FloorCenter = 6.0f + UnitSize * 0.5f;
    if (Index < Puzzle.StackHeight)
    {
        const float StackX = Puzzle.StackHeight == 3 ? 0.0f : -130.0f;
        return FVector(StackX, 0, FloorCenter + UnitSize * Index);
    }
    return FVector(Index == 1 ? 0 : 130, 0, FloorCenter);
}

bool ACoastNumberEncounter::CanJoin() const
{
    return MoveProgress >= 1.0f && Puzzle.StackHeight < FCoastNumberPuzzle::UnitCount;
}

bool ACoastNumberEncounter::CanSplit() const
{
    return MoveProgress >= 1.0f && Puzzle.StackHeight > 1;
}

void ACoastNumberEncounter::Join()
{
    if (CanJoin() && Puzzle.Join())
    {
        StartMove();
    }
}

void ACoastNumberEncounter::Split()
{
    if (CanSplit() && Puzzle.Split())
    {
        StartMove();
    }
}

void ACoastNumberEncounter::StartMove()
{
    MoveProgress = 0.0f;
    MoveStarts.Reset();
    for (int32 Index = 0; Index < Units.Num(); ++Index)
    {
        MoveStarts.Add(Units[Index]->GetRelativeLocation());
        Numberlings[Index]->SetVisibility(false);
    }
    SetActorTickEnabled(true);
}

void ACoastNumberEncounter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    MoveProgress = FMath::Min(1.0f, MoveProgress + DeltaSeconds / TransitionSeconds);
    const float Blend = FMath::SmoothStep(0.0f, 1.0f, MoveProgress);
    for (int32 Index = 0; Index < Units.Num(); ++Index)
    {
        const FVector Target = GetUnitPosition(Index);
        FVector Position = FMath::Lerp(MoveStarts[Index], Target, Blend);
        // An outside arc lifts a moving unit above its neighbor on the way in.
        if (!Target.Equals(MoveStarts[Index]))
        {
            Position.Z += (24.0 + 32.0 * Index) * FMath::Sin(PI * Blend);
        }
        Units[Index]->SetRelativeLocation(Position);
    }
    if (MoveProgress >= 1.0f)
    {
        ShowResult();
        SetActorTickEnabled(false);
    }
}

void ACoastNumberEncounter::SetColor(UStaticMeshComponent* Mesh, FLinearColor Color)
{
    auto* Dynamic = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
    if (!Dynamic && ColorMaterial)
    {
        Dynamic = Mesh->CreateDynamicMaterialInstance(0, ColorMaterial);
    }
    if (Dynamic)
    {
        Dynamic->SetVectorParameterValue(TEXT("Color"), Color);
    }
}

void ACoastNumberEncounter::ShowResult()
{
    const FLinearColor StackColor = Puzzle.StackHeight == 1 ? Red :
        (Puzzle.StackHeight == 2 ? Orange : Yellow);
    for (int32 Index = 0; Index < Units.Num(); ++Index)
    {
        const bool bInStack = Index < Puzzle.StackHeight;
        SetColor(Units[Index], bInStack ? StackColor : Red);
        UTextRenderComponent* Numeral = Numberlings[Index];
        Numeral->SetRelativeLocation(GetUnitPosition(Index) + FVector(0, -41, UnitSize * 0.5f + 19));
        Numeral->SetText(FText::AsNumber(bInStack ? Puzzle.StackHeight : 1));
        Numeral->SetVisibility(Index >= Puzzle.StackHeight - 1);
    }

    const FLinearColor LampColor = Puzzle.bFerryCalled ? SeaGreen :
        (Puzzle.bLanternReached ? Yellow : FLinearColor(0.12f, 0.14f, 0.17f));
    const FLinearColor UnlitContact(0.08f, 0.16f, 0.19f);
    SetColor(DoubleContact, Puzzle.StackHeight == 2 ? SeaGreen : UnlitContact);
    SetColor(SingleContact, Puzzle.StackHeight < 3 ? SeaGreen : UnlitContact);
    SetColor(Lantern, LampColor);
    SetColor(SignalArm, Puzzle.bFerryCalled ? SeaGreen : Red);
    Glow->SetLightColor(LampColor);
    Glow->SetIntensity(Puzzle.bLanternReached ? 800.0f : 0.0f);
    SignalArm->SetRelativeRotation(FRotator(Puzzle.bFerryCalled ? 65.0f : 0.0f, 0.0f, 0.0f));
}

FText ACoastNumberEncounter::GetObjective() const
{
    if (MoveProgress < 1.0f)
    {
        return LOCTEXT("Moving", "Follow the three blocks.");
    }
    if (Puzzle.bFerryCalled)
    {
        return LOCTEXT("Cleared", "Ferry cleared! Try another formation.");
    }
    if (Puzzle.bLanternReached)
    {
        return LOCTEXT("Contacts", "Lantern lit. Split onto both pier contacts.");
    }
    return LOCTEXT("Lantern", "Join the three blocks to reach the signal lantern.");
}

#undef LOCTEXT_NAMESPACE
