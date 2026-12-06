#pragma once

#include "CoreTypes.h"

class UWorld;

namespace LoreCoastPlayRecording
{
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
bool StartCrewFilm(UWorld& World);
bool ScriptedAction(const TCHAR* Action);
bool StartCameraReview(UWorld& World);
void FinishCameraReview(bool Success);
void FinishCrewFilm(bool Success);
void OnManualJoin(UWorld& World);
void OnManualStoryChoice(UWorld& World, bool bLocalRolesReady);
#else
inline void OnManualJoin(UWorld&) {}
inline void OnManualStoryChoice(UWorld&, bool) {}
#endif
}
