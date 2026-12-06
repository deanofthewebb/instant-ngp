#pragma once

#include "CoreTypes.h"

class UWorld;

namespace LoreCoastAlbumReview
{
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
void StartIfRequested(UWorld& World);
#else
inline void StartIfRequested(UWorld&) {}
#endif
}
