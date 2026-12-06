#pragma once

#include "CoreMinimal.h"
#include "CoastDockPassengers.generated.h"

class UStaticMesh;

USTRUCT()
struct FCoastDockSkin
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<UStaticMesh> Body;
    UPROPERTY() TObjectPtr<UStaticMesh> Feet;
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Arms;
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Tiers;
    bool Ready = false;
};
