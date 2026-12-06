#pragma once

#include "CoreMinimal.h"
#include "CoastTwentySevenPuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastTwentySevenModel.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 27, "A Chart with a Third Dimension". When the main mission
// before it is complete, the map room opens the chart table. Twenty-Seven
// splits into Eighteen and Nine, and Eighteen into two Nines: 9 + 9 + 9 = 27.
// Each Nine has one nine-cell layer of the inlet model: the seabed, the shore
// and the hilltops. A Nine lifts its layer to be looked at, then the layer
// slides onto the model. Three layers make a cube of twenty-seven cells, and
// the wall chart shows it from above, where only the top nine show. Rejoined,
// Twenty-Seven reverses the stack and the seabed's low route comes to the top.
// The top layer can always be pulled off again.
UCLASS()
class LORECOAST_API ACoastTwentySevenModel : public AActor
{
    GENERATED_BODY()
public:
    ACoastTwentySevenModel();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedLayers();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastTwentySevenPuzzle::EAction Action) const;
    void Use(FCoastTwentySevenPuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Sound(FCoastTwentySevenPuzzle::EAction Action,bool Milestone);
    FText Hint() const;
    FText Reading() const;
    static FText LayerName(int Layer);
    static bool Restore(const FString& Name,FCoastTwentySevenPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastTwentySevenPuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[27], Plate[3];
    TWeakObjectPtr<UStaticMeshComponent> WholeSkin[27], EighteenSkin[18], NineSkin[27], WholeFace, EighteenFace, NineFace[3];
    TWeakObjectPtr<UStaticMeshComponent> Tile[9], PathBlock[3], Lamp[3];
    FVector From[27]{}, PlateFrom[3]{}, PlateGoal[3]{};
    // What the wall chart shows on each of its nine tiles: -1 for nothing, or the top layer's cell there.
    int ChartShows[9]{-1,-1,-1,-1,-1,-1,-1,-1,-1};
    float CastTime=0.f, PlateClock[3]{1.f,1.f,1.f}, Tilt[3]{}, Busy=0.f;
    // Pose is the number of friends on the floor; Before is the number a transition began with.
    // Refused is the last action a key asked for that the rules turned down, or -1.
    int Pose=-1, Before=1, Refused=-1;
    bool bTransition=false, bArt=true, bReadOnly=false, bWriteFailed=false;
};
