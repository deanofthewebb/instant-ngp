#include "CoastFiveGreeting.h"
#include "CoastCrewDock.h"
#include "Components/StaticMeshComponent.h"

void ACoastCrewDock::TickFiveGreeting(float Seconds)
{
    if (FiveGreetingAge < 0.f) return;
    if (!ShowingFive() || !InDock() || !FiveGlove->GetStaticMesh())
    {
        FiveGlove->SetRelativeTransform(FTransform::Identity);
        FiveGreetingAge = -1.f;
        return;
    }
    // Wait until the five physical cell actors finish stacking and the face is visible.
    if (Travel < 1.f) return;
    FiveGreetingAge += Seconds;
    if (FiveGreetingAge >= FCoastFiveGreeting::End)
    {
        FiveGlove->SetRelativeTransform(FTransform::Identity);
        FiveGreetingAge = -1.f;
        return;
    }
    const auto Pose = FCoastFiveGreeting::At(FiveGreetingAge);
    const FQuat Roll(FVector::YAxisVector, FMath::DegreesToRadians(Pose.Roll));
    const FQuat Turn(FVector::ZAxisVector, FMath::DegreesToRadians(Pose.Turn));
    const FQuat Rotation = Turn*Roll;
    // The raised arm in build_five.py ends at (0.78, -0.26, 3.50) Blender metres.
    // Interchange maps that joint to local UE centimetres. Its origin stays planted
    // while the complete authored palm, five digits and star turn around it together.
    const FVector Cuff(78.,26.,350.);
    FiveGlove->SetRelativeLocationAndRotation(Cuff-Rotation.RotateVector(Cuff), Rotation);
}
