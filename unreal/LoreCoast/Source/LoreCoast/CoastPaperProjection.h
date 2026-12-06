#pragma once

#include "CoreMinimal.h"

class UDynamicMeshComponent;
class UPointLightComponent;
class UStaticMeshComponent;

// Projects the actual folded sheets onto the front rectangle of the theatre
// screen. Its fixed, small mesh updates positions only while the paper moves.
struct FCoastPaperProjection
{
    void Initialize(UPointLightComponent* Light, UStaticMeshComponent* Screen,
        UDynamicMeshComponent* Surface, UDynamicMeshComponent* Hull,
        const TArray<TObjectPtr<UDynamicMeshComponent>>& Folds);
    void Update();
    bool HasTwoLitWindows() const;
    bool HasIntersection() const { return bIntersects; }
    FVector CenterOnScreen() const;

private:
    struct FTriangle { int Part; FVector Corner[3]; };
    // Clipping a triangle to a rectangle yields up to seven corners.
    struct FPolygon { int Count=0; FVector2D Corners[8]{}; };
    static void Clip(FPolygon& Polygon,int Axis,double Edge,bool KeepGreater);
    bool Project(FVector SourceLocal,FVector2D& Result) const;
    bool Covered(const FVector2D& Point) const;

    TWeakObjectPtr<UPointLightComponent> Emitter;
    TWeakObjectPtr<UStaticMeshComponent> ScreenPart;
    TWeakObjectPtr<UDynamicMeshComponent> Output;
    TArray<TWeakObjectPtr<UDynamicMeshComponent>> Parts;
    TArray<FTriangle> Triangles;
    TArray<FPolygon> LastProjection;
    TArray<FTransform> LastParts;
    FBox LocalBounds{ForceInit};
    FBox2D InkBounds{ForceInit};
    FTransform ScreenPose;
    FVector LampOnScreen=FVector::ZeroVector;
    bool bIntersects=false;
};
