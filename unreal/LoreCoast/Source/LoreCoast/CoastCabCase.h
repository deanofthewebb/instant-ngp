#pragma once

#include "CoreMinimal.h"
#include "CoastCabPacking.h"
#include "GameFramework/Actor.h"
#include "CoastCabCase.generated.h"

class ACoastCrewDock;
class APlayerController;
class SWidget;
class UStaticMesh;
class UStaticMeshComponent;
class UCameraComponent;
class UAudioComponent;

UCLASS()
class LORECOAST_API ACoastCabCase : public AActor
{
    GENERATED_BODY()
public:
    ACoastCabCase();
    static bool Open(ACoastCrewDock& Dock, const FString& CrewSlot);
    static bool HasEarnedSix(const FString& CrewSlot);
    virtual void Tick(float Seconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    friend struct FCoastCabCaseReview;
    using EAction = FCoastCabPacking::EAction;
    void BuildStage();
    void AddControls();
    void PlayCaseSound(EAction Action);
    void Act(EAction Action);
    void Leave();
    void Board();
    void Save();
    void Load();
    void StartMove(bool Instant);
    void Pose(float Alpha);
    bool InCase() const;
    FVector Destination(int Id) const;
    FText Prompt() const;
    FCoastCabPacking State;
    FString Slot;
    TWeakObjectPtr<ACoastCrewDock> ReturnDock;
    TWeakObjectPtr<APlayerController> Driver;
    TSharedPtr<SWidget> Controls;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> CaseSound;
    UPROPERTY() TObjectPtr<USceneComponent> Shelters;
    UPROPERTY() TObjectPtr<USceneComponent> Table;
    UPROPERTY() TObjectPtr<USceneComponent> Lid;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Latch;
    UPROPERTY() TObjectPtr<USceneComponent> FiveFace;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> OneFace;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BracedFace;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> LetterArt;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SixFace;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Letters;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cells;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pads;
    UPROPERTY() TObjectPtr<UStaticMesh> SixCell;
    UPROPERTY() TObjectPtr<UStaticMesh> FiveCell;
    UPROPERTY() TObjectPtr<UStaticMesh> OneCell;
    FRotator Facing = FRotator::ZeroRotator;
    FVector FromCells[6]{}, ActualCells[6]{}, FromLetters[3]{};
    float TiltDegrees = 0.f, FromTilt = 0.f;
    bool bDisplayedSix = false, bFromSix = false;
    float FromLid = 0.f, LidDegrees = 0.f, Motion = 1.f;
    bool bReadOnly = false, bSaveFailed = false;
    FText Notice;
};
