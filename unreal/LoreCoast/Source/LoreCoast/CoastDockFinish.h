#pragma once

#include "Math/Color.h"

class UStaticMeshComponent;

void CoastDockFinish(UStaticMeshComponent* Part, FLinearColor Color, float Roughness = .53f,
                     float Metallic = 0.f, float Glow = 0.f);
