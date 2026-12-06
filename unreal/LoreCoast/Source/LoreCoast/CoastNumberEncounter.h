#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoastNumberPuzzle.h"
#include "CoastNumberEncounter.generated.h"

class UMaterialInterface;
class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class LORECOAST_API ACoastNumberEncounter : public AActor
{
    GENERATED_BODY()

public:
    ACoastNumberEncounter();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    void Join();
    void Split();
    bool CanJoin() const;
    bool CanSplit() const;
    FText GetObjective() const;

private:
    FVector GetUnitPosition(int32 Index) const;
    void StartMove();
    void ShowResult();
    void SetColor(UStaticMeshComponent* Mesh, FLinearColor Color);

    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Units;
    UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> Numberlings;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> DoubleContact;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SingleContact;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Lantern;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SignalArm;
    UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
    UPROPERTY() TObjectPtr<UMaterialInterface> ColorMaterial;

    FCoastNumberPuzzle Puzzle;
    TArray<FVector> MoveStarts;
    float MoveProgress = 1.0f;
};
