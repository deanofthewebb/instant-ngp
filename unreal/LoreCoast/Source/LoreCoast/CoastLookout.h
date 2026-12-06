#pragma once
#include "CoreMinimal.h"
#include "CoastLookoutWalk.h"
#include "GameFramework/Actor.h"
#include "CoastLookout.generated.h"

class ACoastCabJourney;
class APlayerController;
class UCameraComponent;
class UAudioComponent;
class UDynamicMeshComponent;
class UStaticMeshComponent;
class UCoastExplorerComponent;
class SWidget;

UCLASS()
class LORECOAST_API ACoastLookout : public AActor
{
    GENERATED_BODY()
public:
    ACoastLookout();
    static bool StepOut(ACoastCabJourney& Ride);
    static void BuildHarborLight(ACoastCabJourney& Ride);
    void DragLook(float Across,float Up);
    void HoldMove(float Ahead,float Right);
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Why) override;
private:
    void Open(ACoastCabJourney& Ride);
    void AddControls();
    enum class EInstrument : uint8 { Away, Fold, Recorder };
    void BuildInstruments();
    bool StartInstrument(FCoastLookoutWalk::EView Mark);
    void Stow();
    void PresentInstrument(float Dt);
    bool ThroughWindow() const;
    void PlayCall();
    void Keep(FCoastLookoutWalk::EView View);
    bool InstrumentReady() const;
    void UpdateCamera();
    void Use();
    void Leave(bool BackToCase);
    void Pause();
    void Save();
    void Load();
    FText Directions() const;
    FText ActionText() const;
    bool Current() const;
    FVector FootLocation(FCoastLookoutWalk::FPlace P) const;
    FVector Landmark(FCoastLookoutWalk::EView Kind) const;
    FCoastLookoutWalk::EView InSight() const;
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    bool CheckTouchControls();
    TWeakPtr<SWidget> ReviewPads[2];
    int32 ReviewBeat=-1;
    float ReviewAge=0.f,ReviewTotal=0.f;
    bool bTestedOffAxis=false;
#endif
    FCoastLookoutWalk Walk;
    TWeakObjectPtr<ACoastCabJourney> Cab;
    TWeakObjectPtr<APlayerController> Driver;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UCoastExplorerComponent> Walker;
    UPROPERTY() TObjectPtr<USceneComponent> Paper;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Hull;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Flaps;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Recorder;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Meter;
    UPROPERTY() TObjectPtr<UAudioComponent> Buoy;
    EInstrument Instrument=EInstrument::Away;
    FVector BeforeInsert=FVector::ZeroVector;
    float ToolAge=0.f,Steady=0.f,AfterKeep=-1.f,CallAge=0.f;
    uint8 Heard=0;
    bool bRoleVisible=false,bToolsBuilt=false;
    TSharedPtr<SWidget> Panel;
    FString Slot;
    FVector2D Held=FVector2D::ZeroVector;
    FCoastLookoutWalk::FRecord Last{};
    bool bReadOnly=false,bSaveFailed=false;
    float SaveClock=0.f,LineTime=0.f;
    FText Spoken;
};
