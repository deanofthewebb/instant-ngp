#pragma once

#include "CoreMinimal.h"
#include "CoastThirtyFivePuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastThirtyFiveSignal.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 35, "The Inlet Has an Answer". After the chapter before it is
// complete, the map room opens the signal terrace on the near bank of the
// inlet. A strip of thirty marks keeps the inlet's signal in five runs: 6, 2,
// 10, 4 and 8. A blue scanning numeral 1, who has no cells, looks at three
// instrument ports with three, six and five lamps; only the port with a lamp
// for every run matches. Thirty-Five splits into Thirty, at the strip keys, and
// the returning Five, at the five reply lamps. Thirty lights a run and Five
// answers it with her next lamp. The reply climbs from the shortest run to the
// longest; a longer run is refused while a shorter one waits. Rejoined,
// Thirty-Five plays the reply across the inlet, and the far beacon answers.
UCLASS()
class LORECOAST_API ACoastThirtyFiveSignal : public AActor
{
    GENERATED_BODY()
public:
    ACoastThirtyFiveSignal();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedReply();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastThirtyFivePuzzle::EAction Action) const;
    void Use(FCoastThirtyFivePuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Sound(FCoastThirtyFivePuzzle::EAction Action,bool Milestone);
    // The reply lamp that is flashing now, or -1; Count is how many of its marks have flashed. Done is how many lamps have finished.
    int Flashing(int& Count,int& Done) const;
    FText Hint() const;
    FText Reading() const;
    static FText RunName(int Run);
    // When reply lamp L begins to flash, in seconds into the playing.
    static float LampStart(int L);
    static bool Restore(const FString& Name,FCoastThirtyFivePuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    // A lit run counts its marks one by one, MarkTick apart. A port try lasts PortLength and gives its verdict at PortVerdict.
    static constexpr float MarkTick=.07f, PortLength=1.6f, PortVerdict=.95f;
    // The reply: after PlayLead, lamp L flashes once for each mark of its run, Flash apart, with a Rest between lamps.
    // The far beacon answers at FarLead, when the fifth lamp has finished, and the whole playing lasts PlayLength.
    static constexpr float PlayLead=.5f, Flash=.12f, Rest=.3f, FarLead=PlayLead+Flash*30.f+Rest*5.f, PlayLength=FarLead+2.7f;
    FCoastThirtyFivePuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[35], Scanner;
    TWeakObjectPtr<UStaticMeshComponent> WholeSkin[35], PartSkin[35], WholeFace, ThirtyFace, Standing[2];
    // Mark holds the strip's thirty lit caps, in order from the left. Rung holds the thirty marks of the reply: lamp L
    // owns the 2(L+1) rungs from L(L+1) on, counted up its post. StripKey holds Thirty's five keys, one for each run.
    TWeakObjectPtr<UStaticMeshComponent> Mark[30], Rung[30], Lamp[5], StripKey[5];
    // Pilot holds the ports' own lamps: three for the top port, then six, then five. A Stopper bars a port ruled out.
    TWeakObjectPtr<UStaticMeshComponent> Pilot[14], Stopper[3], Beam, CableLit, Beacon, Trail[5], DeckLamp;
    FVector From[35]{};
    // Rise is each reply lamp's height in marks as drawn. RunClock runs while Thirty lights run RunShown, PortClock while
    // the scanner looks at port PortShown, and PlayClock while the reply crosses the inlet.
    float CastTime=0.f, Rise[5]{}, Busy=0.f, RunClock=-1.f, RunSpan=0.f, PortClock=-1.f, PlayClock=-1.f, HopClock=-1.f, ReachClock=-1.f;
    int Pose=-1, RunShown=0, PortShown=0;
    bool bRunKept=false, bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false;
};
