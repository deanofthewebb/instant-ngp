#include "CoastNumberEncounter.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"

namespace
{
enum EPart { Face, Number, LeftArm, RightArm, Feet, Pupils, PartCount };
constexpr const TCHAR* PartNames[] = { TEXT("SignalFace"), TEXT("SignalNumber"), TEXT("ArmNeg"),
    TEXT("ArmPos"), TEXT("Feet"), TEXT("SignalPupils") };
}

void ACoastNumberEncounter::LoadTransferParts()
{
    if (!bHasReviewedOne || !TwoCell || !ThreeCell) return;
    // Each mesh is a disjoint set of triangles from the original Face03 / Study01
    // export. Reuse the dock limb pivots and keep the eyes separate from the 2.
    for (const TCHAR* Role : {TEXT("One"), TEXT("Two")})
    {
        for (int32 Index = 0; Index < PartCount; ++Index)
        {
            if (Index == Pupils && FCString::Strcmp(Role, TEXT("One")) == 0)
            {
                TransferParts.Add(nullptr);
                continue;
            }
            const FString Name = FString::Printf(TEXT("SM_Coast%s_Dock_%s"), Role, PartNames[Index]);
            const FString Package = FString::Printf(TEXT("/Game/Coast/Characters/%s/%s"), Role, *Name);
            UStaticMesh* Mesh = FPackageName::DoesPackageExist(Package) ?
                LoadObject<UStaticMesh>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
            if (!Mesh) return;
            auto* Part = NewObject<UStaticMeshComponent>(this, FName(*Name));
            Part->SetupAttachment(GetRootComponent());
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetStaticMesh(Mesh);
            Part->SetVisibility(false);
            Part->RegisterComponent();
            TransferParts.Add(Part);
        }
    }
    bHasTransferParts = true;
}

void ACoastNumberEncounter::PoseTransferParts(bool bShow, float Progress)
{
    if (!bHasTransferParts) return;
    if (!bShow)
    {
        for (const auto& Part : TransferParts)
            if (Part && Part->IsVisible()) Part->SetVisibility(false);
        return;
    }
    const auto& Pair = Previous.StackHeight == 2 ? Previous : Puzzle;
    const int32 LooseId = 3 - Pair.PartnerId;
    Features[LooseId]->SetVisibility(false);
    TwoFeatures->SetVisibility(false);
    const FVector Solo = Bodies[LooseId]->GetRelativeLocation() +
        FVector::UpVector * SoloCell->GetBoundingBox().GetCenter().Z;
    const FVector PairBase = Bodies[0]->GetRelativeLocation() + FVector::UpVector * TwoCell->GetBoundingBox().GetCenter().Z;
    const FVector Delta = Solo - PairBase;
    const float Separation = FMath::Max(FMath::Abs(Delta.X), FMath::Abs(Delta.Y));
    const float Room = FMath::SmoothStep(67.f, 105.f, Separation);
    // One's farther hand spans 56.8 cm from her center. Fully tuck it until
    // that hand clears the other 40 cm half-cell.
    const float ArmRoom = FMath::SmoothStep(98.f, 122.f, Separation);
    const float PairFloor = Units[0]->GetRelativeLocation().Z - FCoastNumberPuzzle::CellSize / 2.f;

    // Both expressions stay registered to their own material surfaces. Numerals
    // tuck into their cells before the top block can cross through the 2.
    for (int32 Role = 0; Role < 2; ++Role)
    {
        const bool bOne = Role == 0;
        const FVector Lower = bOne ? Solo : PairBase;
        const FVector Upper = bOne ? Solo : PairBase + FVector::UpVector * FCoastNumberPuzzle::CellSize;
        const FRotator Facing = Bodies[bOne ? LooseId : 0]->GetRelativeRotation();
        const float Half = FCoastNumberPuzzle::CellSize / 2.f;
        const FVector FootHinge = Lower - FVector::UpVector * Half;
        const float FootLength = -TransferParts[Role * PartCount + Feet]->GetStaticMesh()->GetBoundingBox().Min.Z;
        // Allow for the raised pad on a return trip. The original feet always
        // fit the offset already provided by their own body pose.
        const float LooseAnchor = Units[LooseId]->GetRelativeLocation().Z;
        const float LooseRoom = Solo.Z - LooseAnchor +
            FMath::Max(0.f, float(LooseAnchor - Half - FCoastNumberPuzzle::ContactHeight));
        const float FeetScale = bOne ? Room * FMath::Clamp(LooseRoom / FootLength, 0.f, 1.f) :
            FMath::Clamp(float((FootHinge.Z - PairFloor) / FootLength), 0.f, 1.f);
        const float FaceScale = FMath::Lerp(.86f, 1.f, Room);
        for (int32 Index = 0; Index < PartCount; ++Index)
        {
            auto* Part = TransferParts[Role * PartCount + Index].Get();
            if (!Part) continue;
            FVector Pivot = Upper;
            FVector Scale(1., 1., FaceScale);
            if (Index == Feet)
            {
                Pivot = FootHinge;
                Scale.Z = FeetScale;
            }
            else if (Index == LeftArm || Index == RightArm)
            {
                Pivot = Lower;
                const float Reach = -Part->GetStaticMesh()->GetBoundingBox().Min.Z;
                const float Free = bOne ? FMath::Min(Half + LooseRoom, Half + ArmRoom * Reach) : float(Lower.Z - PairFloor);
                Scale.Z = FMath::Clamp(Free / Reach, 0.f, 1.f);
            }
            else if (Index == Number)
            {
                Scale = FVector(Room);
                // Fold toward the top of its own cube, preserving its original pivot at full extension.
                Pivot.Z += Half * (1.f - Room);
            }
            else if (Index == Pupils)
            {
                const float Look = 4.f * Progress * (1.f - Progress);
                Pivot.X += 1.6f * Look * FMath::Clamp(float(Delta.X / 115.f), -1.f, 1.f);
                Pivot.Z += .9f * Look * FMath::Clamp(float(Delta.Z / FCoastNumberPuzzle::CellSize), 0.f, 1.f);
            }
            Part->SetRelativeLocationAndRotation(Pivot, Facing);
            Part->SetRelativeScale3D(Scale);
            Part->SetVisibility(Scale.Z > 0.f);
        }
    }
}
