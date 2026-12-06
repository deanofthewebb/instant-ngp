#if WITH_DEV_AUTOMATION_TESTS

#include "CoastCrewPuzzle.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/Guid.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCoastCrewSaveTest, "LoreCoast.Crew.RestoreDock",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FCoastCrewSaveTest::RunTest(const FString& Parameters)
{
    // Never overwrite a player's local slot, even when this test runs in their editor.
    const FString Slot = TEXT("LoreCoastCrewTest-") + FGuid::NewGuid().ToString();
    FCoastCrewPuzzle Session;
    Session.EarnShoreCrew();
    Session.SplitThree();
    Session.MixTwos();
    Session.Board(1);
    const auto Record = Session.Encode();
    TArray<uint8> Payload;
    Payload.Append(Record.data(), int32(Record.size()));
    if (!TestTrue(TEXT("Wrote dock checkpoint"), UGameplayStatics::SaveDataToSlot(Payload, Slot, 0))) return false;

    TArray<uint8> Bytes;
    const bool bLoaded = UGameplayStatics::LoadDataFromSlot(Bytes, Slot, 0);
    const bool bRemoved = UGameplayStatics::DeleteGameInSlot(Slot, 0);
    TestTrue(TEXT("Removed isolated test slot"), bRemoved);
    if (!TestTrue(TEXT("Read checkpoint"), bLoaded) ||
        !TestEqual(TEXT("Checkpoint bytes"), Bytes.Num(), int32(Record.size()))) return false;
    FCoastCrewPuzzle::FRecord Saved{};
    FMemory::Memcpy(Saved.data(), Bytes.GetData(), Saved.size());
    FCoastCrewPuzzle Restored;
    TestTrue(TEXT("Decoded checkpoint"), FCoastCrewPuzzle::Decode(Saved, Restored));
    TestTrue(TEXT("Original One already aboard"), Restored.Boarded() == 16 && !Restored.CanBoard(1));
    TestTrue(TEXT("Board remaining Four and welcome Five"), Restored.Board(0) && Restored.WelcomeFive());
    return true;
}
#endif
