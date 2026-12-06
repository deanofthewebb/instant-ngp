#pragma once

// Album presentation derived from the existing crew checkpoint. Reading the
// album has no progression effect and introduces no new save format or ledger.
enum class ECoastAlbumEntryState
{
    Story,
    AtTheFerry,
    Formation,
    InCrew
};

constexpr ECoastAlbumEntryState CoastAlbumEntryState(
    int Number, bool bHasShoreCrew, bool bHasFive) noexcept
{
    if (Number >= 1 && Number <= 3)
        return bHasShoreCrew ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheFerry;
    if (Number == 4)
        return bHasShoreCrew ? ECoastAlbumEntryState::Formation : ECoastAlbumEntryState::Story;
    if (Number == 5)
        return bHasFive ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheFerry;
    return ECoastAlbumEntryState::Story;
}
