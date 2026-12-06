#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoastStage.generated.h"

class UMaterialInterface;
class UStaticMesh;

/** One centimeter-scale ferry terminal. Its uninterrupted public deck is at local Z=0. */
UCLASS()
class LORECOAST_API ACoastStage : public AActor
{
    GENERATED_BODY()

public:
    ACoastStage();
    virtual void OnConstruction(const FTransform& Transform) override;

protected:
    virtual void BeginPlay() override;

private:
    void BuildStage();

    UPROPERTY()
    TObjectPtr<UStaticMesh> UnitBox;
    UPROPERTY()
    TObjectPtr<UStaticMesh> UnitCylinder;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> PreviewMaterial;
};
