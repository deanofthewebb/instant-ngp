#pragma once

#include "CoreMinimal.h"

class UDynamicMeshComponent;

// Shared construction for the two-window fold and handheld recorder. Both
// scenes use the same geometry, scale and materials as the playable openings.
void CoastBuildQuayInstruments(UObject* Owner, UDynamicMeshComponent* Hull,
    const TArray<TObjectPtr<UDynamicMeshComponent>>& Flaps, UDynamicMeshComponent* Handset,
    UDynamicMeshComponent* Lectern = nullptr, UDynamicMeshComponent* SignalBands = nullptr);
