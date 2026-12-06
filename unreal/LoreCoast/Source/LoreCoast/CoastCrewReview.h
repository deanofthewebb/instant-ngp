#pragma once

#include "CoreTypes.h"

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"

class ACoastCrewDock;
class SWidget;

struct FCoastCrewReview
{
    enum class EStep { Select, Split, BoardOne, RestoreOne, Mix, BoardFour, Welcome, RestoreFive, Done };
    EStep Step = EStep::Select;
    FString Slot;
    TWeakObjectPtr<ACoastCrewDock> Dock;
    bool bIssued = false;
    bool bReopened = false;

    const TCHAR* Name() const;
    bool NeedsNewWorld() const;
    bool CheckFresh(ACoastCrewDock& Actor, FString& Error);
    bool CheckUnlock(FString& Error) const;
    bool Stage(ACoastCrewDock& Actor, FString& Error);
    FString Evidence() const;
    bool VisibleControls(const TSharedRef<SWidget>& Window) const;
    void Next();
};
#endif
