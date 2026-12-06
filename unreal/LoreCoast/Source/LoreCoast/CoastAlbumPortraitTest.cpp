#if WITH_DEV_AUTOMATION_TESTS

#include "CoastCrewPortraitLayout.h"
#include "CoastCrewPortraits.h"
#include "Engine/Texture2D.h"
#include "Misc/AutomationTest.h"
#include "Styling/SlateBrush.h"
#include "UObject/GarbageCollection.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCoastAlbumPortraitTest, "LoreCoast.Album.PortraitAssets",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FCoastAlbumPortraitTest::RunTest(const FString& Parameters)
{
    namespace Layout = CoastCrewPortraitLayout;
    FCoastCrewPortraits& Portraits = FCoastCrewPortraits::Get();
    TestNull(TEXT("Zero has no portrait"), Portraits.GetBrush(0));
    TestNull(TEXT("No portrait beyond One Hundred"), Portraits.GetBrush(Layout::Count + 1));

    TArray<TWeakObjectPtr<UTexture2D>> Pages;
    Pages.SetNum(Layout::PageCount);
    for (int32 Number = 1; Number <= Layout::Count; ++Number)
    {
        const FSlateBrush* Brush = Portraits.GetBrush(Number);
        const FString Label = FString::Printf(TEXT("Portrait %d"), Number);
        if (!TestNotNull(Label, Brush)) return false;
        UTexture2D* Texture = Cast<UTexture2D>(Brush->GetResourceObject());
        if (!TestNotNull(Label + TEXT(" has a packaged texture"), Texture)) return false;

        const auto Region = Layout::GetRegion(Number);
        if (Pages[Region.Page].IsValid())
        {
            TestTrue(Label + TEXT(" shares its page texture"), Pages[Region.Page].Get() == Texture);
        }
        else
        {
            Pages[Region.Page] = Texture;
#if WITH_EDITOR
            // A freshly loaded editor texture exposes a 32px placeholder until its build completes.
            Texture->BlockOnAnyAsyncBuild();
#endif
            TestEqual(Label + TEXT(" texture width"), Texture->GetSizeX(), Layout::AtlasSize);
            TestEqual(Label + TEXT(" texture height"), Texture->GetSizeY(), Layout::AtlasSize);
        }
        const FBox2f UV = Brush->GetUVRegion();
        const float Scale = 1.0f / Layout::AtlasSize;
        const bool CorrectRegion = UV.bIsValid &&
            FMath::Abs(UV.Min.X - Region.X * Scale) < KINDA_SMALL_NUMBER &&
            FMath::Abs(UV.Min.Y - Region.Y * Scale) < KINDA_SMALL_NUMBER &&
            FMath::Abs(UV.Max.X - (Region.X + Region.Width) * Scale) < KINDA_SMALL_NUMBER &&
            FMath::Abs(UV.Max.Y - (Region.Y + Region.Height) * Scale) < KINDA_SMALL_NUMBER;
        TestTrue(Label + TEXT(" samples its assigned cell inside the gutter"), CorrectRegion);
    }

    CollectGarbage(RF_NoFlags);
    for (int32 Page = 0; Page < Pages.Num(); ++Page)
    {
        const int32 FirstNumber = Page * Layout::Columns * Layout::Rows + 1;
        const FSlateBrush* Brush = Portraits.GetBrush(FirstNumber);
        TestTrue(FString::Printf(TEXT("Page %d survives collection while referenced by the album"), Page),
            Pages[Page].IsValid() && Brush && Brush->GetResourceObject() == Pages[Page].Get());
    }
    return true;
}

#endif
