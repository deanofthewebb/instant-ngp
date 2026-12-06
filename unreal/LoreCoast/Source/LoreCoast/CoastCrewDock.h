#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoastCrewPuzzle.h"
#include "CoastDockPassengers.h"
#include "CoastQuayScore.h"
#include "CoastPaperProjection.h"
#include "CoastCrewDock.generated.h"

class ACoastNumberEncounter;
class APlayerController;
class SWidget;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class LORECOAST_API ACoastCrewDock : public AActor
{
    GENERATED_BODY()

public:
    ACoastCrewDock();
    bool HasFive() const { return Crew.HasFive(); }
    bool HasSix() const;
    bool IsQuayWorkshopOpen() const { return Quay.AtBench && Crew.IsWelcomed(); }
    bool IsQuayChanging() const { return IsQuayWorkshopOpen() && QuayTravel < 1.f; }
    void SuspendQuay();
    bool HasShoreCrew() const { return Crew.HasShoreCrew(); }
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;

private:
    friend struct FCoastAlbumReview;
    friend struct FCoastCrewReview;
    friend struct FCoastCrewFilm;
    friend struct FCoastCabCaseReview;
    FString SaveSlot = TEXT("LoreCoastCrew01");
    bool bLoadedCrewSlot = false;
    enum class EAction { BoardA, BoardB, BoardC, Split, Mix, Welcome, Restart, Dock, Workshop, CabCase };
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
    void LoadPassengerArt();
    void BuildFerryBench();
    void RefreshFerryBench();
    FVector BoardingPoint(int32 Id, float T) const;
    unsigned PivotParty = 0;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BenchBoards;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BracketParts;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PassengerArms;
    float CellTilt[5]{}, FromTilt[5]{};
    bool HasPassengerArt(int32 Count) const;
    void SetPassengerArt();
    void PosePassengers(float Progress);
    bool CheckPassengers(FString& Error) const;
    UPROPERTY() TArray<FCoastDockSkin> PassengerSkins;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PassengerDetails;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PassengerFeet;
    float Seated[5]{}, FromSeat[5]{};
    bool bPassengersBecomingFive = false, bGatheringPassengers = false;
    void LoadFiveStudy();
    bool ShowingFive() const;
    void SetFivePresentation(bool Animate);
    void TickFiveGreeting(float Seconds);

    enum class EQuayAction { Seam1, Seam2, Seam3, Seam4, Paper, Sound, Mix, Select, Move, Pause, Preview, Keep, Replay };
    FCoastQuayScore Quay;
    FCoastQuayScore::FTake Playback;
    FText QuayNotice;
    bool bQuayReadOnly = false, bQuayWriteFailed = false;
    int32 PulseIndex = -1;
    float BeatClock = 0.f;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> QuaySet;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> QuayPaper;
    UPROPERTY(Transient) TArray<TObjectPtr<class UDynamicMeshComponent>> QuayFolds;
    FCoastPaperProjection PaperProjection;
    float PaperReturn = 0.f;
    UPROPERTY(Transient) TObjectPtr<class UAudioComponent> QuayAudio;
    UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> QuayPulseLight;
    UPROPERTY(Transient) TArray<TObjectPtr<UTextRenderComponent>> QuayNumbers;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> QuayNumberPlates;
    FTransform DockFiveTransform;
    FVector QuayStarts[5]{};
    float QuayTravel = 1.f;
    void LoadQuay();
    void SaveQuay();
    void ToggleQuay();
    void BuildQuay();
    void BindQuayKeys();
    void TickQuay(float Seconds);
    void RefreshQuay(bool Animate = false);
    void PositionQuayPaper();
    void PulseQuay();
    void StopQuay();
    bool CanUseQuay(EQuayAction Action) const;
    void UseQuay(EQuayAction Action);
    FText QuayLabel(EQuayAction Action) const;
    TSharedRef<SWidget> QuayControls();

    FCoastCrewPuzzle Crew;
    TWeakObjectPtr<APlayerController> Driver;
    TWeakObjectPtr<ACoastNumberEncounter> Signal;
    TSharedPtr<SWidget> Panel;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cells;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Lamps;
    UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> Numerals;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FiveFeatures;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> FiveGlove;
    float FiveGreetingAge = -1.f;
    UPROPERTY() TObjectPtr<UStaticMesh> FiveCellMesh;
    UPROPERTY() TObjectPtr<UStaticMesh> PassengerCube;
    FRotator FiveFacing = FRotator(0, 180, 0);
    FVector StartPositions[5]{};
    float Travel = 1.f;
    bool bSeparatingFive = false;
    bool bWriteFailed = false;
    bool bUnreadableSave = false;
};
