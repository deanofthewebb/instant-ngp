#include "CoastNumberEncounter.h"
#include "CoastGameMode.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "CoastNumberEncounter"

namespace
{
    constexpr float UnitSize = FCoastNumberPuzzle::CellSize;
    constexpr float PadX = FCoastNumberPuzzle::ContactX;
    constexpr float PadY = FCoastNumberPuzzle::ContactY;
    constexpr float PostX = FCoastNumberPuzzle::SignalPostX;
    const FVector LeverAnchor(102, -88, 231);
    const FVector Shoulder(36, -88, 201);
    FVector EnginePosition(FCoastCellPosition P) { return FVector(P.X, P.Y, P.Z); }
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
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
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
            GetUnitPosition(Index), FVector(UnitSize)));

        Bodies.Add(MakePart(*FString::Printf(TEXT("OneBody%d"), Index + 1), nullptr,
            FVector::ZeroVector, FVector(100)));
        Features.Add(MakePart(*FString::Printf(TEXT("OneFeatures%d"), Index + 1), nullptr,
            FVector::ZeroVector, FVector(100)));

        Bodies.Last()->SetMobility(EComponentMobility::Movable);
        Features.Last()->SetMobility(EComponentMobility::Movable);

        // A narrow inset on the front of each cell keeps a stacked body countable.
        auto* Seam = CreateDefaultSubobject<UStaticMeshComponent>(
            *FString::Printf(TEXT("CellSeam%d"), Index + 1));
        Seam->SetupAttachment(Units[Index]);
        Seam->SetStaticMesh(Cube.Object);
        Seam->SetRelativeLocation(FVector(0, -50.1f, -47));
        Seam->SetRelativeScale3D(FVector(0.86f, 0.008f, 0.016f));
        Seam->SetCollisionEnabled(ECollisionEnabled::NoCollision);

        Seams.Add(Seam);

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

    DoubleContact = MakePart(TEXT("DoubleContact"), Cube.Object, FVector(-PadX, PadY, 3), FVector(134, 122, 6));
    SingleContact = MakePart(TEXT("SingleContact"), Cylinder.Object, FVector(PadX, PadY, 3), FVector(148, 138, 6));
    // Markings are in front of the footprint, visible with a group on the pad.
    for (int32 I = 0; I < 3; ++I)
    {
        const float X = I == 2 ? PadX : -PadX + (I == 0 ? -13.0f : 13.0f);
        StationDots.Add(MakePart(*FString::Printf(TEXT("Inset%d"), I), Cylinder.Object,
            FVector(X, PadY - 51, 6.2), FVector(14, 14, 0.4)));
    }

    // Leave room for One’s hand at the edge of the circular landing.
    MakePart(TEXT("SignalPost"), Cube.Object, FVector(PostX, 80, 132), FVector(9, 9, 264));
    MakePart(TEXT("SignalJib"), Cube.Object, FVector(165, 80, 260), FVector(134, 8, 8));
    MakePart(TEXT("SignalReturn"), Cube.Object, FVector(102, -4, 260), FVector(8, 176, 8));
    MakePart(TEXT("LeverHousing"), Cube.Object, LeverAnchor + FVector(0, 0, 14), FVector(12, 10, 29));
    Lantern = MakePart(TEXT("Lantern"), Sphere.Object, LeverAnchor + FVector(0, 0, 19), FVector(27));
    SignalArm = MakePart(TEXT("SemaphoreBlade"), Cube.Object, FVector(PostX, 80, 273), FVector(12, 12, 90));

    LeverPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeverPivot"));
    LeverPivot->SetupAttachment(GetRootComponent());
    LeverPivot->SetRelativeLocation(LeverAnchor);
    auto* Lever = MakePart(TEXT("Lever"), Cube.Object, FVector(-13, 0, 0), FVector(26, 6, 6));
    Lever->SetupAttachment(LeverPivot);
    LeverGrip = MakePart(TEXT("LeverGrip"), Sphere.Object, FVector(-26, 0, 0), FVector(12));
    LeverGrip->SetupAttachment(LeverPivot);
    ReachArm = MakePart(TEXT("ReachArm"), Cylinder.Object, Shoulder, FVector(8, 8, 10));
    ReachHand = MakePart(TEXT("ReachHand"), Sphere.Object, Shoulder, FVector(14));
    ReachArm->SetVisibility(false);
    ReachHand->SetVisibility(false);

    Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("SignalGlow"));
    Glow->SetupAttachment(GetRootComponent());
    Glow->SetRelativeLocation(LeverAnchor + FVector(0, -15, 19));
    Glow->SetCastShadows(false);
    Glow->IntensityUnits = ELightUnits::Lumens;
    Glow->SetAttenuationRadius(420);
    Glow->SetIntensity(0.0f);
}

void ACoastNumberEncounter::BeginPlay()
{
    Super::BeginPlay();
    LoadReviewedOne();
    const TCHAR* FinishPath = TEXT("/Game/Coast/Materials/M_CoastFinish");
    if (FPackageName::DoesPackageExist(FinishPath))
    {
        auto* Finish = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Coast/Materials/M_CoastFinish.M_CoastFinish"));
        if (Finish) Lantern->CreateDynamicMaterialInstance(0, Finish);
    }
    ShowResult();
}

void ACoastNumberEncounter::LoadReviewedOne()
{
    auto LoadPart = [](const TCHAR* Suffix) -> UStaticMesh*
    {
        const FString Name = FString(TEXT("SM_CoastOne_Face03_")) + Suffix;
        const FString Package = FString(TEXT("/Game/Coast/Characters/One/")) + Name;
        return FPackageName::DoesPackageExist(Package)
            ? LoadObject<UStaticMesh>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
    };
    auto* Body = LoadPart(TEXT("Body"));
    auto* Detail = LoadPart(TEXT("Features"));
    bHasReviewedOne = Body && Detail;
    if (!bHasReviewedOne) return;

    const FVector Front = Detail->GetBoundingBox().GetCenter();
    const double ImportYaw = FMath::RadiansToDegrees(FMath::Atan2(Front.Y, Front.X));
    AisleFacing = FRotator(0, -90.0 - ImportYaw, 0);
    for (int32 Id = 0; Id < Units.Num(); ++Id)
    {
        // Unit remains the logical anchor sampled by the puzzle and capture.
        // The same authored 80 cm body is drawn throughout the transformation.
        Units[Id]->SetStaticMesh(nullptr);
        Bodies[Id]->SetStaticMesh(Body);
        Features[Id]->SetStaticMesh(Detail);
        Bodies[Id]->SetRelativeRotation(AisleFacing);
        Features[Id]->SetRelativeRotation(AisleFacing);
    }
}

void ACoastNumberEncounter::PoseUnit(int32 Id, FCoastNumberPuzzle::FVisualPose Pose)
{
    FVector Floor = EnginePosition(Pose.Cell);
    Units[Id]->SetRelativeLocation(Floor);
    if (!bHasReviewedOne) return;
    Floor.Z -= UnitSize / 2.0f;
    // Both imports retain the original sole pivot. Scale only the features;
    // their feet stay on the support while the 80 cm body settles over them.
    const float Weight = Pose.OneWeight;
    Bodies[Id]->SetRelativeLocation(Floor - FVector(0, 0, FCoastNumberPuzzle::OneBodyBase * (1.0f - Weight)));
    Features[Id]->SetRelativeLocation(Floor);
    Features[Id]->SetRelativeScale3D(FVector(Weight));
    Features[Id]->SetVisibility(Weight > 0.0f);
    Seams[Id]->SetVisibility(Weight == 0.0f);
    if (Weight > 0.0f && Bodies[Id]->GetMaterial(0) != Bodies[Id]->GetStaticMesh()->GetMaterial(0))
        Bodies[Id]->SetMaterial(0, nullptr);
}

FVector ACoastNumberEncounter::DockedOneOrigin() const
{
    return GetActorTransform().TransformPosition(FVector(PadX, PadY, FCoastNumberPuzzle::ContactHeight));
}

void ACoastNumberEncounter::SetOneSignalTurn(float Amount)
{
    // Only the reviewed, landed One moves. The same rigid transform turns the
    // entire character around her planted inside sole, keeping the pad contact.
    const double Yaw = -14.0 * Amount;
    const FRotator Turn(0, Yaw, 0);
    const FVector Foot(-16, 3.5, 0);
    LookOffset = Foot - Turn.RotateVector(Foot);
    for (int32 Id = 0; Id < Units.Num(); ++Id)
    {
        if (!Puzzle.IsLooseOne(Id)) continue;
        const FVector Sole = Units[Id]->GetRelativeLocation() - FVector(0, 0, UnitSize/2) + LookOffset;
        const FRotator Facing(0, AisleFacing.Yaw + Yaw, 0);
        Bodies[Id]->SetRelativeLocationAndRotation(Sole, Facing);
        Features[Id]->SetRelativeLocationAndRotation(Sole, Facing);
    }
}

bool ACoastNumberEncounter::HasReviewedOnePose(int32 ExpectedLooseOnes) const
{
    if (!bHasReviewedOne) return false;
    int32 Count = 0;
    for (int32 Id = 0; Id < Units.Num(); ++Id)
    {
        if (Units[Id]->GetStaticMesh() || !Bodies[Id]->IsVisible() || !Bodies[Id]->GetStaticMesh()) return false;
        if (Features[Id]->IsVisible())
        {
            const FVector Sole = Units[Id]->GetRelativeLocation() - FVector(0, 0, UnitSize / 2.0f) + LookOffset;
            if (!Puzzle.IsLooseOne(Id) || !Features[Id]->GetStaticMesh() ||
                !Features[Id]->GetRelativeScale3D().Equals(FVector::OneVector, 0.001) ||
                !Features[Id]->GetRelativeLocation().Equals(Sole, 0.01) ||
                !Bodies[Id]->GetRelativeLocation().Equals(Sole, 0.01) ||
                Numberlings[Id]->IsVisible() || Seams[Id]->IsVisible()) return false;
            ++Count;
        }
        else
        {
            const FVector GroundedCell = Units[Id]->GetRelativeLocation() -
                FVector(0, 0, UnitSize / 2.0f + FCoastNumberPuzzle::OneBodyBase);
            if (Puzzle.IsLooseOne(Id) || !Seams[Id]->IsVisible() ||
                !Bodies[Id]->GetRelativeLocation().Equals(GroundedCell, 0.01)) return false;
        }
    }
    return Count == ExpectedLooseOnes;
}

FVector ACoastNumberEncounter::GetUnitPosition(int32 Index) const
{
    return EnginePosition(Puzzle.GetCell(Index));
}

bool ACoastNumberEncounter::CanReach() const
{
    return MoveProgress >= 1.0f && Puzzle.CanReach();
}

bool ACoastNumberEncounter::CanSwitchGroup() const
{
    return MoveProgress >= 1.0f && Puzzle.CanSwitchGroup();
}

bool ACoastNumberEncounter::CanChooseSide() const
{
    return MoveProgress >= 1.0f && Puzzle.CanChooseSide();
}

void ACoastNumberEncounter::ChooseOtherSide()
{
    if (CanChooseSide()) Puzzle.ChooseOtherSide();
}

bool ACoastNumberEncounter::CanPlace() const
{
    return MoveProgress >= 1.0f && Puzzle.CanPlace();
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
    if (CanJoin())
    {
        Previous = Puzzle;
        Puzzle.Join();
        StartMove();
    }
}

void ACoastNumberEncounter::Split()
{
    if (CanSplit())
    {
        Previous = Puzzle;
        Puzzle.Split();
        StartMove();
    }
}

void ACoastNumberEncounter::Reach()
{
    if (CanReach())
    {
        Previous = Puzzle;
        bOperatingLever = true;
        StartMove();
    }
}

void ACoastNumberEncounter::SwitchGroup()
{
    if (CanSwitchGroup())
    {
        Puzzle.SwitchGroup();
    }
}

void ACoastNumberEncounter::Place()
{
    if (CanPlace())
    {
        Previous = Puzzle;
        Puzzle.Place();
        StartMove();
    }
}

void ACoastNumberEncounter::StartMove()
{
    MoveProgress = 0.0f;
    if (!bOperatingLever)
    {
        for (int32 Index = 0; Index < Units.Num(); ++Index)
        {
            if (Previous.StackHeight != Puzzle.StackHeight || !GetUnitPosition(Index).Equals(Units[Index]->GetRelativeLocation()))
            {
                Numberlings[Index]->SetVisibility(false);
            }
        }
    }
    SetActorTickEnabled(true);
}

void ACoastNumberEncounter::AnimateReach(float Progress)
{
    const float Extend = FMath::SmoothStep(0.0f, 0.40f, Progress);
    const float Pull = FMath::SmoothStep(0.40f, 0.70f, Progress);
    const float Withdraw = FMath::SmoothStep(0.74f, 1.0f, Progress);
    LeverPivot->SetRelativeRotation(FRotator(32.0f * Pull, 0, 0));

    const FVector Grip = LeverAnchor + LeverPivot->GetRelativeRotation().RotateVector(FVector(-26, 0, 0));
    const FVector Hand = FMath::Lerp(Shoulder, Grip, Extend * (1.0f - Withdraw));
    const FVector Span = Hand - Shoulder;
    ReachArm->SetVisibility(Span.SizeSquared() > 1.0f);
    ReachHand->SetVisibility(Progress > 0.0f && Progress < 1.0f);
    ReachHand->SetRelativeLocation(Hand);
    if (!Span.IsNearlyZero())
    {
        ReachArm->SetRelativeLocation((Shoulder + Hand) * 0.5);
        ReachArm->SetRelativeRotation(FRotationMatrix::MakeFromZ(Span).Rotator());
        ReachArm->SetRelativeScale3D(FVector(0.08, 0.08, Span.Size() / 100.0));
    }
    if (Progress >= 0.70f && Puzzle.Reach())
    {
        ShowResult();
    }
}

void ACoastNumberEncounter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    MoveProgress = FMath::Min(1.0f, MoveProgress + DeltaSeconds / TransitionSeconds);
    if (bOperatingLever)
    {
        AnimateReach(MoveProgress);
    }
    else
    {
        for (int32 Index = 0; Index < Units.Num(); ++Index)
        {
            PoseUnit(Index, Puzzle.VisualPose(Previous, Index, MoveProgress));
        }
    }
    if (MoveProgress >= 1.0f)
    {
        bOperatingLever = false;
        ShowResult();
        SetActorTickEnabled(false);
        if (Puzzle.bFerryCalled && !Previous.bFerryCalled && Puzzle.bSinglePlaced && Puzzle.bDoublePlaced)
        {
            if (auto* PC = GetWorld()->GetFirstPlayerController())
                if (auto* View = Cast<ACoastViewPawn>(PC->GetPawn())) View->StartFerryAnswer(*this);
        }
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
        const int Rank = Puzzle.StackRank(Index);
        const bool bInStack = Rank < Puzzle.StackHeight;
        const bool bOne = Puzzle.IsLooseOne(Index);
        PoseUnit(Index, {Puzzle.GetCell(Index), bOne ? 1.0f : 0.0f});
        if (!bHasReviewedOne || !bOne)
            SetColor(bHasReviewedOne ? Bodies[Index].Get() : Units[Index].Get(), bInStack ? StackColor : Red);
        UTextRenderComponent* Numeral = Numberlings[Index];
        Numeral->SetRelativeLocation(GetUnitPosition(Index) + FVector(0, -41, UnitSize * 0.5f + 19));
        Numeral->SetText(FText::AsNumber(bInStack ? Puzzle.StackHeight : 1));
        Numeral->SetVisibility(Rank >= Puzzle.StackHeight - 1 && !(bHasReviewedOne && bOne));
    }

    const FLinearColor LampColor = Puzzle.bFerryCalled ? FLinearColor(FColor(255, 207, 142)) :
        (Puzzle.bLanternReached ? Yellow : FLinearColor(0.12f, 0.14f, 0.17f));
    const FLinearColor UnlitContact(0.08f, 0.16f, 0.19f);
    SetColor(DoubleContact, Puzzle.bDoublePlaced ? SeaGreen : UnlitContact);
    SetColor(SingleContact, Puzzle.bSinglePlaced ? SeaGreen : UnlitContact);
    for (auto& Dot : StationDots)
    {
        SetColor(Dot, FLinearColor(0.94f, 0.87f, 0.60f));
    }
    SetColor(LeverGrip, FLinearColor(0.82f, 0.28f, 0.06f));
    SetColor(ReachArm, Yellow);
    SetColor(ReachHand, Yellow);
    SetColor(Lantern, LampColor);
    if (auto* Lens = Cast<UMaterialInstanceDynamic>(Lantern->GetMaterial(0)))
        Lens->SetScalarParameterValue(TEXT("Glow"), Puzzle.bLanternReached ? 2.6f : 0.f);
    SetColor(SignalArm, Puzzle.bFerryCalled ? SeaGreen : Red);
    Glow->SetLightColor(LampColor);
    Glow->SetIntensity(Puzzle.bLanternReached ? 800.0f : 0.0f);
    SignalArm->SetRelativeRotation(FRotator(Puzzle.bFerryCalled ? 65.0f : 0.0f, 0.0f, 0.0f));
}

FText ACoastNumberEncounter::GetObjective() const
{
    if (bOperatingLever) return LOCTEXT("Pull", "Three is pulling the shore lantern lever.");
    if (MoveProgress < 1.0f) return LOCTEXT("Moving", "Follow the three blocks.");
    if (Puzzle.StackHeight == 1)
        return Puzzle.IsLeftChoice()
            ? LOCTEXT("LeftPair", "Join the middle and left Ones, or choose the other side.")
            : LOCTEXT("RightPair", "Join the middle and right Ones, or choose the other side.");
    if (Puzzle.StackHeight == 3)
    {
        if (Puzzle.bLanternReached)
            return Puzzle.IsLeftChoice() ? LOCTEXT("SplitLeft", "Lantern lit. Split One to the left of Two.")
                                         : LOCTEXT("SplitRight", "Lantern lit. Split One to the right of Two.");
        return Puzzle.IsLeftChoice() ? LOCTEXT("ReachOrLeft", "Reach the lever, or split One to the left.")
                                     : LOCTEXT("ReachOrRight", "Reach the lever, or split One to the right.");
    }
    if (Puzzle.bFerryCalled) return LOCTEXT("Cleared", "Ferry cleared! You can still join and split.");
    if (Puzzle.bLanternReached && Puzzle.StackHeight == 2)
    {
        if (Puzzle.bSingleActive)
        {
            return Puzzle.bSinglePlaced
                ? LOCTEXT("OneDocked", "One is on the single dot. Switch to Two.")
                : LOCTEXT("OneSelected", "One is selected. Place One on the single dot.");
        }
        return Puzzle.bDoublePlaced
            ? LOCTEXT("TwoDocked", "Two is on the double dots. Switch to One.")
            : LOCTEXT("TwoSelected", "Two is selected. Place Two on the double dots.");
    }
    return LOCTEXT("JoinThree", "Join Two and One to reach the signal lantern.");
}

#undef LOCTEXT_NAMESPACE
