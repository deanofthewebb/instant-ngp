#pragma once

#include "CoreMinimal.h"
#include "CoastTwelvePuzzle.h"
#include "GameFramework/Actor.h"
#include "CoastTwelveCrane.generated.h"

class ACoastMapRoom;
class APlayerController;
class UAudioComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

// Main mission 12, "Two Crates, One Crane". After Ten keeps both verses, the
// map room opens the dry loading bay. Twelve splits into two Sixes, one riding
// each arm of a little hand-crane's balance beam. Each arm has six marks. When
// both arms are crewed and the beam is level, the handwheel rolls the crane
// across the bay with two empty display crates; released on the far plinths
// they stay there as exhibit cases. After the release Twelve regroups, and any
// uneven placement can be tried: the beam tips toward the Six sitting farther out.
UCLASS()
class LORECOAST_API ACoastTwelveCrane : public AActor
{
    GENERATED_BODY()
public:
    ACoastTwelveCrane();
    static bool Enter(ACoastMapRoom& Room);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // Writes a complete save for this chapter, so that a scripted review can begin at a later one.
    static void SeedComplete();
#endif
    static bool HasSavedCrates();
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    bool Can(FCoastTwelvePuzzle::EAction Action) const;
    void Use(FCoastTwelvePuzzle::EAction Action);
    void Back();

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    void Sound(FCoastTwelvePuzzle::EAction Action,bool Discovery);
    FText Hint() const;
    FText Reading() const;
    FVector BeamPoint(double ArmX,double Up) const;
    static bool Restore(const FString& Name,FCoastTwelvePuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastTwelvePuzzle Puzzle;
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    UPROPERTY() TObjectPtr<UAudioComponent> Cue;
    TWeakObjectPtr<USceneComponent> Units[12], Carriage, Beam, Wheel, Needle, Crate[2], Gate[2];
    TWeakObjectPtr<UStaticMeshComponent> TwelveSkin[12], SixSkin[12], TwelveFace, SixFace[2], Rope[2], Hook[2];
    TWeakObjectPtr<UStaticMeshComponent> Stud[2][6];
    FVector From[12]{};
    FQuat FromTurn[12];
    FQuat Facing=FQuat::Identity;
    float CastTime=0.f, Tilt=0.f, CraneY=0.f, Hoist=0.f, WheelTurn=0.f, Busy=0.f, Drop=1.f;
    int Pose=-1;
    bool bTransition=false, bJoined=true, bArt=true, bReadOnly=false, bWriteFailed=false;
};
