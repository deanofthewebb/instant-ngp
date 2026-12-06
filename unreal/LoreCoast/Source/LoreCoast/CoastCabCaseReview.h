#pragma once

#include "CoreTypes.h"

class ACoastCrewDock;

namespace LoreCoastCabCaseReview
{
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
bool IsRequested();
void StartFromDock(ACoastCrewDock& Dock);
#else
inline bool IsRequested() { return false; }
#endif
}
