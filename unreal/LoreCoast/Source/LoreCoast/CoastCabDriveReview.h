#pragma once

#include "CoreTypes.h"
class ACoastCabJourney;

struct FCoastCabDriveReview
{
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    static void StartIfRequested(ACoastCabJourney& Journey);
#else
    static void StartIfRequested(ACoastCabJourney&) {}
#endif
};
