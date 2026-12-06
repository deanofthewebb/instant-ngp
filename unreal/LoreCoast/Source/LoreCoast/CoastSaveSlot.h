#pragma once

#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"

// A named development playtest can restart with its own three related saves.
inline FString CoastSaveSlot(const TCHAR* Base)
{
#if UE_BUILD_DEVELOPMENT
#if PLATFORM_MAC
    if (FParse::Param(FCommandLine::Get(), TEXT("LoreCoastLanternFilm")))
    {
        static const FString LanternRun = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        return FString(Base) + TEXT("_LanternQA_") + LanternRun;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("LoreCoastCabReview")))
    {
        static const FString CabRun = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        return FString(Base) + TEXT("_CabQA_") + CabRun;
    }
    FString CameraLead;
    if (FParse::Value(FCommandLine::Get(), TEXT("LoreCoastCameraLead="), CameraLead))
    {
        static const FString CameraRun = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        return FString(Base) + TEXT("_CameraQA_") + CameraRun;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("LoreCoastAlbumReview")))
    {
        static const FString AlbumRun = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        return FString(Base) + TEXT("_AlbumQA_") + AlbumRun;
    }
#endif
    FString Session;
    if (FParse::Value(FCommandLine::Get(), TEXT("LoreCoastPlaytest="), Session) && !Session.IsEmpty())
        return FString::Printf(TEXT("%s_Playtest_%08x"), Base, FCrc::StrCrc32(*Session));
#endif
    return Base;
}
