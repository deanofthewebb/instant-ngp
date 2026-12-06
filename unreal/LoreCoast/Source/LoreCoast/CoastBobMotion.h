#pragma once

#include "CoreMinimal.h"

class USkeletalMesh;

/** Secondary motion for an optional three-section, two-link bob, driven by the head's turn. */
struct FCoastBobMotion
{
    void Bind(const USkeletalMesh* Mesh);
    void Advance(double HeadYaw, double Seconds);
    void Evaluate(const FTransform& Head, TFunctionRef<void(int32, const FTransform&, const FTransform&)> Write) const;

    int32 HeadIndex = INDEX_NONE;
    double Lag = 0.;

private:
    struct FLink
    {
        int32 Index = INDEX_NONE;
        FTransform Rest;
    };
    FLink Chains[3][2];
    FQuat ReferenceHead = FQuat::Identity;
    TOptional<double> PreviousYaw;
    double Velocity = 0.;
};
