#pragma once

#include "CoreMinimal.h"
#include "CoastThirtyFourPuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastThirtyFourDishes.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 34, "Hear the Inlet from Both Banks". When the main mission
// before it is complete, the map room opens the inlet's paired listening
// dishes. Thirty-Four splits into two Seventeens, one for the dish on each
// bank. A bell rings at one of five buoys, and each dish draws what it hears
// as a trace of seventeen marks on the board over the water. The Navigator
// turns the west dish and the Explorer the east dish, one buoy at a time. A
// dish that points away from the bell loses rings, so the traces agree on all
// seventeen marks only when both dishes point at the bell. Then the Seventeens
// record a channel each. Rejoined, Thirty-Four compares the two channels,
// west on the left and east on the right.
UCLASS()
class LORECOAST_API ACoastThirtyFourDishes : public AActor
{
    GENERATED_BODY()
public:
    ACoastThirtyFourDishes();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedStereo();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastThirtyFourPuzzle::EAction Action) const;
    void Use(FCoastThirtyFourPuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Sound(FCoastThirtyFourPuzzle::EAction Action);
    void Play();
    void StopPlaying();
    int SoundingMark() const;
    FText Hint() const;
    FText Reading() const;
    static bool Restore(const FString& Name,FCoastThirtyFourPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastThirtyFourPuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Voice;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[34], DishHead[2];
    TWeakObjectPtr<UStaticMeshComponent> WholeSkin[34], PartSkin[34], WholeFace, PartFace[2];
    TWeakObjectPtr<UStaticMeshComponent> Beam[2], TraceBar[2][17], AgreeLamp[17], BuoyLamp[5];
    FVector From[34]{};
    // Bearing is where each dish points now, counted in buoys, on its way to the aim.
    float CastTime=0.f, Bearing[2]{1.f,2.f}, PlayClock=-1.f, PlayLength=0.f, Busy=0.f;
    // Refused is the last action a key asked for that the rules turned down, or -1.
    int Pose=-1, Refused=-1;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false;
};
