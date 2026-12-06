#pragma once

#include "CoreMinimal.h"
#include "CoastFortyFivePuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastFortyFiveForest.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 45, "The Path out of the Paper Forest". The map room opens the
// folded-map garden, where Thirty-Six and Nine have come back together as
// Forty-Five with a folded trail map. The map springs shut unless somebody
// holds it flat, so Forty-Five splits again: Thirty-Six holds the map flat,
// six squares by six, and Nine works the cord of the nine trail windows, three
// rows of three. Each open window shows whether the trail crosses it. A paper
// walker follows the marked trail one step at a time from the garden gate to
// the Moon Deck gate; a step off the trail is not taken, and the panel says
// why. Rejoined, Forty-Five compares the walked route with the opened map, and
// the footpath gate opens.
UCLASS()
class LORECOAST_API ACoastFortyFiveForest : public AActor
{
    GENERATED_BODY()
public:
    ACoastFortyFiveForest();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedTrailMap();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastFortyFivePuzzle::EAction Action) const;
    void Use(FCoastFortyFivePuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Sound(FCoastFortyFivePuzzle::EAction Action,bool Milestone);
    FText Hint() const;
    FText Reading() const;
    static bool Restore(const FString& Name,FCoastFortyFivePuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastFortyFivePuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[45], FlatMap, FoldedMap, Stroller, GateLeaf[2], Footpath;
    TWeakObjectPtr<UStaticMeshComponent> WholeSkin[45], PartSkin[45], WholeFace, BigFace, LittleFace;
    TWeakObjectPtr<UStaticMeshComponent> Shutter[9], Dash[6][4], StationLamp[2];
    FVector From[45]{};
    // Where the walker is drawn on the map table, and the way of a step that was not taken.
    FVector WalkerAt=FVector::ZeroVector, NudgeWay=FVector::ZeroVector;
    // Lid is how far each window's shutter has rolled open, 0 to 1; Swing is how far the footpath gate
    // stands open; Nudge runs from 0 to 1 while the walker leans toward a step that is not taken.
    float CastTime=0.f, Lid[9]{}, Swing=0.f, Nudge=1.f, Busy=0.f;
    int Pose=-1;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false;
};
