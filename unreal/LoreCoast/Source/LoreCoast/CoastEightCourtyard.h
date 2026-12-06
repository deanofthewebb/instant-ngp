#pragma once

#include "CoreMinimal.h"
#include "CoastEightPuzzle.h"
#include "CoastPaperProjection.h"
#include "GameFramework/Actor.h"
#include "CoastEightCourtyard.generated.h"

class ACoastMapRoom;
class APlayerController;
class UCameraComponent;
class UDynamicMeshComponent;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMeshComponent;
class SWidget;

UCLASS()
class LORECOAST_API ACoastEightCourtyard : public AActor
{
    GENERATED_BODY()
public:
    ACoastEightCourtyard();
    static bool Enter(ACoastMapRoom& Room);
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool IsCurrent() const;
    static bool HasSavedShade();
    void Use(FCoastEightPuzzle::EAction Action);
    void Back();
    int PickWheel(FVector2D Normalized) const;

private:
    void Open(ACoastMapRoom& Room);
    void Build();
    void BuildCast();
    void Controls();
    void Draw(float Dt);
    void PoseCast(float Dt);
    void Write();
    FText Hint() const;
    static bool Restore(const FString& Name,FCoastEightPuzzle& Destination);
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    void Review(float Dt);
    bool ReviewWheelPull(int Side,int Direction);
    TWeakPtr<SWidget> ReviewPullArea;
    int ReviewStep=0;
    float ReviewTime=0.f;
    bool bReview=false;
#endif
    FCoastEightPuzzle Puzzle;
    FCoastPaperProjection Projectors[2];
    FString Slot;
    TSharedPtr<SWidget> Panel;
    TWeakObjectPtr<ACoastMapRoom> MapRoom;
    TWeakObjectPtr<APlayerController> Player;
    UPROPERTY() TObjectPtr<UCameraComponent> Lens;
    TWeakObjectPtr<USceneComponent> Hem[2],Drum[2],Fabric[2];
    TWeakObjectPtr<UMaterialInstanceDynamic> Linen[2],Ink[2];
    TWeakObjectPtr<USceneComponent> Units[8], Features[3];
    TWeakObjectPtr<UStaticMeshComponent> HeroSkin[8],FourSkin[8];
    FVector From[8]{},FourFloor[2]{};
    float Depth[2]={8.f,8.f},CastTime=0.f;
    int Pose=-1;
    bool bTransition=false,bJoined=true,bArt=true,bReadOnly=false,bWriteFailed=false;
};
