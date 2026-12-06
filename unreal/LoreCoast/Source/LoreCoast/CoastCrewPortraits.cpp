#include "CoastCrewPortraits.h"

#include "Engine/Texture2D.h"
#include "UObject/UObjectGlobals.h"

namespace
{
TUniquePtr<FCoastCrewPortraits> CrewPortraits;
}

FCoastCrewPortraits& FCoastCrewPortraits::Get()
{
    check(IsInGameThread());
    if (!CrewPortraits) CrewPortraits.Reset(new FCoastCrewPortraits());
    return *CrewPortraits;
}

void FCoastCrewPortraits::Shutdown()
{
    // Called during game-module shutdown, after its viewport widgets are removed.
    CrewPortraits.Reset();
}

bool FCoastCrewPortraits::LoadPage(int32 Page)
{
    using namespace CoastCrewPortraitLayout;
    check(Page >= 0 && Page < PageCount);
    if (bPageAttempted[Page]) return Textures[Page] != nullptr;
    bPageAttempted[Page] = true;

    const FString AssetName = FString::Printf(TEXT("T_CrewPortraits_%02d"), Page);
    const FString Path = FString::Printf(TEXT("/Game/Coast/UI/CrewAlbum/%s.%s"), *AssetName, *AssetName);
    UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, *Path);
    if (!Texture)
    {
        UE_LOG(LogTemp, Error, TEXT("Crew Album portrait page missing: %s. Run the existing asset preparation before cook."), *Path);
        return false;
    }
    Textures[Page] = Texture;

    // All brushes in a page share the same cooked GPU texture. No per-card image copy.
    const int32 First = Page * PerPage + 1;
    const int32 Last = FMath::Min(Count, First + PerPage - 1);
    for (int32 Number = First; Number <= Last; ++Number)
    {
        const FRegion Region = GetRegion(Number);
        FSlateBrush& Brush = Brushes[Number - 1];
        Brush.DrawAs = ESlateBrushDrawType::Image;
        Brush.ImageType = ESlateBrushImageType::FullColor;
        Brush.ImageSize = FVector2D(PortraitSize, PortraitSize);
        Brush.TintColor = FSlateColor(FLinearColor::White);
        Brush.SetResourceObject(Texture);
        Brush.SetUVRegion(FBox2f(
            FVector2f(float(Region.X) / AtlasSize, float(Region.Y) / AtlasSize),
            FVector2f(float(Region.X + Region.Width) / AtlasSize, float(Region.Y + Region.Height) / AtlasSize)));
    }
    return true;
}

const FSlateBrush* FCoastCrewPortraits::GetBrush(int32 Number)
{
    check(IsInGameThread());
    const CoastCrewPortraitLayout::FRegion Region = CoastCrewPortraitLayout::GetRegion(Number);
    if (!Region.IsValid() || !LoadPage(Region.Page)) return nullptr;
    return &Brushes[Number - 1];
}

void FCoastCrewPortraits::AddReferencedObjects(FReferenceCollector& Collector)
{
    for (TObjectPtr<UTexture2D>& Texture : Textures) Collector.AddReferencedObject(Texture);
}

FString FCoastCrewPortraits::GetReferencerName() const
{
    return TEXT("FCoastCrewPortraits");
}
