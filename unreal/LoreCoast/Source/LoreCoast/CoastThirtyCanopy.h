#pragma once

#include "CoreMinimal.h"
#include "CoastThirtyPuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastThirtyCanopy.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 30, "The Little Harbor Big Top". After the chapter before it is
// complete, the map room opens a small outdoor canopy beside the inlet. It hangs
// slack in two halves, each with a handwheel at the foot of its mast. Thirty
// splits into two Fifteens, one for each wheel. One turn raises a half five
// marks up its mast: 5, 10, 15. The ridge latch closes only with both halves at
// fifteen; an uneven or a low roofline is refused with a hint. Rejoined, Thirty
// rehearses beneath the canopy and brings the roll-up paper screen and the sound
// tray to the front of the stage, left or right. The centre spot lies on the
// sight line between the stage and the inlet and is refused.
UCLASS()
class LORECOAST_API ACoastThirtyCanopy : public AActor
{
    GENERATED_BODY()
public:
    ACoastThirtyCanopy();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedPavilion();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastThirtyPuzzle::EAction Action) const;
    void Use(FCoastThirtyPuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Sound(FCoastThirtyPuzzle::EAction Action,bool Milestone);
    FText Hint() const;
    FText Reading() const;
    static FText SpotName(FCoastThirtyPuzzle::ESpot Spot);
    static bool Restore(const FString& Name,FCoastThirtyPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    // One beat of the rehearsal, and the six beats it lasts: five, ten, fifteen on each side.
    static constexpr float RehearseBeat=.42f;
    static constexpr int RehearseBeats=6;
    // A refused prop goes out to the spot it asked for, waits there and comes back, in this many seconds.
    static constexpr float TryLength=1.9f;
    FCoastThirtyPuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    // Prop 0 is the paper screen and prop 1 the sound tray.
    TWeakObjectPtr<USceneComponent> Units[30], Roof[2], Wheel[2], Prop[2], Sheet;
    TWeakObjectPtr<UStaticMeshComponent> ThirtySkin[30], FifteenSkin[30], ThirtyFace, FifteenFace[2], Rope[2], Stud[2][15], RidgeLatch;
    // Spot 0 is the front left of the stage, 1 the centre and 2 the front right.
    TWeakObjectPtr<UStaticMeshComponent> SpotDisc[3], TrayCup[5];
    FVector From[30]{}, PropFrom[2]{};
    // Lift is each half's height in marks as drawn and Unroll how far the paper screen stands up; a refused try sends
    // prop TryProp out to TrySpot and back, and a refused latch shakes while MissClock runs.
    float CastTime=0.f, Lift[2]{}, Spin[2]{}, PropTime[2]{1.f,1.f}, Unroll=0.f, Busy=0.f, RehearseClock=-1.f, TryClock=-1.f, MissClock=-1.f;
    int Pose=-1, PropSeen[2]{-1,-1}, TryProp=0;
    FCoastThirtyPuzzle::ESpot TrySpot=FCoastThirtyPuzzle::ESpot::Centre;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false;
};
