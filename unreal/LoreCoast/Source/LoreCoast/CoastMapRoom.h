#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoastPaperProjection.h"
#include "CoastShadowPuzzle.h"
#include "CoastSevenStage.h"
#include "CoastMapRoom.generated.h"

class APlayerController;
class UCameraComponent;
class UDynamicMeshComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class SWidget;

UCLASS()
class LORECOAST_API ACoastMapRoom : public AActor
{
    GENERATED_BODY()
public:
    ACoastMapRoom();
    static void Enter(AActor& Cab);
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    enum class EAction : uint8
    {
        DialLeft,DialRight,Read,Split,Reach,TwoCatch,OneCatch,Lift,Skip,Replay,Calm,Leave,Courtyard,Bench,Duet,Crane,Harbor,Bridge,Garden,Overlook
    };
    void Use(EAction Action);
    bool HasSavedCourtyardInvitation() const;
    bool Available(EAction Action) const;
    void Steer(float Across,float Up);
    bool CanSeven(FCoastSevenPuzzle::EAction Action) const;
    void UseSeven(FCoastSevenPuzzle::EAction Action);
    static void SevenAlbumState(UWorld* World,bool& AtTheatre,bool& EarnedSeven);
    const FCoastShadowPuzzle& Puzzle() const { return Progress; }
    const FCoastPaperProjection& ProjectedFold() const { return Projection; }

private:
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void AdvanceReview(float Dt);
    void AdvanceSevenReview();
    bool VerifySavedTheatre() const;
    int SevenReviewStep=0;
    FCoastShadowPuzzle::FRecord OriginalChart{};
    int ReviewStep=0;
    float ReviewAge=0.f;
    bool bRunningReview=false;
#endif
    void Open(AActor& Cab);
    void BuildTableau();
    void BuildCrew();
    void AnimateCrew(float Dt);
    void AddControls();
    enum class ESound : uint8 { Detent, Matched, Clasp, Projector, Beacon };
    void SoundInstrument(ESound Cue);
    void ReadSave();
    void WriteSave();
    void ReadSevenSave();
    void WriteSevenSave();
    FText SevenInstruction() const;
    void RenderState(float Dt);
    void Aim(FVector Eye,FVector At,float Angle);
    bool IsCurrent() const;
    FText Instruction() const;
    FCoastShadowPuzzle Progress;
    FCoastSevenPuzzle SevenProgress;
    FCoastSevenStage SevenStage;
    FCoastPaperProjection Projection;
    TWeakObjectPtr<AActor> ParkedCab;
    TWeakObjectPtr<APlayerController> Player;
    TSharedPtr<SWidget> Panel;
    FString SaveSlot,SevenSlot;
    bool bSevenReadOnly=false,bSevenWriteFailed=false;
    bool bReadOnly=false,bSaveFailed=false;
    float InsertTime=-1.f,ShutterLift=0.f,HintTime=0.f,ReaderX=0.f;
    FVector2D Hand=FVector2D::ZeroVector;
    float BeaconDwell[2]{};
    FText Hint;
    UPROPERTY() TObjectPtr<class UAudioComponent> Instrument;
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Reader;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Sightglass;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cloth;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Blind;
    UPROPERTY() TObjectPtr<USceneComponent> Fold;
    UPROPERTY() TObjectPtr<UPointLightComponent> Lamp;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Flaps;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BeaconLights;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PadLights;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> CrewCells;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> JoinedCrew;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> SplitCrew;
    float ReachTime=0.f;
    bool bPosePlaced=false;
};
