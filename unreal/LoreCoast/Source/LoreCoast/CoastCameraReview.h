#pragma once

#include "CoreTypes.h"

class ACoastRoleSession;

namespace LoreCoastCameraReview
{
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void StartIfRequested(ACoastRoleSession& Session);
#else
inline void StartIfRequested(ACoastRoleSession&) {}
#endif
}
