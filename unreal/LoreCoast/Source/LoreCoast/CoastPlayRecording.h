#pragma once

#include "CoreTypes.h"

class UWorld;

namespace LoreCoastPlayRecording
{
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void OnManualJoin(UWorld& World);
#else
inline void OnManualJoin(UWorld&) {}
#endif
}
