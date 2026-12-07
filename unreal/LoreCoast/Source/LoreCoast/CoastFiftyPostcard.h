#pragma once

#include "CoreMinimal.h"
#include "CoastFiftyPuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastFiftyPostcard.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 50, "A Postcard You Can Walk Through", the last main mission.
// After the main mission before it is complete, the map room opens the moon
// deck. Fifty splits into two Twenty-Fives, one for the paper-screen mark and
// one for the listening-platform mark. At the paper screen the Explorer
// performs the fold-and-shadow sequence in five counted steps. On the
// listening platform the Navigator arranges the harbor reply: five cues, each
// used once, in the order they choose. Rejoined around both finished projects,
// Fifty plays the closing phrase on guitar, ten notes for ten columns of five,
// and the promenade beyond lights up lamp by lamp.
UCLASS()
class LORECOAST_API ACoastFiftyPostcard : public AActor
{
    GENERATED_BODY()
public:
    ACoastFiftyPostcard();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedPerformance();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastFiftyPuzzle::EAction Action) const;
    void Use(FCoastFiftyPuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void PlayClosing();
    void Respond(FCoastFiftyPuzzle::EAction Action);
    void StopPlaying();
    int SoundingNote() const;
    FText Hint() const;
    FText Reading() const;
    static FText CueName(FCoastFiftyPuzzle::ECue Kind);
    static bool Restore(const FString& Name,FCoastFiftyPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastFiftyPuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Voice;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    // Shadow[K] and Fold[K] belong to step K+1 of the sequence. Token[K] is cue K+1: it waits on Hook[K]
    // on the reply board's shelf, or sits in the cup of its place in the reply.
    TWeakObjectPtr<USceneComponent> Units[50], Shadow[5], Fold[5], Token[5];
    TWeakObjectPtr<UStaticMeshComponent> WholeSkin[50], HalfSkin[50], WholeFace, HalfFace[2];
    TWeakObjectPtr<UStaticMeshComponent> Pane, Hook[5], Cup[5], Globe[10], SkyWall, Moon, Strings;
    FVector From[50]{};
    // Grow runs from 0 to 1 as a step's folded card and its shadow appear. HopClock lifts the Twenty-Five
    // numbered Hopper as it adds to its project. ReplyClock runs while the platform plays the arranged
    // reply through, and PlayClock while Fifty plays the closing phrase. Lit counts the promenade lamps.
    float CastTime=0.f, Grow[5]{}, PlayClock=-1.f, PlayLength=0.f, ReplyClock=-1.f, Busy=0.f, HopClock=-1.f;
    int Pose=-1, Hopper=0, Lit=0;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false;
};
