#include "CoastBobMotion.h"

#include "Engine/SkeletalMesh.h"

void FCoastBobMotion::Bind(const USkeletalMesh* Mesh)
{
    *this = FCoastBobMotion{};
    if (!Mesh) return;
    const FReferenceSkeleton& Rig = Mesh->GetRefSkeleton();
    const TArray<FTransform>& Rest = Rig.GetRefBonePose();
    const int32 Head = Rig.FindBoneIndex(TEXT("Head"));
    if (Head == INDEX_NONE) return;
    static const FName Names[3][2] = {
        {TEXT("BobPosX"), TEXT("BobPosXTip")},
        {TEXT("BobNegX"), TEXT("BobNegXTip")},
        {TEXT("BobBack"), TEXT("BobBackTip")}
    };
    for (int32 Section = 0; Section < 3; ++Section)
    {
        int32 Parent = Head;
        for (int32 Depth = 0; Depth < 2; ++Depth)
        {
            const int32 Index = Rig.FindBoneIndex(Names[Section][Depth]);
            if (Index == INDEX_NONE || Rig.GetParentIndex(Index) != Parent) return;
            Chains[Section][Depth] = {Index, Rest[Index]};
            Parent = Index;
        }
    }
    for (int32 Bone = Head; Bone != INDEX_NONE; Bone = Rig.GetParentIndex(Bone))
        ReferenceHead = Rest[Bone].GetRotation() * ReferenceHead;
    HeadIndex = Head;
}

void FCoastBobMotion::Advance(double HeadYaw, double Seconds)
{
    if (HeadIndex == INDEX_NONE) return;
    const double Delta = PreviousYaw ? FMath::FindDeltaAngleDegrees(PreviousYaw.GetValue(), HeadYaw) : 0.;
    PreviousYaw = HeadYaw;
    if (Seconds <= 0.) return;
    // A cut, teleport or paused debugger starts a fresh rest pose.
    if (Seconds > .25 || FMath::Abs(Delta) > 95.)
    {
        Lag = Velocity = 0.;
        return;
    }
    // Carry the hair's old world heading into the new head frame. Equal substeps
    // keep a dropped mobile frame from imparting a single oversized impulse.
    const int32 Steps = FMath::Max(1, FMath::CeilToInt(Seconds * 90.));
    for (int32 Step = 0; Step < Steps; ++Step)
    {
        Lag = FMath::Clamp(Lag - Delta / Steps, -38., 38.);
        FMath::SpringDamper(Lag, Velocity, 0., 0., Seconds / Steps, 2.15, .64);
    }
}

void FCoastBobMotion::Evaluate(const FTransform& Head,
    TFunctionRef<void(int32, const FTransform&, const FTransform&)> Write) const
{
    if (HeadIndex == INDEX_NONE) return;
    const FQuat Basis = Head.GetRotation() * ReferenceHead.Inverse();
    for (int32 Section = 0; Section < 3; ++Section)
    {
        const double Side = Section == 0 ? 1. : Section == 1 ? -1. : 0.;
        const double Trailing = FMath::Clamp(-Side * Lag, -26., 26.);
        // The trailing curtain sweeps back and away from the cheek. The leading
        // curtain moves forward less because the cheek supports it.
        const double Back = Trailing * (Trailing > 0. ? .78 : .21);
        const double Out = Side == 0. ? Lag * .32 : Side * FMath::Abs(Trailing) * .33;
        FTransform Parent = Head;
        for (int32 Depth = 0; Depth < 2; ++Depth)
        {
            FTransform Link = Chains[Section][Depth].Rest * Parent;
            const double Flex = Depth == 0 ? .88 : .97;
            const FQuat Bend = FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-Back * Flex)) *
                FQuat(FVector::RightVector, FMath::DegreesToRadians(-Out * Flex));
            Link.SetRotation((Basis * Bend * Basis.Inverse() * Link.GetRotation()).GetNormalized());
            Write(Chains[Section][Depth].Index, Link, Parent);
            Parent = Link;
        }
    }
}
