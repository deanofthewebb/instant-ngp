#pragma once

#include "CoreTypes.h"

#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"

class ACoastCrewDock;
class SWidget;

struct FCoastCrewReview
{
    enum class EStep { Select, DirectTwo, MidPivot, DirectBoth, DirectWelcome, DirectRestart, ThreeFirst, ReverseBoth, RestoreReverse, ResetForSplit,
        Split, BoardOne, RestoreOne, Mix, BoardFour, Welcome, RestoreFive,
        OpenWorkshop, Paper, Sound, Reorder, Replay, RestoreWorkshop, Done };
    EStep Step = EStep::Select;
    FString Slot;
    TWeakObjectPtr<ACoastCrewDock> Dock;
    bool bIssued = false;
    bool bReopened = false;
    bool bIncludeWorkshop = false;
    int32 QuayCommand = 0;
    uint32 CellObjects[5]{};
    int32 PlayedPaperPulse = -1;
    FVector PaperAtRest = FVector::ZeroVector;
    FVector ShadowAtRest = FVector::ZeroVector;
    double PaperShadowRise = 0.;

    const TCHAR* Name() const;
    bool NeedsNewWorld() const;
    bool CheckFresh(ACoastCrewDock& Actor, FString& Error);
    bool CheckUnlock(FString& Error) const;
    bool Stage(ACoastCrewDock& Actor, FString& Error);
    bool StageWorkshop(ACoastCrewDock& Actor, FString& Error);
    FString Evidence() const;
    bool VisibleControls(const TSharedRef<SWidget>& Window) const;
    void Next();
};
#endif
