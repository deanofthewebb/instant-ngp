#pragma once

#include "CoreMinimal.h"
#include "CoastFifteenPuzzle.h"
#include "CoastPhraseTray.h"
#include "GameFramework/Actor.h"
#include "CoastFifteenHarbor.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 15, "The Portable Harbor". After Twelve's crates are delivered,
// the map room opens the quay workbench. Fifteen splits into Ten and the
// returning Five. Ten steadies the ten-panel travel screen while the Explorer
// folds it into its case, two panels at a time. Five lies along the five-slot
// sound tray while the Navigator chooses which saved phrase travels with it:
// Nine's harbor phrase or either of Ten's verses. Rejoined, Fifteen confirms the
// complete exhibit and plays its phrase, and the quay cart takes it away.
UCLASS()
class LORECOAST_API ACoastFifteenHarbor : public AActor
{
    GENERATED_BODY()
public:
    ACoastFifteenHarbor();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedExhibit();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastFifteenPuzzle::EAction Action) const;
    void Use(FCoastFifteenPuzzle::EAction Action);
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
    void Play(const FCoastFifteenPuzzle::FPhrase& Phrase,bool WithFifteen);
    void Preview(FCoastFifteenPuzzle::EAction Action);
    void StopPlaying();
    int SoundingSlot() const;
    FText Hint() const;
    FText Reading() const;
    static FText PhraseName(int Choice);
    static bool Restore(const FString& Name,FCoastFifteenPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastFifteenPuzzle Puzzle;
    FCoastFifteenPuzzle::FPhrase Sounding{};
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Voice;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[15], Leaf[10], Case, Lid, Cart, Card[3];
    TWeakObjectPtr<UStaticMeshComponent> FifteenSkin[15], TenSkin[15], FiveSkin[15], FifteenFace, TenFace;
    TWeakObjectPtr<UStaticMeshComponent> Standing[2], Lying, CardFrame[3], CardPip[3][5], Lamp[5];
    CoastBench::FTray Tray;
    FVector From[15]{};
    float CastTime=0.f, Fold[10]{}, LidShut=0.f, CartRun=0.f, PlayClock=-1.f, PlayLength=0.f, Busy=0.f;
    int Pose=-1;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false, bFifteenPlaying=false;
};
