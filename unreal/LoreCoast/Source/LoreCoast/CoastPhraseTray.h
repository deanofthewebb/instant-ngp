#pragma once

#include "CoreMinimal.h"
#include "CoastNinePuzzle.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"

class UStaticMesh;
class UStaticMeshComponent;

// Shared set pieces for the map room's listening missions (Nine's bench, Ten's windows).
namespace CoastBench
{
// Toy scale shared with the crew at the map room; one 80 cm cell is 21.6 cm here.
constexpr double Scale=.27, Cell=80.*Scale;

template<class T> T* Part(AActor& Owner,USceneComponent* Parent)
{
    T* C=NewObject<T>(&Owner);Owner.AddInstanceComponent(C);C->SetupAttachment(Parent);C->RegisterComponent();return C;
}
UStaticMesh* BasicShape(const TCHAR* Name);
UStaticMesh* Model(const TCHAR* Role,const FString& Suffix);
UStaticMeshComponent* Shape(AActor& Owner,USceneComponent* Parent,UStaticMesh* Mesh,FVector Position);
UStaticMeshComponent* Solid(AActor& Owner,USceneComponent* Parent,UStaticMesh* Mesh,FVector At,FVector Size,
    FColor Color,float Metal=0.f,float Rough=.56f);
UStaticMeshComponent* Rod(AActor& Owner,USceneComponent* Parent,FVector A,FVector B,double Radius,FColor Color);
FLinearColor SoundColor(FCoastNinePuzzle::ESound Sound);

// Five brass cups, each holding a rope knock, a water slap or a small ferry horn.
struct FTray
{
    TWeakObjectPtr<UStaticMeshComponent> Token[5][3], Cup[5];
    void Build(AActor& Owner,USceneComponent* Root,FVector FirstSlot,FVector Step);
    // Sounding is the slot now playing (-1 for none); Open lights the cups for choosing.
    void Show(const FCoastNinePuzzle::FPhrase& Phrase,int Sounding,bool Open);
};
}
