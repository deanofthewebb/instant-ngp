#pragma once

#include "CoreMinimal.h"
#include "CoastSevenPuzzle.h"

class AActor;
class UDynamicMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMeshComponent;
struct FCoastPaperProjection;

// The map room owns the components and its established ferry/lamplight projector.
// This stage supplies the seven moving cell carriers, rail, feet and carriage.
struct FCoastSevenStage
{
    void Build(AActor& Owner, UDynamicMeshComponent* ProjectedShadow);
    void Show(bool bShow);
    bool Update(FCoastSevenPuzzle& Puzzle, USceneComponent& Fold, UPointLightComponent& Lamp,
        FCoastPaperProjection& Projection, float Dt);
    double LastWidthCm() const { return WidthCm; }
    bool HasCast() const { return bCompleteCast; }

private:
    void PositionCast(const FCoastSevenPuzzle& Puzzle, float Dt);
    TWeakObjectPtr<USceneComponent> Root, Carriage, FiveFeatures, TwoFeatures, SevenFeatures;
    TWeakObjectPtr<UDynamicMeshComponent> Shadow;
    TWeakObjectPtr<UMaterialInstanceDynamic> ChartPrint;
    TWeakObjectPtr<USceneComponent> Cells[7];
    TWeakObjectPtr<UStaticMeshComponent> Joined[7], Apart[7], Stops[5], Feet[2];
    FVector From[7]{};
    FVector FiveAtRail = FVector::ZeroVector;
    float MoveAge = 0.f;
    double CurrentY = 0., WidthCm = 0.;
    float Dwell = 0.f;
    int LastPose = -1, PreviousStop = -1, GlowSignature = -1;
    bool bReforming = false, bJoinedSkin = true, bVisible = false, bCompleteCast = false;
};
