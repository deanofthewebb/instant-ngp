#pragma once

#include "Components/SkeletalMeshComponent.h"
#include "CoastBobMotion.h"
#include "CoastExplorerComponent.generated.h"

class UAnimSequence;

/** A locally supplied, grounded character with a distance-driven walk cycle. */
UCLASS()
class LORECOAST_API UCoastExplorerComponent : public USkeletalMeshComponent
{
    GENERATED_BODY()
public:
    UCoastExplorerComponent();
    static bool IsRequested();
    static FString RoleDataDirectory();
    bool LoadRole(FName RoleKey);
    void MoveBy(const FVector2D& WorldDelta);
    FName ActiveRoleKey() const { return LoadedRole; }
    bool HasRole() const { return Walk != nullptr; }
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick) override;
private:
    virtual void FinalizeBoneTransform() override;
    FCoastBobMotion Bob;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Walk;
    FName LoadedRole;
    float StrideCm = 39.f;
    float Cycle = 0.f;
    TOptional<double> FacingYaw;
    double TurnRate = 0.;
    double LastMove = 0.;
    bool bWalking = false;
    bool bReportedMovement = false;
};
