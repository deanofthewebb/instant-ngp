#pragma once

// Album membership follows the player’s dock, cab and paper-theatre checkpoints.
enum class ECoastAlbumEntryState
{
    Story,
    AtTheFerry,
    Formation,
    InCrew,
    AtTheCabStand,
    AtTheTheatre,
    AtTheCourtyard,
    AtTheBench,
    AtTheWindows,
    AtTheCrane,
    AtTheWorkbench,
    AtTheLock,
    AtTheGarden,
    AtTheOverlook,
    AtTheNextPlace
};

constexpr ECoastAlbumEntryState CoastAlbumEntryState(
    int Number, bool bHasShoreCrew, bool bHasFive, bool bHasSix = false,
    bool bAtSevenTheatre = false, bool bHasSeven = false, bool bHasEight = false, bool bHasNine = false, bool bHasTen = false, bool bHasTwelve = false, bool bHasFifteen = false, bool bHasEighteen = false, bool bHasTwenty = false, bool bHasTwentyOne = false,
    unsigned long long LaterKept = 0) noexcept
{
    if (Number >= 1 && Number <= 3)
        return bHasShoreCrew ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheFerry;
    if (Number == 4)
        return bHasShoreCrew ? ECoastAlbumEntryState::Formation : ECoastAlbumEntryState::Story;
    if (Number == 5)
        return bHasFive ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheFerry;
    if (Number == 6 && bHasFive)
        return bHasSix ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheCabStand;
    if (Number == 7 && bHasFive && bHasSix && bAtSevenTheatre)
        return bHasSeven ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheTheatre;
    if (Number == 8 && bHasFive && bHasSix && bAtSevenTheatre && bHasSeven)
        return bHasEight ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheCourtyard;
    // Nine waits at the listening bench once Seven has joined; the courtyard is optional.
    if (Number == 9 && bHasFive && bHasSix && bAtSevenTheatre && bHasSeven)
        return bHasNine ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheBench;
    // Ten waits at the duet windows once Nine has kept a phrase.
    if (Number == 10 && bHasFive && bHasSix && bAtSevenTheatre && bHasSeven && bHasNine)
        return bHasTen ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheWindows;
    // Twelve waits beside the crane in the dry loading bay once Ten has kept both verses.
    if (Number == 12 && bHasFive && bHasSix && bAtSevenTheatre && bHasSeven && bHasNine && bHasTen)
        return bHasTwelve ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheCrane;
    // Fifteen waits at the quay workbench once Twelve's crates are delivered.
    if (Number == 15 && bHasFive && bHasSix && bAtSevenTheatre && bHasSeven && bHasNine && bHasTen && bHasTwelve)
        return bHasFifteen ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheWorkbench;
    // Eighteen waits at the dry lock once Fifteen's exhibit is confirmed.
    if (Number == 18 && bHasFive && bHasSix && bAtSevenTheatre && bHasSeven && bHasNine && bHasTen && bHasTwelve && bHasFifteen)
        return bHasEighteen ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheLock;
    // Twenty waits on the garden sound path once Eighteen's bridge opens both ways.
    if (Number == 20 && bHasFive && bHasSix && bAtSevenTheatre && bHasSeven && bHasNine && bHasTen && bHasTwelve && bHasFifteen && bHasEighteen)
        return bHasTwenty ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheGarden;
    // Twenty-One waits on the garden overlook once Twenty has walked the trail.
    if (Number == 21 && bHasFive && bHasSix && bAtSevenTheatre && bHasSeven && bHasNine && bHasTen && bHasTwelve && bHasFifteen && bHasEighteen && bHasTwenty)
        return bHasTwentyOne ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheOverlook;
    // The later main missions: bit N of LaterKept says mission N is complete. Each waits at its
    // place once the main mission before it is complete.
    constexpr int Later[] = {24, 25, 27, 30, 34, 35, 36, 40, 42, 45, 48, 50};
    constexpr int LaterCount = sizeof(Later) / sizeof(Later[0]);
    for (int Index = 0; Index < LaterCount; ++Index)
    {
        if (Later[Index] != Number) continue;
        const bool bBefore = Index == 0
            ? bHasFive && bHasSix && bAtSevenTheatre && bHasSeven && bHasNine && bHasTen && bHasTwelve && bHasFifteen &&
                bHasEighteen && bHasTwenty && bHasTwentyOne
            : ((LaterKept >> Later[Index - 1]) & 1ull) != 0;
        if (!bBefore) return ECoastAlbumEntryState::Story;
        return ((LaterKept >> Number) & 1ull) != 0 ? ECoastAlbumEntryState::InCrew : ECoastAlbumEntryState::AtTheNextPlace;
    }
    return ECoastAlbumEntryState::Story;
}
