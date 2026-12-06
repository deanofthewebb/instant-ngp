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
    bool HasWaitingFerry() const;
    FVector FerryPosition() const;
    void SetBoardingLamp(float Level);
    class UAudioComponent* SoundFerryHorn();
    virtual void OnConstruction(const FTransform& Transform) override;

protected:
    virtual void BeginPlay() override;

private:
    void BuildStage();

    UPROPERTY() TObjectPtr<class UStaticMeshComponent> WaitingFerry;
    UPROPERTY() TObjectPtr<class UPointLightComponent> BoardingLight;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> BoardingGlass;
    UPROPERTY() TObjectPtr<class USoundWave> FerryHorn;
    UPROPERTY() TObjectPtr<class USoundAttenuation> FerryAttenuation;

    UPROPERTY()
    TObjectPtr<UStaticMesh> UnitBox;
    UPROPERTY()
    TObjectPtr<UStaticMesh> UnitCylinder;
    UPROPERTY()
    TObjectPtr<UMaterialInterface> PreviewMaterial;
};
