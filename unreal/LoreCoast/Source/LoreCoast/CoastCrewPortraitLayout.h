#pragma once

// Pure layout arithmetic shared by the runtime and the portable geometry test.
// Pixel bounds match SourceArt/UI/CrewAlbum/atlas-manifest.json.
namespace CoastCrewPortraitLayout
{
inline constexpr int Count = 100;
inline constexpr int PageCount = 7;
inline constexpr int AtlasSize = 1024;
inline constexpr int Columns = 4;
inline constexpr int Rows = 4;
inline constexpr int Stride = 256;
inline constexpr int Padding = 4;
inline constexpr int PortraitSize = 248;
inline constexpr int PerPage = Columns * Rows;

struct FRegion
{
    int Page;
    int X;
    int Y;
    int Width;
    int Height;
    constexpr bool IsValid() const { return Page >= 0 && Page < PageCount; }
};

constexpr FRegion GetRegion(int Number)
{
    if (Number < 1 || Number > Count) return {-1, 0, 0, 0, 0};
    const int Index = Number - 1;
    const int Slot = Index % PerPage;
    return {Index / PerPage, (Slot % Columns) * Stride + Padding,
            (Slot / Columns) * Stride + Padding, PortraitSize, PortraitSize};
}
}
