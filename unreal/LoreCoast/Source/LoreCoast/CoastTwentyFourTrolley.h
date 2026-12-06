#pragma once

#include "CoreMinimal.h"
#include "CoastTwentyFourPuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastTwentyFourTrolley.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 24, "A Different Shape Through the Door". Once the main mission
// before it is complete, the map room opens the workshop's back wall: a wide
// hatch (6 cells wide, 4 tall) and a tall door (3 wide, 8 tall), both barred
// from the delivery lane, and a side passage only 2 cells wide between them.
// Twenty-Four splits into two Twelves, each 2 wide, which take the passage one
// after the other and lift a bar each. Rejoined on the display trolley, the
// same 24 cells rearrange at the turning mat: 4 by 6, 6 by 4, 3 by 8 or 8 by 3.
// The trolley passes a door only when its outline fits in width and in height;
// the outline that fits is kept beside that door as its template.
UCLASS()
class LORECOAST_API ACoastTwentyFourTrolley : public AActor
{
    GENERATED_BODY()
public:
    ACoastTwentyFourTrolley();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedTemplates();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastTwentyFourPuzzle::EAction Action) const;
    void Use(FCoastTwentyFourPuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Sound(FCoastTwentyFourPuzzle::EAction Action,bool Milestone);
    // True on a trip's way out: before the Twelve reaches its bar or the trolley its door.
    bool Outbound() const;
    FText Hint() const;
    FText Reading() const;
    static bool Restore(const FString& Name,FCoastTwentyFourPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastTwentyFourPuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[24], Cart, Gate[2];
    TWeakObjectPtr<UStaticMeshComponent> WholeSkin[24], TwelveSkin[24], WholeFace, TwelveFace[2], Board, Skirt, Wheel[4], Lamp[2], Card[2][24];
    FVector From[24]{};
    // The last trip: 0 none; 1 and 2 a Twelve through the side passage to the bar of the wide hatch or the tall door;
    // 3 and 4 the trolley to the wide hatch or the tall door. Trip runs from 0 to 1, out and back.
    // bFitted: the trolley goes through (otherwise it bumps the frame). bFresh: this trip earns the door's template.
    float CastTime=0.f, Trip=1.f, Busy=0.f, Lift[2]{}, BoardWide=0.f;
    int Pose=-1, Route=0;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false, bFitted=false, bFresh=false;
};
