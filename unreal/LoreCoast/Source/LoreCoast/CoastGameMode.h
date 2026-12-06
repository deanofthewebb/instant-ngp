#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "CoastGameMode.generated.h"

UCLASS()
class LORECOAST_API ACoastGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ACoastGameMode();
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    virtual void StartPlay() override;
};

UCLASS()
class LORECOAST_API ACoastViewPawn : public APawn
{
    GENERATED_BODY()

public:
    ACoastViewPawn();
    virtual void BeginPlay() override;
    void Travel(float RightCm, float ForwardCm);
    void ReturnToSignal();
    bool IsAtSignal() const;

private:
    void UpdateView();
    UPROPERTY() TObjectPtr<class UCameraComponent> PierCamera;
    FVector2D FeetXY{110, -2520};
};
