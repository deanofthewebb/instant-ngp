#include "CoastAlbumBookmark.h"
#include "CoastSaveSlot.h"

#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/Guid.h"
#endif

namespace
{
    constexpr const TCHAR* BookmarkSlot = TEXT("LoreCoastAlbumBookmark01");
    constexpr uint8 BookmarkVersion = 1;
    constexpr int32 LastCharacter = 100;

    int32 ReadBookmark(const FString& Slot)
    {
        if (!UGameplayStatics::DoesSaveGameExist(Slot, 0)) return 0;
        TArray<uint8> Record;
        if (UGameplayStatics::LoadDataFromSlot(Record, Slot, 0) &&
            Record.Num() == 2 && Record[0] == BookmarkVersion && Record[1] <= LastCharacter)
        {
            return Record[1];
        }
        return 0;
    }

    bool WriteBookmark(const FString& Slot, int32 Number)
    {
        if (Number < 0 || Number > LastCharacter)
        {
            return false;
        }
        const TArray<uint8> Record{BookmarkVersion, static_cast<uint8>(Number)};
        return UGameplayStatics::SaveDataToSlot(Record, Slot, 0);
    }
}

int32 FCoastAlbumBookmark::Read()
{
    return ReadBookmark(CoastSaveSlot(BookmarkSlot));
}

bool FCoastAlbumBookmark::Write(int32 Number)
{
    return WriteBookmark(CoastSaveSlot(BookmarkSlot), Number);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCoastAlbumBookmarkTest, "LoreCoast.Album.Bookmark",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FCoastAlbumBookmarkTest::RunTest(const FString& Parameters)
{
    const FString Slot = TEXT("LoreCoastAlbumTest-") + FGuid::NewGuid().ToString();
    TestEqual(TEXT("Missing bookmark opens at the beginning"), ReadBookmark(Slot), 0);
    TestTrue(TEXT("Bookmark the last page"), WriteBookmark(Slot, 100));
    TestEqual(TEXT("A new reader can return to the last page"), ReadBookmark(Slot), 100);
    TestFalse(TEXT("Reject an unknown character"), WriteBookmark(Slot, 101));
    TestEqual(TEXT("A rejected selection leaves the bookmark alone"), ReadBookmark(Slot), 100);
    TestTrue(TEXT("Clear the bookmark"), WriteBookmark(Slot, 0));
    TestEqual(TEXT("Return to the beginning after clearing"), ReadBookmark(Slot), 0);
    const TArray<uint8> UnknownRecord{255, 42};
    TestTrue(TEXT("Write a future record in the isolated slot"), UGameplayStatics::SaveDataToSlot(UnknownRecord, Slot, 0));
    TestEqual(TEXT("A newer format does not select an arbitrary character"), ReadBookmark(Slot), 0);
    TestTrue(TEXT("Remove test bookmark"), UGameplayStatics::DeleteGameInSlot(Slot, 0));
    return true;
}
#endif
