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
    if (!bHasReviewedOne || !TwoCell) return;
    // A traveler and its anchor need independent transforms in the opening.
    // Give the second One five instances of the same meshes, with no extra asset loads.
    for (int32 Slot = 0; Slot < 3; ++Slot)
    {
        const bool bTwo = Slot == 2;
        if (bTwo && !ThreeCell) return;
        const TCHAR* Role = bTwo ? TEXT("Two") : TEXT("One");
        for (int32 Index = 0; Index < PartCount; ++Index)
        {
            if (Index == Pupils && !bTwo)
            {
                TransferParts.Add(nullptr);
                continue;
            }
            const FString Name = FString::Printf(TEXT("SM_Coast%s_Dock_%s"), Role, PartNames[Index]);
            UStaticMesh* Mesh = nullptr;
            if (Slot == 1)
            {
                Mesh = TransferParts[Index]->GetStaticMesh();
            }
            else
            {
                const FString Package = FString::Printf(TEXT("/Game/Coast/Characters/%s/%s"), Role, *Name);
                if (FPackageName::DoesPackageExist(Package))
                    Mesh = LoadObject<UStaticMesh>(nullptr, *(Package + TEXT(".") + Name));
            }
            if (!Mesh) return;
            const FName InstanceName(Slot == 1 ? Name + TEXT("_OpeningAnchor") : Name);
            auto* Part = NewObject<UStaticMeshComponent>(this, InstanceName);
            Part->SetupAttachment(GetRootComponent());
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetStaticMesh(Mesh);
            Part->SetVisibility(false);
            Part->RegisterComponent();
            TransferParts.Add(Part);
        }
        if (Slot == 1) bHasOpeningParts = true;
    }
    bHasTransferParts = true;
}

void ACoastNumberEncounter::PoseTransferParts(const FCoastNumberPuzzle::FTransferCast& Cast, float Progress)
{
    for (int32 Index = 0; Index < TransferParts.Num(); ++Index)
    {
        const int32 Slot = Index / PartCount;
        if (Cast.AnchorHeight && (Slot == 0 || Slot == Cast.AnchorHeight)) continue;
        auto* Part = TransferParts[Index].Get();
        if (Part && Part->IsVisible()) Part->SetVisibility(false);
    }
    if (!Cast.AnchorHeight) return;
    const int32 LooseId = Cast.TravelerId;
    Features[LooseId]->SetVisibility(false);
    if (Cast.AnchorHeight == 1) Features[0]->SetVisibility(false);
    else TwoFeatures->SetVisibility(false);
    const FVector Solo = Bodies[LooseId]->GetRelativeLocation() +
        FVector::UpVector * SoloCell->GetBoundingBox().GetCenter().Z;
    const FVector PairBase = Bodies[0]->GetRelativeLocation() +
        FVector::UpVector * Bodies[0]->GetStaticMesh()->GetBoundingBox().GetCenter().Z;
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
        const bool bTraveler = Role == 0;
        const bool bOne = bTraveler || Cast.AnchorHeight == 1;
        const int32 Slot = bTraveler ? 0 : Cast.AnchorHeight;
        const FVector Lower = bTraveler ? Solo : PairBase;
        const FVector Upper = bOne ? Lower : Lower + FVector::UpVector * FCoastNumberPuzzle::CellSize;
        const FRotator Facing = Bodies[bTraveler ? LooseId : 0]->GetRelativeRotation();
        const float Half = FCoastNumberPuzzle::CellSize / 2.f;
        const FVector FootHinge = Lower - FVector::UpVector * Half;
        const float FootLength = -TransferParts[Slot * PartCount + Feet]->GetStaticMesh()->GetBoundingBox().Min.Z;
        // Allow for the raised pad on a return trip. The original feet always
        // fit the offset already provided by their own body pose.
        const float AnchorZ = Units[bTraveler ? LooseId : 0]->GetRelativeLocation().Z;
        const float LooseRoom = Lower.Z - AnchorZ +
            FMath::Max(0.f, float(AnchorZ - Half - FCoastNumberPuzzle::ContactHeight));
        const float FeetScale = bOne ? Room * FMath::Clamp(LooseRoom / FootLength, 0.f, 1.f) :
            FMath::Clamp(float((FootHinge.Z - PairFloor) / FootLength), 0.f, 1.f);
        const float FaceScale = FMath::Lerp(.86f, 1.f, Room);
        for (int32 Index = 0; Index < PartCount; ++Index)
        {
            auto* Part = TransferParts[Slot * PartCount + Index].Get();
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
