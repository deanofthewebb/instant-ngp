#pragma once

#include "CoreMinimal.h"
#include "CoastRoleProgress.h"
#include "CoastBobMotion.h"
#include "GameFramework/Actor.h"
#include "CoastRoleSession.generated.h"

class ACoastCrewDock;
class ACoastNumberEncounter;
class ACoastViewPawn;
class APlayerController;
class SWidget;
class UCameraComponent;
class UCoastExplorerComponent;
class UDynamicMeshComponent;

/** Single-player companion and both entrances to the same ferry mission. */
UCLASS()
class LORECOAST_API ACoastRoleSession : public AActor
{
    GENERATED_BODY()

public:
    ACoastRoleSession();
    static bool ShouldStart(const UWorld& World);
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    ECoastSibling ActiveRole() const { return Story.Lead; }
    ECoastSibling RoleAtStart() const { return Story.Origin; }
    bool IsChoosing() const { return Story.Chapter == FCoastRoleProgress::EChapter::Choose; }
    bool CanOpenCrewAlbum() const;
    bool HasMetSibling() const { return Story.Chapter == FCoastRoleProgress::EChapter::Together; }

private:
    friend struct FCoastAlbumReview;
    friend struct FCoastCameraReview;
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    bool bCameraReviewRunning = false;
#endif
    static constexpr double RadioInsertSeconds = .90;
    static FName RoleKey(ECoastSibling Sibling);
    void LoadDisplayNames();
    FText RoleDisplayName(ECoastSibling Sibling) const;
    bool AtMission() const;
    bool EarnedFive() const;
    bool DuringCut() const;
    void Choose(ECoastSibling Sibling);
    void Advance();
    void Handover();
    void FinishHandover(bool SkipPortrait = false);
    void Ask();
    void Stay();
    void Revisit();
    void RememberPlace();
    void Suspend();
    void ShowChapter(bool TravelToEntrance);
    void ApplyRoles();
    void BeginPortrait(ECoastSibling Role, bool HoldForReview, double ReturnBy);
    void UpdatePortrait();
    void FinishPortrait();
    void TurnTowardFerry(double Age);
    void BindPortraitReview();
    bool PoseWithRecorder(UCoastExplorerComponent& Performer, const FVector& ScreenRight);
    bool InPortrait() const { return PortraitView.IsValid(); }
    void BuildPaperBoat();
    void PlayHarbourSound(bool Water);
    void AddControls();
    FText Heading() const;
    FText StoryLine() const;
    FText Hint() const;
    FString StorySlot;
    void LoadProgress();
    void SaveProgress();

    FCoastRoleProgress Story;
    TWeakObjectPtr<APlayerController> Driver;
    TWeakObjectPtr<ACoastViewPawn> Player;
    TWeakObjectPtr<ACoastCrewDock> Dock;
    TWeakObjectPtr<ACoastNumberEncounter> Signal;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UCoastExplorerComponent> Companion;
    UPROPERTY(Transient) TObjectPtr<UCoastExplorerComponent> StagedPerformer;
    UPROPERTY(Transient) TObjectPtr<class UPoseableMeshComponent> ListeningPose;
    UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> PortraitBounce;
    TWeakObjectPtr<AActor> PortraitView;
    FTransform PreviousLens, PreviousBoat;
    FCoastBobMotion PortraitBob;
    FTransform ListeningHead, ListeningHeadParent;
    double LastListeningAge = 0.;
    FVector PortraitEye, PortraitAim, PortraitForward;
    float PreviousFOV = 0.f;
    double PortraitStarted = 0., PortraitDeadline = 0., HandoffStarted = 0.;
    ECoastSibling PortraitRole = ECoastSibling::Explorer;
    bool bPortraitHeld = false;
    bool bStagedPortrait = false;
    UPROPERTY() TObjectPtr<USceneComponent> Boat;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Hull;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Recorder;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Handset;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Bands;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Flaps;
    UPROPERTY() TObjectPtr<class UAudioComponent> Bell;
    TSharedPtr<SWidget> Panel;
    FText Response;
    FText DisplayNames[2];
    float SpeechLeft = 0.f;
    float PaperOpen = 0.f;
    float ChimeTime = -1.f;
    bool bUnreadable = false;
    bool bSaveFailed = false;
    bool bKnewFive = false;
    bool bHandoverAfterQuay = false;
    float SincePositionSave = 0.f;
    float HandoffLeft = 0.f;
    FCoastRoleProgress::FRecord LastSaved{};
};
