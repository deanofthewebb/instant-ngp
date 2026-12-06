#pragma once

#include "CoreMinimal.h"
#include "CoastNinePuzzle.h"
#include "CoastPhraseTray.h"
#include "GameFramework/Actor.h"
#include "CoastNineBench.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class SWidget;

// Mission 9, "The Knock Between the Notes". Nine waits at the listening bench
// beside the map room. Split, Five lies along the five-slot phrase tray and Four
// turns the four-spoke pulse wheel. The player places a rope knock, a water slap
// and the ferry's reply with rests between them, listens, and keeps the phrase.
// Rejoined, Nine plays the whole phrase: four counted pulses and five slots.
UCLASS()
class LORECOAST_API ACoastNineBench : public AActor
{
    GENERATED_BODY()
public:
    ACoastNineBench();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedPhrase();
    // The kept harbor phrase, read from its own save without changing it.
    static bool SavedPhrase(FCoastNinePuzzle::FPhrase& Out);
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastNinePuzzle::EAction Action) const;
    void Use(FCoastNinePuzzle::EAction Action);
    void Back();
    // The beat now sounding, -1 when the bench is quiet.
    int SoundingBeat() const;

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Play(const FCoastNinePuzzle::FPhrase& Phrase,bool WithNine);
    void StopPlaying();
    // A short sound for each choice at the bench, so the tray answers a tap at once.
    void Preview(FCoastNinePuzzle::EAction Action);
    FText Hint() const;
    static bool Restore(const FString& Name,FCoastNinePuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastNinePuzzle Puzzle;
    FCoastNinePuzzle::FPhrase Sounding{};
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Voice;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[9], Wheel;
    TWeakObjectPtr<UStaticMeshComponent> NineSkin[9], SplitSkin[9];
    TWeakObjectPtr<UStaticMeshComponent> NineFace, FiveStanding[2], FiveLying, FourFace;
    TWeakObjectPtr<UStaticMeshComponent> Lamp[9], Marker;
    CoastBench::FTray Tray;
    FVector From[9]{}, FiveFloor=FVector::ZeroVector, FourFloor=FVector::ZeroVector, WheelFloor=FVector::ZeroVector;
    FVector NineFloor=FVector::ZeroVector, FourIdle=FVector::ZeroVector;
    FQuat Facing=FQuat::Identity;
    float CastTime=0.f, PlayClock=-1.f, PlayLength=0.f, WheelAngle=0.f;
    int Pose=-1;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false, bNinePlaying=false;
};
