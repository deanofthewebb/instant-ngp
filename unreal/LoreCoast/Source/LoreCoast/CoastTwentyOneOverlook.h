#pragma once

#include "CoreMinimal.h"
#include "CoastTwentyOnePuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastTwentyOneOverlook.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 21, "One Step Past the Old Map". After Twenty's trail is walked,
// the map room opens the garden overlook, where the old map's path ends at
// twenty marks. Twenty-One splits into Twenty and One. Twenty stretches the old
// twenty-mark survey ribbon along the path in four lengths of five. One walks to
// its end and finds the step beyond it: south, toward the inlet. The bend is
// traced on the chart the way it lies on the ground, and Twenty-One, rejoined,
// walks the measured route: twenty marks and one more.
UCLASS()
class LORECOAST_API ACoastTwentyOneOverlook : public AActor
{
    GENERATED_BODY()
public:
    ACoastTwentyOneOverlook();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedSurvey();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastTwentyOnePuzzle::EAction Action) const;
    void Use(FCoastTwentyOnePuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Sound(FCoastTwentyOnePuzzle::EAction Action);
    void StopWalking();
    // The mark Twenty-One has reached on the walk, counted from 0 to 20, or -1.
    int WalkMark() const;
    FText Hint() const;
    FText Reading() const;
    static bool Restore(const FString& Name,FCoastTwentyOnePuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    // One mark of the measured walk lasts this long.
    static constexpr float WalkBeat=.36f;
    FCoastTwentyOnePuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[21], Ribbon[4], Flag, Bend, Fold, Miss[2];
    TWeakObjectPtr<UStaticMeshComponent> WholeSkin[21], PartSkin[21], WholeFace, TwentyFace, OneFace, Peg[20], NewStone, Lamp;
    FVector From[21]{};
    float CastTime=0.f, Lay[4]{}, WalkClock=-1.f, Busy=0.f, TryClock=-1.f, MissClock=-1.f;
    int Pose=-1, TryWay=0, MissWay=0;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false;
};
