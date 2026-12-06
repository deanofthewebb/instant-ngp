# Offline Crew Album copy

`clues.json` owns the 100 original child-facing hints. The reviewed mission arrays own each number, quest title and `Main`/`Side` role. Roles describe the story path; they do not grant ownership or claim future chapters are playable. Number names are derived consistently from 1–100.

Generate the portable table from a checkout containing the current mission arrays:

```sh
python3 tools/crew_album/generate_content.py
python3 tools/crew_album/generate_content.py --check
```

The compiled app uses `LoreCrewAlbumContent.h` only: `LoreCrewAlbum::Entries` is ordered 1–100, and `LoreCrewAlbum::Find(number)` returns a const entry pointer or `nullptr`. Convert its UTF-8 fields using `UTF8_TO_TCHAR`. The header has no Unreal include, runtime JSON loading or network access. Its explicit UTF-8 byte escapes work with C++17/C++20 source encodings.

Keep ownership and playable/formation/future status in the save-state/controller logic. One–Three describe the shared lantern; Four describes the optional dock formation; Five describes the welcome. Later hints are story teasers, not instructions to visit unfinished places or claims of approved character likenesses. New character abilities and settings here are authored for Lore Coast, not episode transcripts.
