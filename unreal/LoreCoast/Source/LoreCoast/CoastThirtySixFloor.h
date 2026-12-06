#pragma once

#include "CoreMinimal.h"
#include "CoastThirtySixPuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastThirtySixFloor.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 36, "A Floor for the Evening Show". The map room opens the
// festival pavilion, whose floor plan lies on a planning table, held still by
// two floor latches. Thirty-Six splits into two Eighteens, one to stand on each
// latch; the plan comes free only while both are held at once. Rejoined on the
// clear planning mat, Thirty-Six turns the six-by-six plan a quarter turn at a
// time. One turn in four fits: the screen faces the audience steps, the aisle
// meets the door, and the listening bench keeps out of the doorway. The route
// is walked from the door to the bench, and then the plan is locked for the show.
UCLASS()
class LORECOAST_API ACoastThirtySixFloor : public AActor
{
    GENERATED_BODY()
public:
    ACoastThirtySixFloor();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedPlan();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastThirtySixPuzzle::EAction Action) const;
    void Use(FCoastThirtySixPuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Sound(FCoastThirtySixPuzzle::EAction Action,bool Milestone);
    FText Hint() const;
    FText Reading() const;
    static bool Restore(const FString& Name,FCoastThirtySixPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastThirtySixPuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[36], PlanTile, Stroller, ShowPicture;
    TWeakObjectPtr<UStaticMeshComponent> WholeSkin[36], HalfSkin[36], WholeFace, HalfFace[2];
    TWeakObjectPtr<UStaticMeshComponent> Bolt[2], LatchPad[2], LatchLamp[2], Runner[7], ScreenLit, Cushion, Lantern[6];
    FVector From[36]{};
    // Spin is the plan's shown angle in degrees and SpinGoal where the last turn sends it; Raise is how far
    // the freed plan floats above the table; Pull is how far each bolt is drawn back, 0 to 1; Trip runs
    // from 0 to 1 while the walker follows the aisle.
    float CastTime=0.f, Spin=0.f, SpinGoal=0.f, Raise=0.f, Pull[2]{}, Trip=1.f, Busy=0.f;
    int Pose=-1;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false;
};
