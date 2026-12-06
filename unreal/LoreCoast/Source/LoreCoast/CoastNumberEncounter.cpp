#include "CoastNumberEncounter.h"
#include "CoastCrewFilm.h"
#include "CoastSaveSlot.h"
#include "CoastGameMode.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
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

    TwoFeatures = MakePart(TEXT("TwoStudyFeatures"), nullptr, FVector::ZeroVector, FVector(100));
    ThreeFeatures = MakePart(TEXT("ThreeStudyFeatures"), nullptr, FVector::ZeroVector, FVector(100));
    ThreeLeverArm = MakePart(TEXT("ThreeStudyLeverArm"), nullptr, FVector::ZeroVector, FVector(100));
    ThreePupils = MakePart(TEXT("ThreeStudyPupils"), nullptr, FVector::ZeroVector, FVector(100));
    ThreePupils->SetupAttachment(ThreeFeatures);

    const float DoubleX = FCoastNumberPuzzle::DoubleContactX;
    DoubleContact = MakePart(TEXT("DoubleContact"), Cube.Object, FVector(DoubleX, PadY, 3), FVector(134, 122, 6));
    SingleContact = MakePart(TEXT("SingleContact"), Cylinder.Object, FVector(PadX, PadY, 3), FVector(148, 138, 6));
    // Markings are in front of the footprint, visible with a group on the pad.
    for (int32 I = 0; I < 3; ++I)
    {
        const float X = I == 2 ? PadX : DoubleX + (I == 0 ? -13.0f : 13.0f);
        StationDots.Add(MakePart(*FString::Printf(TEXT("Inset%d"), I), Cylinder.Object,
            FVector(X, PadY - 51, 6.2), FVector(14, 14, 0.4)));
    }

    // Leave room for One’s hand at the edge of the circular landing.
    MakePart(TEXT("SignalPost"), Cube.Object, FVector(PostX, 80, 132), FVector(9, 9, 264));
    MakePart(TEXT("SignalJib"), Cube.Object, FVector(165, 80, 260), FVector(134, 8, 8));
    MakePart(TEXT("SignalReturn"), Cube.Object, FVector(102, -4, 260), FVector(8, 176, 8));
    MakePart(TEXT("LeverHousing"), Cube.Object, LeverAnchor + FVector(0, 0, 14), FVector(12, 10, 29));
    // A cast-metal case, bronze bezel and convex lens stay distinct even with the signal on.
    const FVector LampCenter = LeverAnchor + FVector(0, 0, 20);
    LampHousing = MakePart(TEXT("LampCase"), Cylinder.Object, LampCenter, FVector(34, 34, 17));
    LampHousing->SetRelativeRotation(FRotator(0, 0, 90));
    LampBezel = MakePart(TEXT("LampBezel"), Cylinder.Object, LampCenter + FVector(0, -9, 0), FVector(31, 31, 3));
    LampBezel->SetRelativeRotation(FRotator(0, 0, 90));
    Lantern = MakePart(TEXT("Lantern"), Sphere.Object, LampCenter + FVector(0, -10.5, 0), FVector(23, 7, 23));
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
    Glow->SetRelativeLocation(LeverAnchor + FVector(0, -44, 10));
    Glow->SetCastShadows(false);
    Glow->IntensityUnits = ELightUnits::Lumens;
    Glow->SetSourceRadius(6.f);
    Glow->SetAttenuationRadius(290);
    Glow->SetIntensity(0.0f);
}

void ACoastNumberEncounter::BeginPlay()
{
    Super::BeginPlay();
    LoadProgress();
    LoadReviewedOne();
    LoadGroupStudies();
    LoadTransferParts();
    const TCHAR* FinishPath = TEXT("/Game/Coast/Materials/M_CoastFinish");
    if (FPackageName::DoesPackageExist(FinishPath))
    {
        auto* Finish = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Coast/Materials/M_CoastFinish.M_CoastFinish"));
        if (Finish) Lantern->CreateDynamicMaterialInstance(0, Finish);
    }
    SetColor(LampHousing, FLinearColor(FColor(42, 60, 60)));
    SetColor(LampBezel, FLinearColor(FColor(146, 101, 48)));
    ShowResult();
}

void ACoastNumberEncounter::LoadProgress()
{
    SaveSlot = CoastSaveSlot(TEXT("LoreCoastLantern"));
    const TCHAR* Args = FCommandLine::Get();
    bSaveProgress = !LoreCoastCrewFilm::IsRequested() && !FParse::Param(Args, TEXT("LoreCoastRecord")) &&
        !FParse::Param(Args, TEXT("LoreCoastCrewReview")) && !FParse::Param(Args, TEXT("LoreCoastReview"));
    if (!bSaveProgress || !UGameplayStatics::DoesSaveGameExist(SaveSlot, 0)) return;
    TArray<uint8> Bytes;
    FCoastNumberPuzzle::FRecord Record{};
    if (UGameplayStatics::LoadDataFromSlot(Bytes, SaveSlot, 0) &&
        Bytes.Num() == static_cast<int32>(Record.size()))
    {
        FMemory::Memcpy(Record.data(), Bytes.GetData(), Record.size());
        if (FCoastNumberPuzzle::Decode(Record, Puzzle))
        {
            Previous = Puzzle;
            return;
        }
    }
    bSaveProgress = false;
    UE_LOG(LogTemp, Warning, TEXT("Preserving unreadable lantern save. Changes are available this visit."));
}

void ACoastNumberEncounter::SaveProgress() const
{
    if (!bSaveProgress) return;
    auto Record = Puzzle.Encode();
    TArray<uint8> Bytes;
    Bytes.Append(Record.data(), Record.size());
    if (!UGameplayStatics::SaveDataToSlot(Bytes, SaveSlot, 0))
    {
        UE_LOG(LogTemp, Warning, TEXT("The lantern state could not be saved."));
    }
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

    SoloCell = Body;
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

void ACoastNumberEncounter::LoadGroupStudies()
{
    auto Load = [](const TCHAR* Character, const TCHAR* Part) -> UStaticMesh*
    {
        const FString Name = FString::Printf(TEXT("SM_Coast%s_Study01_%s"), Character, Part);
        const FString Package = FString::Printf(TEXT("/Game/Coast/Characters/%s/%s"), Character, *Name);
        return FPackageName::DoesPackageExist(Package)
            ? LoadObject<UStaticMesh>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
    };
    TwoCell = Load(TEXT("Two"), TEXT("Cell"));
    TwoFeatures->SetStaticMesh(Load(TEXT("Two"), TEXT("Features")));
    ThreeCell = Load(TEXT("Three"), TEXT("Cell"));
    ThreeFeatures->SetStaticMesh(Load(TEXT("Three"), TEXT("Features")));
    ThreeLeverArm->SetStaticMesh(Load(TEXT("Three"), TEXT("LeverArm")));
    ThreePupils->SetStaticMesh(Load(TEXT("Three"), TEXT("Pupils")));
    if (!bHasReviewedOne || !TwoFeatures->GetStaticMesh()) TwoCell = nullptr;
    if (!bHasReviewedOne || !ThreeFeatures->GetStaticMesh() || !ThreeLeverArm->GetStaticMesh()) ThreeCell = nullptr;
    for (auto* Part : {TwoFeatures.Get(), ThreeFeatures.Get(), ThreeLeverArm.Get(), ThreePupils.Get()})
    {
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetVisibility(false);
    }
}

void ACoastNumberEncounter::PoseStudy(float Progress)
{
    const auto Blend = Puzzle.StudyBlend(Previous, Progress);
    const auto Cast = Puzzle.TransferCast(Previous, Blend, Progress, bHasOpeningParts, bHasTransferParts);
    const bool bJoined = Cast.JoinedHeight > 0;
    const bool FromPrevious = bJoined ? Previous.StackHeight == Cast.JoinedHeight : Blend.FromPrevious;
    const auto& Group = FromPrevious ? Previous : Puzzle;
    const int32 BodyHeight = bJoined ? Cast.JoinedHeight : Blend.BodyHeight;
    auto* Cell = Group.StackHeight == 2 ? TwoCell.Get() : Group.StackHeight == 3 ? ThreeCell.Get() : nullptr;
    auto* Detail = Group.StackHeight == 2 ? TwoFeatures.Get() : ThreeFeatures.Get();
    const bool bShow = Cell && (Blend.Weight > 0.f || bJoined);
    const float SoleHeight = Cell ? Detail->GetStaticMesh()->GetBoundingBox().Min.Z : 0.f;
    for (int32 Id = 0; Id < Units.Num(); ++Id)
    {
        const auto Pose = Puzzle.VisualPose(Previous, Id, Blend.Motion);
        const int Height = Group.StackRank(Id) < BodyHeight ? BodyHeight : 1;
        auto* Body = Height == 2 ? TwoCell.Get() : Height == 3 ? ThreeCell.Get() : nullptr;
        PoseUnit(Id, Pose, Body, Blend.Weight, SoleHeight);
    }
    TwoFeatures->SetVisibility(bShow && Group.StackHeight == 2);
    ThreeFeatures->SetVisibility(bShow && Group.StackHeight == 3);
    ThreeLeverArm->SetVisibility(ThreeFeatures->IsVisible());
    ThreePupils->SetVisibility(ThreeFeatures->IsVisible());
    if (!bOperatingLever) ThreePupils->SetRelativeLocation(FVector::ZeroVector);
    PoseTransferParts(Cast, Progress);
    if (!bShow || Cast.AnchorHeight) return;
    // The joined character owns the newly aligned tower while its feet unfold.
    const float TowerHeight = UnitSize * Group.StackHeight;
    const float FullHeight = TowerHeight + (Cell->GetBoundingBox().Min.Z - SoleHeight);
    const float VerticalScale = bJoined ? FMath::Lerp(TowerHeight / FullHeight, 1.f, Blend.Weight) : Blend.Weight;
    const FVector Sole = Units[0]->GetRelativeLocation() - FVector(0, 0, UnitSize / 2.f + SoleHeight * VerticalScale);
    const FRotator StudyFacing(0, FMath::GridSnap(AisleFacing.Yaw, 90.0), 0);
    Detail->SetRelativeLocationAndRotation(Sole, StudyFacing);
    Detail->SetRelativeScale3D(bJoined ? FVector(1.f, 1.f, VerticalScale) : FVector(Blend.Weight));
    if (Group.StackHeight == 3 && !bOperatingLever)
        ThreeLeverArm->SetRelativeTransform(Detail->GetRelativeTransform());
}

void ACoastNumberEncounter::PoseUnit(int32 Id, FCoastNumberPuzzle::FVisualPose Pose,
                                     UStaticMesh* StudyCell, float StudyWeight, float SoleHeight)
{
    FVector Floor = EnginePosition(Pose.Cell);
    Units[Id]->SetRelativeLocation(Floor);
    if (!bHasReviewedOne) return;
    Floor.Z -= UnitSize / 2.0f;
    const float Weight = Pose.OneWeight;
    auto* Body = Bodies[Id].Get();
    UStaticMesh* Required = StudyCell ? StudyCell : SoloCell.Get();
    if (Body->GetStaticMesh() != Required)
    {
        Body->SetStaticMesh(Required);
        Body->SetMaterial(0, nullptr);
        Body->SetRelativeRotation(StudyCell ? FRotator(0, FMath::GridSnap(AisleFacing.Yaw, 90.0), 0) : AisleFacing);
    }
    // Each source cell has its grounded pivot below its bottom surface.
    // The feet and body gain the same height as the group details unfold.
    const float Base = StudyCell ? float(StudyCell->GetBoundingBox().Min.Z) : FCoastNumberPuzzle::OneBodyBase;
    const float Offset = StudyCell ? Base * (1.f - StudyWeight) + SoleHeight * StudyWeight : Base * (1.f - Weight);
    Body->SetRelativeLocation(Floor - FVector(0, 0, Offset));
    Features[Id]->SetRelativeLocation(Floor);
    Features[Id]->SetRelativeScale3D(FVector(Weight));
    Features[Id]->SetVisibility(Weight > 0.f);
    Seams[Id]->SetVisibility(Weight == 0.f && !StudyCell);
    if ((Weight > 0.f || StudyCell) && Body->GetMaterial(0) != Required->GetMaterial(0))
        Body->SetMaterial(0, nullptr);
}

bool ACoastNumberEncounter::HasStudyGroupPose(int32 ExpectedHeight) const
{
    if (Puzzle.StackHeight != ExpectedHeight || (ExpectedHeight != 2 && ExpectedHeight != 3)) return false;
    const auto* Cell = ExpectedHeight == 2 ? TwoCell.Get() : ThreeCell.Get();
    const auto* Detail = ExpectedHeight == 2 ? TwoFeatures.Get() : ThreeFeatures.Get();
    if (!Cell || !Detail->IsVisible() || !Detail->GetStaticMesh() ||
        !Detail->GetRelativeScale3D().Equals(FVector::OneVector, .001)) return false;
    if (ExpectedHeight == 3)
    {
        if (!ThreeLeverArm->IsVisible() || !ThreeLeverArm->GetStaticMesh()) return false;
        if (bOperatingLever && ReachHand->IsVisible())
        {
            const FVector PalmInMesh = Detail->GetRelativeTransform().InverseTransformPosition(
                StudyArmPoint(46.8f, -20.9f, 143.4f));
            const FVector DrawnPalm = ThreeLeverArm->GetRelativeTransform().TransformPosition(PalmInMesh);
            if (!DrawnPalm.Equals(ReachHand->GetRelativeLocation(), .1) || ReachArm->IsVisible()) return false;
        }
    }
    const FVector Sole = Units[0]->GetRelativeLocation() - FVector(0, 0, UnitSize/2.f);
    const float MeshFloor = Detail->GetStaticMesh()->GetBoundingBox().Min.Z;
    if (!(Detail->GetRelativeLocation() + FVector(0,0,MeshFloor)).Equals(Sole,.04)) return false;
    int32 Count = 0;
    for (int32 Id = 0; Id < Units.Num(); ++Id)
    {
        if (Puzzle.IsLooseOne(Id)) continue;
        const auto* Body = Bodies[Id].Get();
        const FVector Expected = Sole + FVector(0, 0, Puzzle.StackRank(Id)*UnitSize - MeshFloor);
        if (!Body->IsVisible() || Body->GetStaticMesh() != Cell || !Body->GetRelativeLocation().Equals(Expected,.04)
            || Seams[Id]->IsVisible() || Numberlings[Id]->IsVisible()) return false;
        ++Count;
    }
    return Count == ExpectedHeight;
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
            if (Puzzle.IsLooseOne(Id)) return false;
            if (Bodies[Id]->GetStaticMesh() == SoloCell.Get() &&
                (!Seams[Id]->IsVisible() || !Bodies[Id]->GetRelativeLocation().Equals(GroundedCell, .01))) return false;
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
    if (CanChooseSide() && Puzzle.ChooseOtherSide()) SaveProgress();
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
        SaveProgress();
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

FVector ACoastNumberEncounter::StudyArmPoint(float SideCm, float ForwardCm, float HeightCm) const
{
    // The hand-on-hip arm is on the lever side. Interchange may orient the imported
    // horizontal axes differently, so recover its side from the actual imported arm.
    const FVector Center = ThreeFeatures->GetRelativeRotation().RotateVector(
        ThreeLeverArm->GetStaticMesh()->GetBoundingBox().GetCenter());
    return ThreeFeatures->GetRelativeLocation() + FVector(FMath::Sign(Center.X) * SideCm, ForwardCm, HeightCm);
}

void ACoastNumberEncounter::PoseLeverArm(const FVector& Hand, const FVector& Joint, const FVector& RestHand)
{
    const FVector RestSpan = RestHand - Joint;
    const FVector Span = Hand - Joint;
    const double Stretch = Span.Size() / RestSpan.Size();
    const FQuat Swing = FQuat::FindBetweenNormals(RestSpan.GetSafeNormal(), Span.GetSafeNormal());
    const FVector Origin = Joint - Swing.RotateVector((Joint - ThreeFeatures->GetRelativeLocation()) * Stretch);
    ThreeLeverArm->SetRelativeLocationAndRotation(Origin, Swing * ThreeFeatures->GetRelativeRotation().Quaternion());
    ThreeLeverArm->SetRelativeScale3D(FVector(Stretch));
}

void ACoastNumberEncounter::AnimateReach(float Progress)
{
    const float Extend = FMath::SmoothStep(0.0f, 0.40f, Progress);
    const float Pull = FMath::SmoothStep(0.40f, 0.70f, Progress);
    const float Withdraw = FMath::SmoothStep(0.74f, 1.0f, Progress);
    LeverPivot->SetRelativeRotation(FRotator(32.0f * Pull, 0, 0));

    const FVector Grip = LeverAnchor + LeverPivot->GetRelativeRotation().RotateVector(FVector(-26, 0, 0));
    const bool bStudy = ThreeFeatures->IsVisible();
    const FVector Joint = bStudy ? StudyArmPoint(36.7f, -.6f, 185.f) : Shoulder;
    const FVector RestHand = bStudy ? StudyArmPoint(46.8f, -20.9f, 143.4f) : Shoulder;
    const float Amount = Extend * (1.f - Withdraw);
    FVector Hand = FMath::Lerp(RestHand, Grip, Amount);
    if (bStudy)
    {
        // Swing the arm around its shoulder at its changing reach length. A straight
        // interpolation would shrink the bent arm as its palm passed the shoulder.
        const FVector Rest = RestHand - Joint, Target = Grip - Joint;
        const FQuat Arc = FQuat::FindBetweenNormals(Rest.GetSafeNormal(), Target.GetSafeNormal());
        const FQuat Swing = FQuat::Slerp(FQuat::Identity, Arc, Amount);
        Hand = Joint + Swing.RotateVector(Rest.GetSafeNormal()) * FMath::Lerp(Rest.Size(), Target.Size(), Amount);
    }
    const FVector Span = Hand - Joint;
    ReachArm->SetVisibility(!bStudy && Span.SizeSquared() > 1.0f);
    // The capture contact anchor follows the middle of the authored palm. Only the
    // fallback needs a separate sphere, which would double the hand on the real mesh.
    if (bStudy) ReachHand->SetStaticMesh(nullptr);
    ReachHand->SetVisibility(Progress > 0.0f && Progress < 1.0f);
    ReachHand->SetRelativeLocation(Hand);
    if (bStudy)
    {
        // Her eyes find the grip before the hand moves, then settle back as she releases it.
        const float Look = FMath::SmoothStep(0.f, .17f, Progress) * (1.f - FMath::SmoothStep(.76f, 1.f, Progress));
        ThreePupils->SetRelativeLocation(ThreeFeatures->GetRelativeRotation().UnrotateVector(FVector(6.2, .4, -1.25)) * Look);
        PoseLeverArm(Hand, Joint, RestHand);
    }
    else if (!Span.IsNearlyZero())
    {
        ReachArm->SetRelativeLocation((Joint + Hand) * .5f);
        ReachArm->SetRelativeRotation(FRotationMatrix::MakeFromZ(Span).Rotator());
        ReachArm->SetRelativeScale3D(FVector(.08, .08, Span.Size() / 100.));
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
        PoseStudy(MoveProgress);
    }
    if (MoveProgress >= 1.0f)
    {
        bOperatingLever = false;
        SaveProgress();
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
    PoseStudy(1.f);
    const bool bShowGroup = Puzzle.StackHeight == 2 ? TwoFeatures->IsVisible() :
        Puzzle.StackHeight == 3 && ThreeFeatures->IsVisible();
    const FLinearColor StackColor = Puzzle.StackHeight == 1 ? Red :
        (Puzzle.StackHeight == 2 ? Orange : Yellow);
    for (int32 Index = 0; Index < Units.Num(); ++Index)
    {
        const int Rank = Puzzle.StackRank(Index);
        const bool bInStack = Rank < Puzzle.StackHeight;
        const bool bOne = Puzzle.IsLooseOne(Index);
        if ((!bHasReviewedOne || !bOne) && !(bInStack && bShowGroup))
            SetColor(bHasReviewedOne ? Bodies[Index].Get() : Units[Index].Get(), bInStack ? StackColor : Red);
        UTextRenderComponent* Numeral = Numberlings[Index];
        Numeral->SetRelativeLocation(GetUnitPosition(Index) + FVector(0, -41, UnitSize * 0.5f + 19));
        Numeral->SetText(FText::AsNumber(bInStack ? Puzzle.StackHeight : 1));
        Numeral->SetVisibility(Rank >= Puzzle.StackHeight - 1 && !(bHasReviewedOne && bOne) && !(bInStack && bShowGroup));
    }

    const FLinearColor LampColor = Puzzle.bFerryCalled ? FLinearColor(FColor(249, 173, 77)) :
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
    if (ReachHand->GetStaticMesh()) SetColor(ReachHand, Yellow);
    SetColor(Lantern, LampColor);
    if (auto* Lens = Cast<UMaterialInstanceDynamic>(Lantern->GetMaterial(0)))
        Lens->SetScalarParameterValue(TEXT("Glow"), Puzzle.bLanternReached ? .72f : 0.f);
    SetColor(SignalArm, Puzzle.bFerryCalled ? SeaGreen : Red);
    Glow->SetLightColor(LampColor);
    Glow->SetIntensity(Puzzle.bLanternReached ? 55.0f : 0.0f);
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
