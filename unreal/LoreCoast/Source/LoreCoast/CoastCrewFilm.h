#pragma once

#include "CoreTypes.h"

class ACoastCrewDock;

namespace LoreCoastCrewFilm
{
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
bool IsRequested();
void StartIfRequested(ACoastCrewDock& Dock);
#else
inline bool IsRequested() { return false; }
inline void StartIfRequested(ACoastCrewDock&) {}
#endif
}
