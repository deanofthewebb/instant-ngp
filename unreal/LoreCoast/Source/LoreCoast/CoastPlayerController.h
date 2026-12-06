#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CoastPlayerController.generated.h"

class ACoastNumberEncounter;
class SWidget;

UCLASS()
class LORECOAST_API ACoastPlayerController : public APlayerController
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void SetupInputComponent() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    ACoastNumberEncounter* FindEncounter();
    void Join();
    void Split();
    void AddPierControls();
    void ReturnToSignal();
    void TouchStarted(ETouchIndex::Type Finger, FVector Location);
    void TouchMoved(ETouchIndex::Type Finger, FVector Location);
    void TouchEnded(ETouchIndex::Type Finger, FVector Location);

    TOptional<ETouchIndex::Type> CameraFinger;
    FVector2D PreviousTouch = FVector2D::ZeroVector;

    TWeakObjectPtr<ACoastNumberEncounter> Encounter;
    TSharedPtr<SWidget> PierControls;
};
