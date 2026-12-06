#pragma once

#include "CoreMinimal.h"
#include "CoastRoleProgress.h"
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
    bool HasMetSibling() const { return Story.Chapter == FCoastRoleProgress::EChapter::Together; }
    bool CanOpenCrewAlbum() const;

private:
    static FName RoleKey(ECoastSibling Sibling);
    bool AtMission() const;
    bool EarnedFive() const;
    bool DuringCut() const;
    void Choose(ECoastSibling Sibling);
    void Advance();
    void Handover();
    void FinishHandover();
    void Ask();
    void Stay();
    void Revisit();
    void RememberPlace();
    void Suspend();
    void ShowChapter(bool TravelToEntrance);
    void ApplyRoles();
    void BuildPaperBoat();
    void PlayHarbourSound(bool Water);
    void AddControls();
    FText Heading() const;
    FText StoryLine() const;
    FText Hint() const;
    void LoadProgress();
    void SaveProgress();

    FCoastRoleProgress Story;
    TWeakObjectPtr<APlayerController> Driver;
    TWeakObjectPtr<ACoastViewPawn> Player;
    TWeakObjectPtr<ACoastCrewDock> Dock;
    TWeakObjectPtr<ACoastNumberEncounter> Signal;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UCoastExplorerComponent> Companion;
    UPROPERTY() TObjectPtr<USceneComponent> Boat;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Hull;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Recorder;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Bands;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Flaps;
    UPROPERTY() TObjectPtr<class UAudioComponent> Bell;
    TSharedPtr<SWidget> Panel;
    FText Response;
    float SpeechLeft = 0.f;
    float PaperOpen = 0.f;
    float ChimeTime = -1.f;
    bool bUnreadable = false;
    bool bSaveFailed = false;
    bool bKnewFive = false;
    float SincePositionSave = 0.f;
    float HandoffLeft = 0.f;
    FCoastRoleProgress::FRecord LastSaved{};
};
