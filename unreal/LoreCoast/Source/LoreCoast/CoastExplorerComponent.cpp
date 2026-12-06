#include "CoastExplorerComponent.h"
#include "CoastCrewFilm.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/DefaultValueHelper.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

UCoastExplorerComponent::UCoastExplorerComponent()
{
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetGenerateOverlapEvents(false);
    SetVisibility(false);
}

FString UCoastExplorerComponent::RoleDataDirectory()
{
#if PLATFORM_IOS
    return FPaths::ProjectContentDir() / TEXT("PrivateRoleData");
#else
    return FPaths::ProjectSavedDir() / TEXT("PrivateExplorer");
#endif
}

bool UCoastExplorerComponent::IsRequested()
{
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    const TCHAR* Cmd = FCommandLine::Get();
    return !LoreCoastCrewFilm::IsRequested() && FParse::Param(Cmd, TEXT("LoreCoastExplorer")) &&
        !FParse::Param(Cmd, TEXT("LoreCoastRecord")) &&
        !FParse::Param(Cmd, TEXT("LoreCoastReview")) &&
        !FParse::Param(Cmd, TEXT("LoreCoastCrewReview")) && !FParse::Param(Cmd, TEXT("LoreCoastAlbumReview"));
#elif PLATFORM_IOS && UE_BUILD_DEVELOPMENT
    // Only the isolated local package includes this UFS marker and content plugin.
    return IFileManager::Get().FileExists(*(RoleDataDirectory() / TEXT("roles-v1.txt")));
#else
    return false;
#endif
}

bool UCoastExplorerComponent::LoadRole(FName RoleKey)
{
    if (HasRole() && LoadedRole == RoleKey) return true;
    SetVisibility(false);
    Walk = nullptr;
    LoadedRole = NAME_None;
    bWalking = false;
    FacingYaw.Reset();
    TurnRate = 0.;
    Cycle = 0.f;
    Bob.Bind(nullptr);
    SetSkeletalMeshAsset(nullptr);
    if (!IsRequested()) return false;

    FString Role;
    if (RoleKey == FName(TEXT("Explorer"))) Role = TEXT("Explorer");
    else if (RoleKey == FName(TEXT("Sibling"))) Role = TEXT("Sibling");
    else return false;

    const FString File = RoleDataDirectory() / (Role + TEXT(".txt"));
    TArray<FString> Paths;
    const FString Root = TEXT("/LocalExplorer/") + Role + TEXT("/");
    if (!FFileHelper::LoadFileToStringArray(Paths, *File) || Paths.Num() != 3 ||
        !Paths[0].StartsWith(Root) || !Paths[1].StartsWith(Root)) return false;
    if (!FDefaultValueHelper::ParseFloat(Paths[2], StrideCm) || !FMath::IsFinite(StrideCm) ||
        StrideCm < 5.f || StrideCm > 300.f) return false;
    USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *Paths[0]);
    UAnimSequence* Clip = LoadObject<UAnimSequence>(nullptr, *Paths[1]);
    if (!Mesh || !Clip || !Mesh->GetSkeleton() || Clip->GetSkeleton() != Mesh->GetSkeleton() ||
        Clip->GetPlayLength() <= 0.f) return false;

    LoadedRole = RoleKey;
    bReportedMovement = false;
    Walk = Clip;
    SetSkeletalMeshAsset(Mesh);
    Bob.Bind(Mesh);
    SetAnimationMode(EAnimationMode::AnimationSingleNode);
    PlayAnimation(Clip, true);
    Stop();
    SetPosition(0.f, false);
    SetVisibility(true);
    SetComponentTickEnabled(true);
    UE_LOG(LogTemp, Display, TEXT("Local explorer role %s ready on %s: %d bones, %.3fs walk"),
        *Role, *GetNameSafe(GetOwner()), Mesh->GetRefSkeleton().GetNum(), Clip->GetPlayLength());
    return true;
}

void UCoastExplorerComponent::MoveBy(const FVector2D& WorldDelta)
{
    if (!HasRole() || WorldDelta.IsNearlyZero()) return;
    bWalking = true;
    LastMove = GetWorld()->GetTimeSeconds();
    FacingYaw = FVector(WorldDelta.X, WorldDelta.Y, 0).Rotation().Yaw - 90.;
    // One full stride covers twice the distance between the planted feet.
    Cycle = FMath::Fmod(Cycle + static_cast<float>(WorldDelta.Size()) / StrideCm, 1.f);
    SetPosition(Cycle * Walk->GetPlayLength(), false);
    if (!bReportedMovement)
    {
        UE_LOG(LogTemp, Display, TEXT("Local explorer role %s walking on %s"), *LoadedRole.ToString(),
            *GetNameSafe(GetOwner()));
        bReportedMovement = true;
    }
}

void UCoastExplorerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
    if (FacingYaw.IsSet())
    {
        double Yaw = GetComponentRotation().Yaw;
        const double Target = Yaw + FMath::FindDeltaAngleDegrees(Yaw, FacingYaw.GetValue());
        // Approach the new travel direction around the short arc. Keeping angular
        // velocity between ticks lets the torso ease through a change of heading.
        FMath::SpringDamper(Yaw, TurnRate, Target, 0., DeltaTime, 2.15f, 1.f);
        if (FMath::Abs(Target - Yaw) < .12 && FMath::Abs(TurnRate) < 1.)
        {
            Yaw = Target;
            TurnRate = 0.;
            FacingYaw.Reset();
        }
        SetWorldRotation(FRotator(0, Yaw, 0));
    }
    if (bWalking && HasRole() && GetWorld()->GetTimeSeconds() - LastMove > .085)
    {
        // The two passing poses are neutral. Settle into whichever is nearer.
        const float Neutral = FMath::RoundToFloat(Cycle * 2.f) * .5f;
        Cycle = FMath::FInterpConstantTo(Cycle, Neutral, DeltaTime, 1.75f);
        SetPosition(Cycle * Walk->GetPlayLength(), false);
        if (FMath::IsNearlyEqual(Cycle, Neutral)) bWalking = false;
    }
    if (Bob.HeadIndex != INDEX_NONE)
        Bob.Advance(GetComponentRotation().Yaw, DeltaTime);
    Super::TickComponent(DeltaTime, TickType, Tick);
}


void UCoastExplorerComponent::FinalizeBoneTransform()
{
    TArray<FTransform>& Pose = GetEditableComponentSpaceTransforms();
    if (Pose.IsValidIndex(Bob.HeadIndex))
        Bob.Evaluate(Pose[Bob.HeadIndex], [&Pose](int32 Index, const FTransform& Link, const FTransform&)
        {
            Pose[Index] = Link;
        });
    Super::FinalizeBoneTransform();
}
