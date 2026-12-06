#pragma once

#include "CoreMinimal.h"
#include "CoastPhraseTray.h"
#include "CoastTenPuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastTenWindows.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Mission 10, "Two Verses Across the Quay". After Nine's phrase is kept, the map
// room opens a duet corner with two listening windows across the quay. Ten
// splits into two Fives, one for each window sill. The player writes a verse at
// one window, calls across the quay and writes a different reply at the other.
// Rejoined, Ten plays both verses: five slots and five more, ten beats.
UCLASS()
class LORECOAST_API ACoastTenWindows : public AActor
{
    GENERATED_BODY()
public:
    ACoastTenWindows();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedDuet();
    // Both kept verses, read from their own save without changing it.
    static bool SavedVerses(std::array<FCoastTenPuzzle::FPhrase,2>& Out);
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastTenPuzzle::EAction Action) const;
    void Use(FCoastTenPuzzle::EAction Action);
    void Back();
    int SoundingBeat() const;

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Play(const std::array<FCoastTenPuzzle::FPhrase,2>& Verses,bool WithTen);
    void Preview(FCoastTenPuzzle::EAction Action);
    void StopPlaying();
    FText Hint() const;
    static bool Restore(const FString& Name,FCoastTenPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastTenPuzzle Puzzle;
    std::array<FCoastTenPuzzle::FPhrase,2> Sounding{};
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Voice;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[10];
    TWeakObjectPtr<UStaticMeshComponent> TenSkin[10], FiveSkin[10], TenFace, Marker, Lamp[10], Sash[2];
    TWeakObjectPtr<UStaticMeshComponent> Standing[2][2], Lying[2];
    CoastBench::FTray Trays[2];
    FVector From[10]{};
    FQuat Facing=FQuat::Identity;
    float CastTime=0.f, PlayClock=-1.f, PlayLength=0.f;
    int Pose=-1;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false, bTenPlaying=false;
};
