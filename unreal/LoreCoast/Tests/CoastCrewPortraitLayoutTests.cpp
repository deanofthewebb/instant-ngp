#include "../Source/LoreCoast/CoastCrewPortraitLayout.h"
#include <array>
#include <cassert>
#include <cstdio>

int main()
{
    using namespace CoastCrewPortraitLayout;
    static_assert(PortraitSize + Padding * 2 == Stride);
    static_assert(Columns * Stride == AtlasSize && Rows * Stride == AtlasSize);
    static_assert(GetRegion(1).X == 4 && GetRegion(16).X == 772);
    static_assert(GetRegion(17).Page == 1 && GetRegion(100).Page == 6);
    assert(!GetRegion(0).IsValid() && !GetRegion(101).IsValid());
    std::array<bool, PageCount * PerPage> occupied{};
    std::array<int, PageCount> counts{};
    for (int number = 1; number <= Count; ++number)
    {
        const auto region = GetRegion(number);
        assert(region.IsValid());
        assert(region.X >= Padding && region.Y >= Padding);
        assert(region.X + region.Width + Padding <= AtlasSize);
        assert(region.Y + region.Height + Padding <= AtlasSize);
        assert(region.Width == PortraitSize && region.Height == PortraitSize);
        const int slot = region.Page * PerPage + ((region.Y - Padding) / Stride) * Columns + (region.X - Padding) / Stride;
        assert(!occupied[slot]);
        occupied[slot] = true;
        ++counts[region.Page];
    }
    for (int page = 0; page < PageCount - 1; ++page) assert(counts[page] == 16);
    assert(counts.back() == 4);
    std::puts("PASS:100 distinct valid portrait regions; seven bounded atlas pages");
}
