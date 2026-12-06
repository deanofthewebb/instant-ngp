#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CoastPlayerController.generated.h"

class ACoastNumberEncounter;
class ACoastCrewDock;
class ACoastRoleSession;
class SCoastCrewAlbum;
class SWidget;

UCLASS()
class LORECOAST_API ACoastPlayerController : public APlayerController
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void SetupInputComponent() override;
    virtual void FlushPressedKeys() override;
    virtual bool ShouldFlushKeysWhenViewportFocusChanges() const override { return true; }
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    friend struct FCoastAlbumReview;
    ACoastNumberEncounter* FindNearbyEncounter();
    void Join();
    void Split();
    void UseSignal();
    void SwitchGroup();
    void AddPierControls();
    void ReturnToSignal();
    void SkipAnswer();
    bool IsCutVisible() const;
    bool HasPierView() const;
    void TouchStarted(ETouchIndex::Type Finger, FVector Location);
    void TouchMoved(ETouchIndex::Type Finger, FVector Location);
    void TouchEnded(ETouchIndex::Type Finger, FVector Location);
    void CancelCameraTouch();
    void AddCrewAlbumEntrance();
    bool CanOpenCrewAlbum();
    void OpenCrewAlbum();
    void CloseCrewAlbum();
    void DismissCrewAlbum(bool RestoreInput);

    TOptional<ETouchIndex::Type> CameraFinger;
    FVector2D TouchAnchor = FVector2D::ZeroVector;
    FVector2D PreviousTouch = FVector2D::ZeroVector;
    FVector2D HeldTravel = FVector2D::ZeroVector;

    TWeakObjectPtr<ACoastNumberEncounter> Encounter;
    TSharedPtr<SWidget> PierControls;
    TWeakObjectPtr<ACoastCrewDock> AlbumDock;
    TWeakObjectPtr<ACoastRoleSession> AlbumRole;
    TSharedPtr<SWidget> AlbumEntrance;
    TSharedPtr<SCoastCrewAlbum> CrewAlbum;
    TWeakPtr<SWidget> PreviousAlbumFocus;
    bool bAlbumOwnsPause = false;
    bool bAlbumInputSuppressed = false;
    bool bAlbumPreviousCursor = false;
};
