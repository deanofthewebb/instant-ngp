#include "../Source/LoreCoast/LoreCrewAlbumContent.h"
#include <cassert>
#include <iostream>
#include <set>
#include <string_view>

static bool IsValidUTF8(std::string_view Text)
{
    for (std::size_t I = 0; I < Text.size();)
    {
        const auto Byte = static_cast<unsigned char>(Text[I++]);
        if (Byte < 0x80) continue;
        unsigned Code = 0;
        int Remaining = 0;
        unsigned Minimum = 0;
        if (Byte >= 0xC2 && Byte <= 0xDF) { Code = Byte & 0x1F; Remaining = 1; Minimum = 0x80; }
        else if (Byte >= 0xE0 && Byte <= 0xEF) { Code = Byte & 0x0F; Remaining = 2; Minimum = 0x800; }
        else if (Byte >= 0xF0 && Byte <= 0xF4) { Code = Byte & 0x07; Remaining = 3; Minimum = 0x10000; }
        else return false;
        while (Remaining--)
        {
            if (I == Text.size()) return false;
            const auto Next = static_cast<unsigned char>(Text[I++]);
            if ((Next & 0xC0) != 0x80) return false;
            Code = (Code << 6) | (Next & 0x3F);
        }
        if (Code < Minimum || Code > 0x10FFFF || (Code >= 0xD800 && Code <= 0xDFFF)) return false;
    }
    return true;
}

int main()
{
    static_assert(LoreCrewAlbum::Entries.size() == 100);
    std::set<std::string_view> Names;
    for (int Number = 1; Number <= 100; ++Number)
    {
        const auto* Entry = LoreCrewAlbum::Find(Number);
        assert(Entry && Entry == &LoreCrewAlbum::Entries[Number - 1]);
        assert(Entry->Number == Number);
        for (const char* Field : {Entry->Name, Entry->Title, Entry->Role, Entry->Clue})
        {
            assert(Field && Field[0]);
            assert(IsValidUTF8(Field));
            assert(std::string_view(Field).find_first_not_of(" \t\r\n") != std::string_view::npos);
        }
        assert(Names.insert(Entry->Name).second);
    }
    assert(!LoreCrewAlbum::Find(-1));
    assert(!LoreCrewAlbum::Find(0));
    assert(!LoreCrewAlbum::Find(101));
    std::cout << "All 100 album entries have unique names, stable lookups and nonempty valid UTF-8 content.\n";
}
