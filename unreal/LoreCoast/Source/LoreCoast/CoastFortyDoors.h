#pragma once

#include "CoreMinimal.h"
#include "CoastFortyPuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastFortyDoors.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 40, "A Show You Can Enter from Either Side". Once the main
// mission before it is complete, the map room opens the festival pavilion,
// which has a door on each side. Forty splits into two Twenties, one for each
// door. From its own door each Twenty rehearses a different opening of twenty
// cue lamps, five at a time. The two openings run toward a join in the middle,
// which holds only when both have reached it, and it is tested from both doors.
// Rejoined, Forty plays the whole show, all forty cues. Either opening can
// begin tonight, and choosing one never deletes the other.
UCLASS()
class LORECOAST_API ACoastFortyDoors : public AActor
{
    GENERATED_BODY()
public:
    ACoastFortyDoors();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedRehearsal();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastFortyPuzzle::EAction Action) const;
    void Use(FCoastFortyPuzzle::EAction Action);
    void Back();

private:
    // A run of cue lamps: five rehearsed cues, a quick test toward the join, or the whole show.
    enum class ERun : uint8 { None, Rehearsal, Test, Show };
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    // Starts the run of cue lamps and the sound that go with an action.
    void Perform(FCoastFortyPuzzle::EAction Action);
    void StopRun();
    // True while the lamps of a run are still sounding, before its last chime rings out.
    bool RunSounding() const;
    // The cue lamp now sounding: its opening and its cue, counted from 0. False while the strips are quiet.
    bool Sounding(int& Opening,int& Index) const;
    FText Hint() const;
    FText Reading() const;
    static FText OpeningName(int Opening);
    static bool Restore(const FString& Name,FCoastFortyPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastFortyPuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[40], Tonight, Notice[2], Miss;
    TWeakObjectPtr<UStaticMeshComponent> FortySkin[40], TwentySkin[40], FortyFace, TwentyFace[2], CueLamp[2][20], JoinHalf[2];
    FVector From[40]{};
    float CastTime=0.f, RunClock=-1.f, RunBeat=1.f, RunLength=0.f, TonightX=0.f;
    int Pose=-1, RunOpening=0, RunFirst=0, RunCount=0;
    ERun RunKind=ERun::None;
    // The first whole show is still playing: the festival notice turns its arrows out when it ends.
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false, bPremiere=false;
};
