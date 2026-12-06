#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoastNumberPuzzle.h"
#include "CoastNumberEncounter.generated.h"

class UMaterialInterface;
class USceneComponent;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class LORECOAST_API ACoastNumberEncounter : public AActor
{
    GENERATED_BODY()

public:
    ACoastNumberEncounter();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    void Join();
    void Split();
    void Reach();
    void SwitchGroup();
    void ChooseOtherSide();
    void Place();
    bool IsSignalSolved() const { return Puzzle.bFerryCalled && MoveProgress >= 1.f; }
    bool IsChangingShape() const { return MoveProgress < 1.f; }
    bool CanReach() const;
    bool CanSwitchGroup() const;
    bool CanChooseSide() const;
    bool CanPlace() const;
    bool CanJoin() const;
    bool CanSplit() const;
    FText GetObjective() const;
    FVector DockedOneOrigin() const;
    void SetOneSignalTurn(float Amount);
    bool HasStudyGroupPose(int32 ExpectedHeight) const;
    bool HasReviewedOnePose(int32 ExpectedLooseOnes) const;

private:
    FVector GetUnitPosition(int32 Index) const;
    void StartMove();
    void LoadProgress();
    void SaveProgress() const;
    bool bSaveProgress = false;
    FString SaveSlot;
    void LoadReviewedOne();
    void LoadGroupStudies();
    void LoadTransferParts();
    void PoseTransferParts(const FCoastNumberPuzzle::FTransferCast& Cast, float Progress);
    void PoseStudy(float Progress);
    void PoseUnit(int32 Index, FCoastNumberPuzzle::FVisualPose Pose, UStaticMesh* StudyCell,
        float StudyWeight, float SoleHeight);
    FVector StudyArmPoint(float SideCm, float ForwardCm, float HeightCm) const;
    void PoseLeverArm(const FVector& Hand, const FVector& Shoulder, const FVector& RestHand);
    void AnimateReach(float Progress);
    void ShowResult();
    void SetColor(UStaticMeshComponent* Mesh, FLinearColor Color);

    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Units;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bodies;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Features;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Seams;
    UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> Numberlings;
    UPROPERTY() TObjectPtr<UStaticMesh> SoloCell;
    UPROPERTY() TObjectPtr<UStaticMesh> TwoCell;
    UPROPERTY() TObjectPtr<UStaticMesh> ThreeCell;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> TwoFeatures;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ThreeFeatures;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ThreeLeverArm;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ThreePupils;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> TransferParts;
    bool bHasOpeningParts = false;
    bool bHasTransferParts = false;
    bool bHasReviewedOne = false;
    FRotator AisleFacing = FRotator::ZeroRotator;
    FVector LookOffset = FVector::ZeroVector;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> DoubleContact;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SingleContact;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Lantern;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LampHousing;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LampBezel;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SignalArm;
    UPROPERTY() TObjectPtr<USceneComponent> LeverPivot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LeverGrip;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ReachArm;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ReachHand;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> StationDots;
    UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
    UPROPERTY() TObjectPtr<UMaterialInterface> ColorMaterial;

    FCoastNumberPuzzle Puzzle;
    FCoastNumberPuzzle Previous;
    bool bOperatingLever = false;
    float MoveProgress = 1.0f;
};
