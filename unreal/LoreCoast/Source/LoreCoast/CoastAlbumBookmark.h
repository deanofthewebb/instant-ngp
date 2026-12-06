#pragma once

#include "CoreTypes.h"

/** A reader's saved place in the album, independent of either sibling's crew. */
struct FCoastAlbumBookmark
{
    static int32 Read();
    static bool Write(int32 Number);
};
