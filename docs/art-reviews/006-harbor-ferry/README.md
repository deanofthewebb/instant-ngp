# Passenger ferry · waterline study

![Original twin-hull passenger ferry at the waterline, seen from the forward quarter](waterline.png)

**Blender component study. Owner review pending.** The image shows the exported game mesh reimported and lit aboard a separate water scene in Blender 5.2.1. The Unreal terminal view and physical iPad frame still need review.

The 14.9 m vessel has twin chined hulls and a shaded foredeck. From the passenger entrance, a 1.22 m rail opening leads to the salon door. Recessed window panels, upper hoppers and dark seat backs give the salon depth with opaque materials. Fender lashings run from the middle rail to the rubber eyes.

The first waterline study made the windows read as a solid pale band and left the fender attachments unclear. The image above includes the revised geometry and lighting. At gameplay distance, inspect whether the two bows and the salon openings still read, and whether the pale roof competes with the lantern during placement.

The static mesh carries six PBR finishes in 21,136 triangles. Its maximum beam over the fenders is 5.51 m. The origin sits at the waterline, 0.79 m above the keel. The ferry berths on the west end of the far wharf with about 20 cm between the fenders and its deck edge. At the fixed signal camera, the player looks past the stern while operating the lever. The nearby working launch stays at its original pier.

[Blender source](../../../unreal/LoreCoast/SourceArt/Terminal/build_harbor_ferry.py) · [Game mesh](../../../unreal/LoreCoast/SourceArt/Terminal/SM_CoastFerry.glb)
