#pragma once

#include "CoreMinimal.h"
#include "CoastCabRoute.h"
#include "GameFramework/Actor.h"
#include "CoastCabJourney.generated.h"

class APlayerController;
class SWidget;
class UCameraComponent;
class UStaticMeshComponent;

UCLASS()
class LORECOAST_API ACoastCabJourney : public AActor
{
    GENERATED_BODY()
public:
    ACoastCabJourney();
    static bool Board(AActor& PackedCase);
    static bool IsDriving(const APlayerController* Controller);
    bool HasArrived() const { return Route.Stop == FCoastCabRoute::EStop::MapRoom; }
    void Leave();
    virtual void Tick(float Seconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    friend class ACoastLookout;
    friend struct FCoastCabDriveReview;
    void Replay();
    void BuildStreet();
    void AddControls();
    void UpdateView(float Seconds, bool Snap);
    void Act();
    void ClearPedals();
    void UpdateMotor();
    void Suspend();
    void Save();
    void Load();
    FText Directions() const;
    FText ActionName() const;
    FCoastCabRoute Route;
    TWeakObjectPtr<APlayerController> Driver;
    TWeakObjectPtr<AActor> CaseView;
    UPROPERTY() TObjectPtr<USceneComponent> Cab;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<class UAudioComponent> Motor;
    UPROPERTY() TObjectPtr<class USoundWaveProcedural> MotorSound;
    TArray<int16> IdleLoop;
    TSharedPtr<SWidget> Controls;
    FString Slot;
    bool bChart = false, bGas = false, bBrake = false, bLeft = false, bRight = false;
    bool bOwnedView = false, bReadOnly = false, bSaveFailed = false;
    float SaveClock = 0.f;
    FCoastCabRoute::FRecord LastSaved{};
};
