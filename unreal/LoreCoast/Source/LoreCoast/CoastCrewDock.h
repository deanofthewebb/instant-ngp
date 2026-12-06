#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoastCrewPuzzle.h"
#include "CoastCrewDock.generated.h"

class ACoastNumberEncounter;
class APlayerController;
class SWidget;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class LORECOAST_API ACoastCrewDock : public AActor
{
    GENERATED_BODY()

public:
    ACoastCrewDock();
    bool HasFive() const { return Crew.HasFive(); }
    bool HasShoreCrew() const { return Crew.HasShoreCrew(); }
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;

private:
    friend struct FCoastCrewReview;
    FString SaveSlot = TEXT("LoreCoastCrew01");
    bool bLoadedCrewSlot = false;
    enum class EAction { BoardA, BoardB, BoardC, Split, Mix, Welcome, Restart, Dock };
    bool InDock() const;
    bool CanAct(EAction Action) const;
    void Act(EAction Action);
    FText Label(EAction Action) const;
    FText Objective() const;
    void AddControls();
    void LoadProgress();
    void SaveProgress();
    void RefreshBoard(bool Animate);
    FVector UnitTarget(int32 Id) const;

    FCoastCrewPuzzle Crew;
    TWeakObjectPtr<APlayerController> Driver;
    TWeakObjectPtr<ACoastNumberEncounter> Signal;
    TSharedPtr<SWidget> Panel;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cells;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Lamps;
    UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> Numerals;
    FVector StartPositions[5]{};
    float Travel = 1.f;
    bool bWriteFailed = false;
    bool bUnreadableSave = false;
};
