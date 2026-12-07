#pragma once

#include "CoreMinimal.h"
#include "CoastFortyEightPuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastFortyEightLift.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 48, "Both Projects Reach Moon Deck". When the main mission before
// it is complete, the map room opens the final cart lift below Moon Deck. The
// paper-theatre case and the sound kit wait on two lift platforms, each with a
// board of twenty-four marks and its own wheel. Forty-Eight splits into two
// Twenty-Fours, one for each wheel. The case lift rises six marks a turn and the
// kit lift eight: four sixes, or three eights, bring a platform level with the
// deck. A platform unloads only at the top, and every turn can be wound back.
// With both projects at their stations, Forty-Eight rejoins.
UCLASS()
class LORECOAST_API ACoastFortyEightLift : public AActor
{
    GENERATED_BODY()
public:
    ACoastFortyEightLift();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedStations();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastFortyEightPuzzle::EAction Action) const;
    void Use(FCoastFortyEightPuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Sound(FCoastFortyEightPuzzle::EAction Action,bool Milestone);
    FText Hint() const;
    FText Reading() const;
    static bool Restore(const FString& Name,FCoastFortyEightPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastFortyEightPuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[48], Car[2], Cargo[2], Crank[2], Pulley[2];
    TWeakObjectPtr<UStaticMeshComponent> WholeSkin[48], HalfSkin[48], WholeFace, HalfFace[2], Rope[2], Mark[2][24], Lantern[2], Bulb[9], MoonDisc;
    FVector From[48]{};
    // Wound follows each wheel's whole turns, and Slide takes a project from its platform (0) to its station (1).
    // Rattle counts down while a platform that is still below the deck refuses to unload. Shown is the number of
    // marks each board has lit, and Last is the lift whose wheel was used last (-1 for none), for the hint.
    float CastTime=0.f, Wound[2]{}, Slide[2]{}, Rattle=0.f, Busy=0.f;
    int Pose=-1, Shown[2]{-1,-1}, Last=-1;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false, bLit=false;
};
