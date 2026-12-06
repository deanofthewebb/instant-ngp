# Ferry terminal · Unreal world redesign

**Decision, December 5, 2026:** The owner rejected the earlier world-building and requested a full redesign, Unreal gameplay renderings, and the highest practical fidelity for a modern iPad. This packet starts with one place a player can recognize, approach, and use.

![Generated environment concept: a copper-canopied ferry terminal and brass signal on a wet coastal promenade](waterfront-concept.png)

**Image provenance:** ImageGen concept art, 1448 × 1086. This is a visual target for the environment. Unreal capture, iPad performance, character likeness, and owner approval are pending.

## Art critique

The canopy sweep and change from cool open sky to warm undercroft make the terminal recognizable. The open gate frames a walkable route. Joints in the stone, wear at the waterline, boarded ferries and bollards give the promenade a use and a scale. Carry those relationships into the playable camera.

The brass signal currently competes with amber lights behind it. Give the signal a cooler background, a readable idle silhouette, and a change of light and sound when touched. Preserve the dark, dry parts of the pavement so a small wet patch can catch a clear reflection. Put a Numberblock at gameplay distance in the next frame to check whether the environment gives the face enough contrast.

## First Unreal review

1. Capture the first player view and the turn toward the signal in a running Unreal build. Keep the character and ground contact visible, and distinguish Mac Metal from an iOS Mobile Preview. Match the concept's ground-level sightlines for a useful comparison.
2. Capture one uninterrupted join and split at the pier. All three equal-sized units should stay legible from three Ones to Three and back to Two plus One. Review contact poses, surface response, and face changes at normal playing distance.
3. Run that route on the target iPad. Record model, OS, rendering mode, internal resolution, frame times and thermal behavior over sustained play. Set the shipping quality tier from these measurements. A 60 Hz operating target gives about 16.7 ms per frame; that is a proposed budget, not a measured result.

**Owner review:** Does this setting and material treatment warrant a playable art pass? The approved requirement for reversible Numberblocks transformations carries forward independently of the environment choice.

[Unreal project](../../../unreal/LoreCoast/LoreCoast.uproject) · [Mechanics storyboard and interactive study](../003-number-magic/README.md) · [Epic's mobile rendering modes](https://dev.epicgames.com/documentation/en-us/unreal-engine/mobile-rendering-and-shading-modes-for-unreal-engine)
