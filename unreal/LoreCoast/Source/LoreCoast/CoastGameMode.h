#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "CoastFerryAnswer.h"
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
    void RestorePierPosition(FVector2D Position);
    bool SetExplorerRole(FName RoleKey);
    bool IsAtSignal() const;
    void StartFerryAnswer(class ACoastNumberEncounter& Encounter);
    void SkipFerryAnswer();
    bool IsFerryAnswerPlaying() const { return Answer.Active; }
    bool IssuedFerryHorn() const { return bHornPlayed; }
    const FCoastFerryAnswer& FerryAnswer() const { return Answer; }
    void LimitFerryReviewTo(float Seconds) { ReviewLimit = Seconds; }
    FTransform ViewTransform() const;
    float ViewFOV() const;
    virtual void Tick(float DeltaSeconds) override;

private:
    void UpdateView();
    void AimCut(const FVector& Camera, const FVector& Target, float FieldOfView);
    void EndFerryAnswer();
    FCoastFerryAnswer Answer;
    FTransform SavedCamera;
    float SavedFOV = 65.f;
    float ReviewLimit = FCoastFerryAnswer::End;
    bool bHornPlayed = false;
    TWeakObjectPtr<class ACoastNumberEncounter> AnswerEncounter;
    TWeakObjectPtr<class ACoastStage> AnswerStage;
    TWeakObjectPtr<class UAudioComponent> HornAudio;
    UPROPERTY() TObjectPtr<class UCameraComponent> PierCamera;
    UPROPERTY() TObjectPtr<class UCoastExplorerComponent> Explorer;
    FVector2D FeetXY{110, -2520};
};
