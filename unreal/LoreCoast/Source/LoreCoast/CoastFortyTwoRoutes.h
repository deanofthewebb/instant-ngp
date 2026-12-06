#pragma once

#include "CoreMinimal.h"
#include "CoastFortyTwoPuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastFortyTwoRoutes.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 42, "The Route for the Fragile Cargo". Once the main mission
// before it is complete, the map room opens the festival-cart depot. Two roads
// lead from the depot to the pavilion, the west road and the east road, each
// with twenty-one markers. Forty-Two splits into two Twenty-Ones, and each
// scouts one road seven markers at a time, finding its bumps and its gates. The
// paper screen is fragile and takes the road with fewer bumps. The sound cart is
// four planks wide and takes the road it fits through. A road that does not suit
// a cargo is refused. Both carts are steered along their roads seven markers at
// a time, with no timer, and Forty-Two rejoins on the arrival mat.
UCLASS()
class LORECOAST_API ACoastFortyTwoRoutes : public AActor
{
    GENERATED_BODY()
public:
    ACoastFortyTwoRoutes();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedDeliveries();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastFortyTwoPuzzle::EAction Action) const;
    void Use(FCoastFortyTwoPuzzle::EAction Action);
    void Back();

private:
    // Seven markers counted one by one: by a scout along its road, or under a cart's wheels.
    enum class ERun : uint8 { None, Scout, Steer };
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    // Starts the count of seven markers and the sound that go with an action.
    void Perform(FCoastFortyTwoPuzzle::EAction Action);
    void StopRun();
    // True while the seven markers of a run are still being counted.
    bool RunSounding() const;
    // The marker now being counted on the run's road, from 0, or -1 while nothing is counted.
    int SoundingMarker() const;
    FText Hint() const;
    FText Reading() const;
    static FText RoadName(int Road);
    static FText CargoName(int Cargo);
    static bool Restore(const FString& Name,FCoastFortyTwoPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    // One marker of a run lasts this long.
    static constexpr float RunBeat=.16f;
    FCoastFortyTwoPuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[42], Cart[2], Arch[2][3], Pennant[2], Miss;
    TWeakObjectPtr<UStaticMeshComponent> WholeSkin[42], PartSkin[42], WholeFace, PartFace[2], Lamp[2][21], Hump[2][21], Atlas[2], Mat;
    FVector From[42]{};
    float CastTime=0.f, RunClock=-1.f, RunLength=0.f, CartX[2]{};
    int Pose=-1, RunRoad=0, RunCargo=0, RunFirst=0;
    ERun RunKind=ERun::None;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false;
};
