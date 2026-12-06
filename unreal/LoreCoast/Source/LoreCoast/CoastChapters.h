#pragma once

#include "CoreMinimal.h"

class ACoastMapRoom;
class UWorld;

// The main missions that open from the map room, in story order. Each chapter is
// one actor: the map room unlocks it when the main mission before it is complete.
namespace CoastChapters
{
    // True when the main mission before Number has been completed in this save. Reads the save.
    LORECOAST_API bool Unlocked(int32 Number);
    // True when main mission Number has been completed in this save. Reads the save.
    LORECOAST_API bool Complete(int32 Number);
    // The same answers for drawing: read from disk at most twice a second.
    LORECOAST_API bool UnlockedCached(int32 Number);
    LORECOAST_API bool CompleteCached(int32 Number);

    // Chapters 24 and later share one kind of map-room button and album entry.
    LORECOAST_API int32 LaterCount();
    LORECOAST_API int32 LaterNumber(int32 Index);
    LORECOAST_API bool IsLater(int32 Number);
    LORECOAST_API FText ButtonLabel(int32 Number);
    LORECOAST_API FText AlbumPlace(int32 Number);
    LORECOAST_API FText AlbumMeet(int32 Number);
    LORECOAST_API FText AlbumKept(int32 Number);
    // Opens chapter Number from the map room; false if it would not open.
    LORECOAST_API bool Visit(int32 Number,ACoastMapRoom& Room);
    // One bit for each later chapter that is complete: bit N for mission N.
    LORECOAST_API uint64 LaterKept();
    // The first later chapter that is open and not yet complete, or 0.
    LORECOAST_API int32 NextOpenCached();
    // True when the last main mission is complete.
    LORECOAST_API bool StoryCompleteCached();
#if PLATFORM_MAC && UE_BUILD_DEVELOPMENT
    // In a combined scripted review: true when the review of the chapter after Number was also asked for.
    LORECOAST_API bool WantsNextReview(int32 Number);
    // Opens the chapter after Number from the map room and starts its review; false if it would not open.
    LORECOAST_API bool EnterNext(int32 Number,ACoastMapRoom& Room);
    // With -LoreCoastChapter=N: writes complete saves for everything before N, opens the map room and
    // enters chapter N, whose own review flag starts its review. Returns false when the flag is absent.
    // Also -LoreCoastMapRoomAt=N: every chapter before N saved complete (0: all of them), then the map
    // room held on screen, first with its next place and then with the opened places shown.
    LORECOAST_API bool StartReviewAt(UWorld& World);
#endif
}
