#pragma once

#include "CoreMinimal.h"
#include "CoastEighteenPuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastEighteenLock.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 18, "The Bridge Opens Both Ways". After Fifteen's exhibit is
// confirmed, the map room opens the dry demonstration lock between the market
// and the garden. Eighteen splits into two Nines, one for the nine-mark winch
// on each bank. The walker lowers the leaf on their own bank in three turns of
// three marks, takes the bank path around the lock head, and lowers the other.
// The path is always open, so nobody is stranded. Rejoined, Eighteen raises
// and lowers the whole bridge, all eighteen marks at once.
UCLASS()
class LORECOAST_API ACoastEighteenLock : public AActor
{
    GENERATED_BODY()
public:
    ACoastEighteenLock();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedBridge();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastEighteenPuzzle::EAction Action) const;
    void Use(FCoastEighteenPuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Sound(FCoastEighteenPuzzle::EAction Action,bool Milestone);
    FText Hint() const;
    FText Reading() const;
    static bool Restore(const FString& Name,FCoastEighteenPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastEighteenPuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[18], Deck[2], Drum[2], Walker;
    TWeakObjectPtr<UStaticMeshComponent> EighteenSkin[18], NineSkin[18], EighteenFace, NineFace[2], Rope[2], Mark[2][9];
    FVector From[18]{};
    // The walker's last trip: 0 none, 1 the bank path, 2 the bridge; Trip runs from 0 to 1 toward the bank in Puzzle.Side.
    float CastTime=0.f, Angle[2]{66.f,66.f}, Crank[2]{}, Trip=1.f, Busy=0.f;
    int Pose=-1, Route=0;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false;
};
