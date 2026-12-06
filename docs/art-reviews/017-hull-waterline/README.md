# Water around the two hulls

The passenger ferry is moored. Its movement cue is a small swell meeting each hull, with broken reflections of the cabin and sky on the water. The first optical pass left the nearest hull on a straight cut. The revised mesh moves through the boat's waterline and grounds it with a narrow contact shadow.

| Review | Capture |
| --- | --- |
| Same crop from two successive mobile previews | [First optical pass and displaced surface](ferry-waterline-comparison.jpg) |
| Revised mobile-preview game view, 1280 × 960 | [Ferry at its berth](ferry-waterline-mobile.jpg) |
| Revised Mac Metal SM6 view, 1280 × 960 | [Full Mac frame](ferry-waterline-mac.jpg) |
| Five seconds at the held ferry camera, Mac Metal SM6 | [Watch the moving waterline](ferry-waterline-in-motion.mp4) |

Both frames in the comparison came from the same scripted ferry-reply camera in the standalone Unreal game on the Mac, using Metal ES 3.1 mobile preview. The comparison uses the same 1,122 × 295 region at native resolution. Along the nearest bow the water rises about three to four screen pixels between the two frames. A darker strip touches the hull and breaks toward the stern. The bright cream reflection still draws attention under the cabin.

The surface has 34,848 triangles with 60 cm spacing around the berth. A water-plane slice of the ferry mesh supplies the shape of each hull for local shade and ripples. The swell moves through the waterline of the moored ferry. Physical iPad frame timing and owner art approval remain open.

The silent Mac recording contains 30 distinct scene frames with 30 different lower-water images. It preserves the source timestamps over 5.016 seconds. The longest interval was 0.257 seconds. The held ferry and sky stayed within a maximum average channel difference of 1.39 on a scale of 255 from the reference. These samples describe the capture cadence. Device performance still needs a timed run on the target iPad.
