# Ferry terminal — first Unreal world slice

**Cloud art/design proposal, December 5, 2026 (America/Los_Angeles). Not owner-approved art or measured iPad performance.** This brief answers [the owner's Unreal redesign direction](../../comms/to-cloud/20261206T011100Z-owner-unreal-world-redesign.md), received on `origin/master`. Local owns the Unreal implementation and device captures. Existing Godot shots are rejected historical prototype evidence, not the target. No new app code accompanies this brief.

## The place

Build **one believable coastal ferry terminal**, approached through a short shaded waterfront street. A broad, low concrete canopy frames the sea; a taller glazed stair tower and a slender shore lantern break its silhouette. Visitors should understand where to enter, where the water is, and what they can touch before reading a quest label. The palette is warm limestone, muted terracotta, blue-green painted metal and deep coastal water. Color comes from materials and reflected surroundings, not a uniform pastel wash.

The first slice is approximately **44 × 64 m of accessible ground**, with a 24 × 18 m concourse and a 12 × 10 m encounter apron. These are proposed production dimensions. Author a single compelling route and its side pockets before adding streets. A distant ferry, harbor silhouettes and layered shoreline supply depth; they are scenery, not a claim of a playable city. Use GTA VI's coastal atmosphere and environmental detail as inspiration, and LEGO Worlds' readable, tactile play. Do not reproduce either game's map or assets.

## Generated concept target

![Generated ferry-terminal concept; not Unreal gameplay, an iOS preview or a physical-device frame.](concept/terminal.jpg)

**GENERATED CONCEPT ONLY — not rendered gameplay, a verified architectural reference or evidence of iPad performance.** Created with the image-generation tool on December 5, 2026 (America/Los_Angeles); stored as a 1672 × 941 JPEG, approximately 430 KiB. No external reference image was supplied. The brief requested an original coastal terminal, readable three-quarter-front One, accessible approach at left, boarding ramp at right, localized wet paving, warm light/cool shade, and a physical shore lantern.

Use this image to discuss canopy silhouette, navigable depth, differentiated materials and a quiet human-scale setting. The character is a generated approximation, not approved canonical art; the floating numeral was omitted for this text-free concept. Validate character proportions against official references and resolve ramp grades, dock connections and control reach in the Unreal blockout. This image does not replace the three playable-camera reviews below. Only the owner can approve its aesthetic direction.

## Reference board and evidence status

The board below records **authored direction and source status**, not inspected reference photographs. All primary-page requests below were blocked by the cloud proxy before content retrieval (CONNECT 403); no source image, episode frame or renderer feature table was inspected in this pass. Links identify reference destinations, not verified observations. Local must attach source/timestamp metadata to the actual captures it reviews.

| Board tile | Reference / status | What the art direction asks for |
| --- | --- | --- |
| **01 · Coast and depth** | Owner-specified GTA VI; [Rockstar's official destination](https://www.rockstargames.com/VI), not retrieved here | One warm directional key, cool open shade, separate foreground/middle distance/harbor layers, believable street furniture and water. This is our intended interpretation, not a claim about a particular trailer frame. |
| **02 · Terminal architecture** | **Authored design**, no inspected building reference | Thin projecting canopy, sturdy human-scale supports, shaded glazing, a legible entry void and a taller stair/ventilation tower. Local should collect an operator's/architect's published ferry-terminal photographs for canopy thickness, railings, boarding hardware and drainage before detail production. Do not label generated architecture as a real site. |
| **03 · Physical surfaces** | **Authored PBR board**; specifications below are starting values | Limestone / pale concrete / painted steel / brushed metal / rubber / sheltered glass / localized wet pavement. Adjacent surfaces differ in roughness and wear without becoming noisy. |
| **04 · Number transformation** | Owner-supplied official episode links: [Another One](https://www.blocksuniverse.tv/numberblocks-episodes/another-one), [The Whole of Me](https://www.blocksuniverse.tv/numberblocks-episodes/the-whole-of-me); not retrieved here | Acquire timestamped views of combination, separation, unit seams, face/limb rearrangement and numeral changes. Keep source-derived motion separate from newly authored game timing. |
| **05 · Renderer feasibility** | [Epic mobile rendering/shading documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/mobile-rendering-and-shading-modes-for-unreal-engine); not retrieved here | Local must verify the installed UE version's Metal feature support and profile the selected path. The budget below is a proposed baseline, not a documentation-derived support matrix. |

For each actual visual reference, record publisher, exact resolved URL, title, capture date, frame timestamp where applicable, and what was observed. Do not substitute search thumbnails or generated key art for canonical character evidence. A generated concept can describe a desired shot only when labeled **concept image; not engine or device evidence**.

## Human-scale layout

Plan coordinates below are **meters**: X east/right, Y north/toward water, Z up. Convert to Unreal centimeters on import; do not carry Godot axis conventions into Unreal. The route has no required jump or timed traversal.

```text
                                  NORTH / HARBOR
       distant ferry      layered water / sea wall       harbor silhouettes
                            [shore lantern]
                            (0,+32), H≈2.1*
                   TWO station       ONE station
                    (-5,+27)           (+5,+27)
                ┌────── 12 × 10 m clear apron ──────┐
                │     rail outside play area        │
                └──────── open shore terrace ────────┘
                       4 m unobstructed portal
       service side    ┌────────────────────────┐     quiet seating pocket
       (closed door)   │ 24 × 18 m CONCOURSE     │     sight line to lantern
                       │ columns off route      │
             tower     │ bench         timetable│
             [7.5 m]   └──────── ENTRY ──────────┘
                         low canopy / shade
                       approach court (0,-18)
              shade tree                    bicycle / bollard group
                           START (0,-30)
                                  SOUTH
```

`*` Lantern control height is provisional. Set it after the approved character rig: roughly 0.15 m above Two's comfortable standing reach and 0.15 m below Three's, with no camera or collision trick. Its visual base may be raised; keep the player's encounter floor level. Unit size and canonical stacking proportions come from the character reference pass.

- Clear primary route **4 m**; secondary paths **2 m**; doorway **2.4 m wide × 3 m high**. Canopy underside **4.5 m**, roof edge approximately **5 m**, tower **7.5 m**. Seats approximately **0.45 m high**, rail **1.1 m**, handrails **0.9 m**. These are game blockout targets, not building-code certification.
- Put columns, benches and bollards outside the route and the camera's swept volume. Give the player a 1.5 m recovery pocket beside each interaction. Bevel silhouette edges in geometry; do not rely on a normal map to soften the canopy profile.
- Keep only three information levels: terminal name, a single pier direction, and the current interaction. Weathering and props cluster at use points—drain, door sill, dock edge—not evenly across every square meter.

## Three authored camera beats

These are **review compositions and encounter framing targets**, not mandatory cinematic camera cuts. The player keeps camera control. Start with **65° horizontal FOV at 4:3**, restrained collision correction and no automatic zoom pulse. Reframe for the actual iPad aspect ratio rather than cropping critical units or controls.

| Beat | Proposed review camera → look target, meters | Composition and action | Reject the shot if… |
| --- | --- | --- | --- |
| **FT-01 · Approach / invitation** | `(0,-27,1.8)` → `(0,-8,2.4)` | Canopy is the dominant horizontal silhouette; tower sits to one side; a narrow view through the entrance reveals water and the lantern. A shaded foreground edge leads toward a sunlit threshold. One, near the lower third, turns toward the entry. | The terminal reads as a stack of boxes; entrance competes with signs; roof/pavement become featureless white; the character disappears against the paving. |
| **FT-02 · Concourse / discovery** | `(-6,+1,1.7)` → `(+2,+18,1.4)` | One column and a bench establish near depth; alternating shade and light explain the walkable floor. The sea portal is brighter, but retains its rail and water detail. A three-unit group is visible beyond, with a quiet side pocket for reversible addition/splitting practice. | Glass creates a black wall or a white hole; columns obscure the group; large arrows substitute for a readable route; every surface has identical gloss. |
| **FT-03 · Lantern / countable transformation** | `(+6,+21,1.9)` → `(0,+30,1.6)` | Frame the lantern, both lower stations and all three units together. Show three Ones → Two + One → Three, reach the lantern, then separate into Two + One at the distinct stations. Keep the camera planted during a transformation. | A unit is hidden behind another body, the numeral or HUD; a limb clips through the lantern; particles cover the sum; the interaction is understandable only from a top-down camera. |

Return **FT-03-MOTION**, an uncut 10–15 s real-time recording showing combine, reach, split and reversal from the playable camera. Each unit must have a traceable starting and ending position; show seams and settle into a readable pose. No disappearing units, fake duplicates or opaque transformation cloud. Proposed timing: 0.6–0.9 s per transformation plus at least 0.4 s readable end pose; finalize against primary episode evidence. Provide reduced-motion timing without camera movement.

The lantern encounter is **pending owner approval**, not a settled mechanic requirement. If accepted, let the two lower controls latch while occupied so the player can switch characters calmly; no simultaneous-touch challenge or countdown. A single clear Undo/Split action restores the previous count-preserving state. The world must not demand a puzzle solution before the owner approves the encounter.

## Material and light targets

Use opaque PBR surfaces for most of the scene, fixed exposure during comparisons, and modest normal detail. The values below are **proposed UE material starting points**, not measurements from reference photographs. Roughness is unitless 0–1; metallic is 0 for dielectrics and 1 only for exposed metal. Use a gray card and white card in a separate review shot to distinguish lighting errors from albedo errors.

| Surface | Proposed response | Readable physical cue |
| --- | --- | --- |
| Pale concrete / limestone | Roughness **0.65–0.85**, metallic **0**; avoid pure-white base color | Broad chalky faces, small exposed-aggregate variation, softened outer edges, restrained dirt at water/runoff contact. |
| Terracotta / dry pavers | **0.70–0.90**, metallic **0** | Warm joints and uneven roughness at grazing angles; no thick black outline around every tile. |
| Local wet pavement | **0.18–0.35**, metallic **0**; base color 10–25% darker than the same dry material | Only near drain, dock edge or a recent splash. Feather the dry/wet boundary; no mirror finish across the whole concourse. |
| Painted blue-green steel | **0.35–0.55**, metallic **0** while paint covers it | Broad controlled highlight and tiny chips at actual hand/door contact; exposed chips use a separate metal mask. |
| Brushed stainless / boarding hardware | **0.25–0.40**, metallic **1** | Directional-looking microdetail only at close range; trim silhouette remains clean. Do not make the entire structure chrome. |
| Glass / rubber seals | Glass **0.12–0.25**; seals **0.75–0.90**, both metallic **0** | Clear frame thickness and shaded room depth. Use a cheap controlled reflection treatment; omit distortion/refraction unless device profiling supports it. |
| Water | **0.25–0.45**, metallic **0**, restrained broad normal motion | Darker depth away from the wall, sparse sun glints, believable shore contact; no bright repeating stripe pattern. |
| Hero block body | Follow approved character brief; begin **0.32–0.45**, metallic **0** | A soft plastic highlight reveals bevel and depth while leaving body color, eye and unit boundaries distinct. |

Light with a broad warm key and cooler open shade; keep indoor/outdoor exposure stable over the short route. Bake static indirect light and use localized contact/shadow detail. Give the lantern a small controlled emissive surface; it must read when bloom is disabled. No flashing signage, exposure pumping, depth-of-field blur, motion blur or camera shake in the baseline. Hold all scenic motion when reduced motion is enabled.

## Proposed modern-iPad production envelope

**No device model, installed UE version, renderer capture or physical-device measurement is verified by this document.** Treat an M1-class iPad with 8 GB as a provisional planning floor only; the actual son's iPad decides support. Start with the version-supported **Metal mobile-forward path**, baked indirect illumination/reflection captures, opaque materials and a limited shadowed directional light. Do not make this slice depend on Lumen, Nanite, hardware ray tracing, virtual shadow maps, desktop-only effects or editor scalability presets. Local may compare mobile deferred if the installed version supports it and physical-device results justify the tradeoff.

| Quantity | Proposed first-slice target | Measure / decision |
| --- | --- | --- |
| Frame cadence | **60 fps** performance target; a deliberate **30 fps** quality option only after testing | On-device presented frames plus Game/Render/GPU timings. For 60 fps, initially reserve GPU ≤12 ms and CPU critical path ≤10 ms; thread times overlap and must not be summed as a frame prediction. |
| 3D resolution | Start around **1440 × 1080 equivalent (1.56 MP)** at 4:3; UI at native resolution | Compare small numeral/eye readability and edge stability. Raise only with sustained GPU headroom; support actual iPad aspect ratios. |
| Visible geometry | **≤500k triangles**, of which hero characters total **≤100k**; simpler lower LODs | Count the worst concourse/lantern view including shadows, not only the editor-selected object. Preserve character silhouettes before small prop detail. |
| Draw submissions / materials | **≤450 visible mesh draw calls**; hero **≤4 material slots each**; 2–3 shared environment master materials | Record actual RHI draws and render-thread cost; instancing is useful only if it improves measurements and visibility culling. |
| Shadows | One directional source; initial **2 CSM cascades**, **25–35 m** dynamic range, **1024–2048** atlas candidate | Check version/path support. Static scene lighting baked; limit movable casters to player/group and essential moving objects. Test contact quality on unit seams and feet. |
| Texture residency | Scene's resident textures **≤256 MB**; total render targets tracked separately | Begin 2K hero/shared trim sheets and 512–1K small props; use mipmaps and measured ASTC settings. Review actual runtime bytes, not source PNG sizes. |
| App working set | Planning target **≤1.5 GB steady**, **≤2.0 GB peak** for this slice on provisional 8 GB hardware | Measure memory footprint/high-water mark, loading spikes and memory warnings. These are project budgets, not assertions about iOS termination limits. |
| Transparency / effects | At most **2 overlapping translucent layers** in ordinary gameplay; no full-screen distortion | Profile glass/water views and shader complexity on device. Prefer geometry/opaque surfaces for rails, signs and character faces. |

These numbers are ceilings for an initial review, not proof that a scene within them will perform. If the actual iPad is weaker or thermal results fail, reduce resolution, shadow distance/casters, material complexity and scene visibility before compromising countable units or the three camera compositions.

## Local evidence required for the next review

Return FT-01/02/03 stills and FT-03-MOTION with **commit, UE version, renderer path, resolution, exposure, quality preset and capture type**. Label each accurately: **Mac editor capture**, **iOS preview**, or **physical-device frame**. Editor/iOS-preview visuals do not establish iPad frame rate, thermal behavior or owner approval.

On the named iPad/iPadOS, run an unplugged 15-minute loop covering approach, concourse, transformations, water view, pause and resume. Record presented-frame distribution, GPU/Game/Render timings, memory high-water mark and thermal state at minutes 1, 5 and 15 using the available Unreal/Xcode/Metal tools. Report profiler overhead and a non-instrumented comparison. Check controls and all three units with the real HUD at normal viewing distance, then in reduced motion. Report failures as observed; do not replace missing device measurements with estimates.

The next review decides only whether this terminal's visual language and countable interaction merit expansion. **Only the owner approves aesthetics.** No engine import, attractive concept image, successful archive or budget estimate makes the game—or this art direction—approved.
