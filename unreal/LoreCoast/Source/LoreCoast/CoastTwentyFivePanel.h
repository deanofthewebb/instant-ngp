#pragma once

#include "CoreMinimal.h"
#include "CoastTwentyFivePuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastTwentyFivePanel.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 25, "The Square that Holds a Story". After the main mission
// before it is complete, the map room opens the inlet chart table and the
// story panel beside the inlet path. Twenty-Five splits into Twenty and the
// returning Five. The panel is five places by five, and the five places of
// its diagonal are reserved windows. Twenty lays the twenty story tiles around
// them, five at a time. Five visits the windows from the top: the Explorer
// chooses each window's shadow and the Navigator attaches its sound cue, a
// slot of Nine's kept harbor phrase. Rejoined, Twenty-Five reads the panel
// row by row and plays its five cues.
UCLASS()
class LORECOAST_API ACoastTwentyFivePanel : public AActor
{
    GENERATED_BODY()
public:
    ACoastTwentyFivePanel();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedPanel();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastTwentyFivePuzzle::EAction Action) const;
    void Use(FCoastTwentyFivePuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Offer();
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Play(bool Rejoining);
    void Preview(FCoastTwentyFivePuzzle::EAction Action,int Window);
    void StopPlaying();
    int SoundingWindow() const;
    FText Hint() const;
    FText Reading() const;
    static FText CueName(FCoastTwentyFivePuzzle::ESound Sound);
    static bool Restore(const FString& Name,FCoastTwentyFivePuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastTwentyFivePuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Voice;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    // Tile L*5+R is lot L's tile for panel row R; Shade[W] holds window W's three shadows.
    TWeakObjectPtr<USceneComponent> Units[25], Tile[20], Shade[5][3], Ring;
    TWeakObjectPtr<UStaticMeshComponent> WholeSkin[25], PartSkin[25], WholeFace, TwentyFace, Standing[2];
    TWeakObjectPtr<UStaticMeshComponent> Sheet[20], Pane[5], Token[5], Lamp[2];
    FVector From[25]{};
    // Flight runs from 0 (a lot of five on the chart table) to 1 (on the panel). HopClock lifts Twenty
    // as a lot is laid or lifted, and StepClock lifts Five as she steps to another window. The panel's
    // first row sounds PlayLead seconds into a playing, after Twenty-Five has come together.
    float CastTime=0.f, Flight[4]{}, PlayClock=-1.f, PlayLead=0.f, PlayLength=0.f, Busy=0.f, HopClock=-1.f, StepClock=-1.f;
    int Pose=-1;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false, bNinePhrase=false;
};
