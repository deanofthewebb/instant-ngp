#pragma once

#include "CoreTypes.h"

class UWorld;

namespace LoreCoastLanternFilm
{
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
bool IsRequested();
void StartIfRequested(UWorld& World);
#else
inline bool IsRequested() { return false; }
inline void StartIfRequested(UWorld&) {}
#endif
}
