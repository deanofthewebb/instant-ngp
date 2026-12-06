#pragma once

#include "CoreMinimal.h"
#include "CoastTwentyPuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastTwentyGarden.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 20, "The Garden Has Two Voices". After Eighteen's bridge opens
// both ways, the map room opens the garden sound path: ten stepping stones
// between the wind leaves and the water rill. Twenty splits into two Tens, one
// for each end. The Navigator records each voice, and each Ten lays its ten-mark
// strip along the path. The rustle repeats every two stones and the splash every
// five, so they meet on one stone in ten; sliding a strip moves the meeting.
// With both patterns on the first stone the trail is kept, and Twenty walks it
// there and back for twenty beats.
UCLASS()
class LORECOAST_API ACoastTwentyGarden : public AActor
{
    GENERATED_BODY()
public:
    ACoastTwentyGarden();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedTrail();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastTwentyPuzzle::EAction Action) const;
    void Use(FCoastTwentyPuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Play(bool Walking);
    void Preview(FCoastTwentyPuzzle::EAction Action);
    void StopPlaying();
    // The stone now sounding, counted from 0, or -1; the walk goes out along the stones and back.
    int SoundingStone() const;
    FText Hint() const;
    FText Reading() const;
    static bool Restore(const FString& Name,FCoastTwentyPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastTwentyPuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Voice;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[20], Meet, Lantern, Gate[2];
    TWeakObjectPtr<UStaticMeshComponent> TwentySkin[20], TenSkin[20], TwentyFace, TenFace[2], Stone[10], Leaf[10], Drop[10], Light[2];
    FVector From[20]{};
    float CastTime=0.f, PlayClock=-1.f, PlayLength=0.f, Slide[2]{}, MeetX=0.f;
    int Pose=-1;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false, bWalking=false;
};
