# Native Crew Album portrait atlases

These seven atlas PNGs contain all 100 final cast-review portraits, including the authored Five Study 01 primary portrait. They are authoring inputs for cooked Unreal textures. The game loads the cooked textures offline; it never opens these PNG files, reads the original 100 portraits, decodes image data or calls a network service at runtime.

The art remains a mix of authored studies, reference-based approximations and explicitly identified partner formations. Packing does not change likeness approval. The `art_status` and `components` fields in `atlas-manifest.json` retain the source distinctions.

## Layout and memory

Each page is 1024×1024 RGBA with a 4×4 grid of 256-pixel slots. A slot contains a 248×248 portrait and a four-pixel gutter on every side. The gutters duplicate the nearest edge/corner pixels; they prevent filtering from sampling a neighboring character. Images are resampled in premultiplied color and stored as straight RGBA to avoid colored fringes. The last page contains four portraits and twelve fully transparent slots.

The source PNG payload totals **3,414,293 bytes**. Seven base-level RGBA textures would occupy **28 MiB** of pixel storage if uncompressed, compared with approximately 76.6 MiB for 100 separate 448-pixel RGBA portraits. Platform cooking applies Unreal's normal `TC_Default` compression; a 4×4 block format would use approximately 7 MiB across these pages. Actual format, memory residency and visual quality must be measured in the Mac/iPad build. These figures describe texture payloads, not total application memory.

The native cache loads one page on its first requested portrait, shares that resource across all sixteen brushes and retains at most seven pages until game-module shutdown. Reopening the album reuses those textures. No per-card texture copies, runtime PNG decoder, extra image plugin or render target is involved. The importer uses UI LOD group, no mipmaps, bilinear filtering, clamped addressing, a 1024-pixel maximum and no texture streaming. Disabling mipmaps keeps the region boundaries independent and avoids an additional mip-chain allocation.

## Cook and load path

The existing Mac workflow already runs `Content/Python/build_coast_materials.py` from `Tools/play-mac.sh`, including `--prepare-only` before `Tools/package-ipad.py`. That preparation now calls `coast_crew_portraits.import_crew_portraits()` to validate/import the seven pages at:

```text
/Game/Coast/UI/CrewAlbum/T_CrewPortraits_00
...
/Game/Coast/UI/CrewAlbum/T_CrewPortraits_06
```

`Config/DefaultGame.ini` explicitly includes `/Game/Coast/UI/CrewAlbum` in `DirectoriesToAlwaysCook`, so dynamic brush lookups cannot cause the cooker to omit the textures. Generated `.uasset` files follow the project's existing generated-content workflow. The source atlases and manifest are the checked-in, self-contained inputs; the Mac does not need Pillow or the original review portraits for normal preparation/cook.

The import step checks all 100 region records, page order, PNG dimensions/format, page SHA-256 and final Five provenance before saving assets. It writes a manifest SHA-256 metadata tag on every imported texture. Missing or invalid input raises an error before the existing “terminal assets ready” completion marker.

## Native API

```cpp
#include "CoastCrewPortraits.h"
const FSlateBrush* Portrait = FCoastCrewPortraits::Get().GetBrush(Number);
```

`Number` is 1–100. A valid result has a stable address until module shutdown, its page's cooked `UTexture2D`, and the portrait's normalized UV rectangle. The `FGCObject` cache references every loaded texture explicitly so brush resources survive garbage collection. A missing page or out-of-range number returns `nullptr`; the album should display its numeral fallback. A failed asset lookup is logged once per page rather than retried for every card. Closing an individual widget does not destroy its page cache.

The pure C++ `CoastCrewPortraitLayout.h` contains the shared layout arithmetic. Its UV bounds are exactly `(X / 1024, Y / 1024)` through `((X + 248) / 1024, (Y + 248) / 1024)`. The widget can display a 160-pixel thumbnail directly; a 320-pixel detail view modestly enlarges the 248-pixel source. The owner should assess that detail size on the target iPad.

## Repack and verify

The authoring/check script requires Pillow; the Unreal import does not. From the repository root, with the final source-review files present:

```sh
python3 unreal/LoreCoast/Tools/pack-crew-portraits.py \
  --portraits docs/cast/portraits \
  --manifest docs/cast/portrait-manifest.json
```

The packer verifies every original PNG against the final portrait manifest before resampling. It deliberately requires Five's final authored portrait SHA-256 `4ca65087127dc8ce473ebc4b22df0da3f08761642dbb4ef54a6e22ffe3c0236e`; updating that accepted source edition requires an explicit code/manifest change. This is the portrait PNG hash, not the GLB hash.

To compare every packed region byte-for-byte to a fresh resample of its original source, including all gutters and unused slots:

```sh
python3 unreal/LoreCoast/Tools/pack-crew-portraits.py --check \
  --portraits docs/cast/portraits \
  --manifest docs/cast/portrait-manifest.json
```

The sources may be in another checkout; pass their actual paths. To verify a fresh game checkout without the original 100 PNGs:

```sh
python3 unreal/LoreCoast/Tools/pack-crew-portraits.py --check-packed
c++ -std=c++17 -Wall -Wextra -Werror \
  unreal/LoreCoast/Tests/CoastCrewPortraitLayoutTests.cpp -o /tmp/coast-portrait-layout-test
/tmp/coast-portrait-layout-test
```

Both the complete source comparison and packed-only check passed in cloud, as did the standalone C++ layout test and Python syntax check. Real Unreal import/cook, loaded-brush GC survival, iPad texture format and physical-device quality need the corresponding engine/device tests. No cloud portable check is presented as an Unreal build result.
