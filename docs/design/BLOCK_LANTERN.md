# Shore Lantern — playable encounter brief

**Owner:** cloud design. **Implementation:** local Unreal C++. **Status:** proposed encounter; owner review and official motion-reference review pending. This is a design target, not an implemented or approved sequence. Godot prototype footage is not production evidence.

Three countable units become **1 + 1 + 1 → 2 + 1 → 3 → 2 + 1**. The player chooses the grouping, reaches a raised shore lantern as Three, then separates Two and One onto two lower stations. Nothing is consumed. A permanent collection keepsake celebrates the solution; replay remains available without putting that keepsake at risk.

## Reference evidence

The local agent supplied these official-source pointers in [`20261206T011100Z-owner-unreal-world-redesign.md`](../../comms/to-cloud/20261206T011100Z-owner-unreal-world-redesign.md), read from `origin/master`:

- [Numberblocks: Another One](https://www.blocksuniverse.tv/numberblocks-episodes/another-one)
- [Numberblocks: The Whole of Me](https://www.blocksuniverse.tv/numberblocks-episodes/the-whole-of-me)

**This brief has not inspected those pages, episode frames, or timestamps.** They are agent-provided pointers, not evidence that the motions below match the episodes. Before character or animation approval, local should verify publisher and final URLs, record timestamps and capture front/three-quarter views of joining and separating. Record the count before/during/after, cell colors, facial changes, numeral behavior, contact timing, and unit paths. Distinguish observed reference actions from newly authored game actions. Do not invent timestamps or substitute a generated reference frame. See also [One's reference-gated art brief](../art/ONE.md).

## Stage and readable rules

Place the encounter on a level, sheltered apron beside the ferry terminal, with water and a working harbor beyond. Use approximately **8 × 7 m** of navigable deck; keep its interaction floor dry and its edge protected. Wet paving and puddles can enrich the surrounding terminal without covering the three participants or obscuring their contact shadows.

Use body width **W** as the tuning unit; an initial blockout W = 80 cm is provisional. The lantern's reach handle sits about **2.75 W above the deck**, beyond Two's tested reach and within Three's. Validate these thresholds against the approved rig's actual reach, including feet and arms; do not treat this estimate as a canonical proportion.

Two lower stations stand roughly 3 W apart, one visibly requiring **two** units and the other **one**. Each has a numeral plus countable inset dots, clear landing outline, and distinct shape. The tall lantern is behind them, so both low stations and the elevated target fit one three-quarter camera composition. Avoid alignment that puts One directly behind Two.

```mermaid
flowchart LR
    A[Three separate Ones<br/>1 + 1 + 1] -->|Choose two, then Join| B[Two and One<br/>2 + 1]
    B -->|Join the remaining One| C[Three<br/>3]
    C -->|Reach the lantern| D[Lantern armed<br/>Three remains intact]
    D -->|Choose Split: Two and One| E[Two + One<br/>two movable groups]
    E -->|Place Two left, switch, place One right| F[Both stations occupied<br/>permanent keepsake]
    B -->|Split| A
    C -->|Split| B
    E -->|Join again| D
    F -->|Replay, keep reward| A
```

The combination ability belongs to the shared character system; this encounter teaches it rather than hiding it in a cutscene. An encounter registers exactly three participating unit IDs. Other characters in the city are not silently absorbed. Only the selected group responds to movement; a second group waits where placed. A clear **Switch** control changes the active group, so the child never has to hold two controls simultaneously.

## Storyboard and gameplay camera beats

These are proposed playable compositions, not reviewed frames. Focal lengths are starting points expressed as horizontal field of view; maintain framing at both supported iPad aspect ratios.

| Beat | Player action and visible result | Camera / readability requirement |
| --- | --- | --- |
| BL-01 — Notice | Approach three Ones and the unlit lantern. A short prompt: “Three friends. One tall lantern.” The three loose units and both low stations are visible. | Normal follow camera, approximately 55–65° horizontal FOV; show the intended route and protected harbor edge. No forced introduction pan. |
| BL-02 — Make Two | Select any two adjacent Ones; confirm **Join**. Both travel by short, separate paths into a two-cell stack. The third waits in clear view. | Front three-quarter view at roughly 25–35° off the group front. Keep the third One laterally separated by at least one visible body width. Display `1 + 1 + 1 → 2 + 1`. |
| BL-03 — Make Three | Choose **Join** with the remaining One. The incoming unit has an unobstructed path; three complete cells resolve into Three. | Widen only enough to include all three cells and their numeral. Keep horizon level and feet in frame. Player may hold the existing camera instead of accepting suggested framing. |
| BL-04 — Reach | Move Three to the lantern, then press **Reach**. The hand operates the handle; its amber light comes on. A low station indicator now reads ready. | Show hand-to-handle contact, all three cells, and both low stations in one shot. No height-only teleport or camera crop that hides the count. A small camera lift is optional, never required. |
| BL-05 — Split and choose | Select **Split → Two + One**. The player chooses which side the single unit occupies. Both resulting groups settle on marked clear deck. | Hold a three-quarter composition with the two destination footprints side by side. Track each cell's path; no overlapping stack that makes a unit disappear. Display `3 → 2 + 1`. |
| BL-06 — Bring it home | Place Two on the two-dot station, **Switch**, then place One on the one-dot station. The lantern glows steadily and the keepsake card is added. | Keep both groups, both station indicators, and the lantern visible. A small reward card leaves the scene readable. No strobe, orbit, countdown, or forced replay. |

**Reversible choices:** Join can be undone with Split; Split can be undone with Join. Station placement can be undone by walking off. Any two Ones can form the first pair. The final arrangement does not require a particular unit identity on the one-unit station. **Undo** restores the last stable encounter configuration. After the keepsake is earned, Undo and Replay change the encounter scene but never remove the reward.

## Unit identity and motion contract

- Maintain three persistent logical units, e.g. U1/U2/U3, through every grouping. A group is a partition of those IDs, not a new supply of units. Debug overlays can expose IDs; ordinary play should not require reading them.
- Use independently readable block cells and unobscured trajectories during joining/splitting. Thin cell boundaries, silhouette changes, planted contacts, and the count strip provide redundant cues; do not rely on color alone. Stage the movement instead of passing one opaque block through another.
- Source-verified character colors, faces, limbs, and numerals may change with number identity. That presentation change must not replace the traceable cells with an unexplained flash or hide the count under particles. Local must review how the official source handles this before final animation approval.
- Suggested first pass: 0.15 s attention cue, 0.6–0.9 s readable cell movement, then a brief grounded settle. These are authored tuning values, not measured episode timing. Movement duration has no puzzle scoring effect.
- Offer a **No motion** option: no automatic camera movement, assembly travel, hops, screen shake, or UI bounce. Keep the camera stationary, show the before/after count strip, and switch between stable, clearly separated poses on confirmation. No timed input is introduced. Manual camera control remains available. Audio and haptics have independent toggles; text and station lights carry all essential information.

## Unreal implementation contract

A small encounter actor should orchestrate reusable ability/state components. Proposed names describe responsibilities, not already-existing classes:

| Component / data | Required behavior |
| --- | --- |
| `FBlockUnitId`, `FBlockGroupState` | Stable IDs; group contains ordered unit IDs, transform, presentation number, and active/waiting state. Presentation count equals its unit count. |
| `UBlockCompositionComponent` | `RequestJoin(GroupA, GroupB)` and `RequestSplit(Group, Partitions)` validate disjoint IDs, full coverage, legal counts, adjacency and swept destination clearance. Return a reason on rejection. Do not mutate inventory or create duplicate units. |
| `ABlockLanternEncounter` | Owns `LanternArmed`, station occupancy, active group, last stable state, and reward evaluation. It subscribes to committed ability results. The lantern stays armed after a successful reach while the player separates the groups. |
| Transition transaction | Lock only the participating ability during a transition. One pending operation at a time. Cancel/background interruption restores the prior committed pose/state; animation must not be the authoritative count store. No pending transition is serialized as extra actors. |
| Selection / commands | Large labeled **Join**, **Split**, **Switch**, **Place/Reach**, **Undo**, and **Leave** controls appear only when relevant. Support focus navigation/controller confirm and cancel as well as touch. A rejected move leaves the previous state intact and explains how to clear the destination. |
| Save / reward | Save stable unit partitions, active group, transforms, and current-run lantern/station state. Keep a separate durable `CompletedEver` flag. The permanent collection entry `keepsake.shore_lantern.v1` is an idempotent grant. Save `CompletedEver` and collection ownership together; loading or re-evaluating the final pose must not add duplicates. |
| Replay | Reset this encounter's spatial puzzle and lantern to three Ones/unarmed, retaining `CompletedEver` and collection ownership. Clearly label **Replay encounter — keeps your collection**. Leaving never confiscates units or rewards. |

**Invariants to assert after every committed action:** exactly three unique participating unit IDs; every ID belongs to one group; group cell counts sum to three; no group claims zero units; at most one actively controlled group. Reward requires the lantern armed, a valid two-unit group at the two-dot station and a disjoint one-unit group at the one-dot station. Standing Three across both pads cannot satisfy the final condition.

Choose checkpoints that permit leaving and returning without restarting the whole city. Undo during a transition should cancel to the previous stable state; Undo after a committed action restores its predecessor. A replay never rolls back the separate permanent-collection transaction. Restore a save with blocked/missing geometry to the encounter's safe staging footprints, preserving the same three IDs and reward ownership.

## Acceptance and short device test

Record **pass / fail / unverified**, build SHA, renderer/quality setting, iPad model, iPadOS, and input method. Label evidence **Mac editor capture**, **iOS preview**, or **physical-device frame** accurately. Only the owner approves aesthetics; a passing functional test is not aesthetic approval.

1. On the physical target iPad, complete all six beats with touch. Identify all three cells throughout joins/splits from the gameplay camera; confirm Three reaches and Two cannot. Repeat at the other supported iPad aspect ratio or label that view unverified.
2. Try each initial pair, both split sides, wrong station placement, blocked destination, Undo, leaving, and replay. Confirm every path remains solvable without a timer and without lost/duplicated units.
3. Background during joining, during splitting, immediately before reward and immediately after reward. Relaunch: the saved stable count is three, stations remain coherent, and the collection has zero or one lantern entry as appropriate. Replay after earning it leaves one entry.
4. Repeat with **No motion**, sound off, and haptics off. Every cue and command remains usable; camera and assembly animations stay still. Check large text/safe areas and that simultaneous touch gestures cannot execute duplicate joins.
5. Capture BL-02/03/05 in motion and BL-06 as a still, with source-reference metadata separate. Record actual frame-time and memory observations during transformations; mark device performance unmeasured until tested. Send the owner the labeled captures for approval, including any remaining silhouette/reference gaps.
