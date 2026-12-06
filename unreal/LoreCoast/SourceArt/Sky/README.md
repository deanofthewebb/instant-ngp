# Harbor dusk

The visible sky and the water reflection share `HarborClouds.jpg`, a 4096 × 1024 upper hemisphere of *Belfast Sunset (Pure Sky)*. Dimitrios Savva photographed it, Greg Zaal processed it and Jarod Guest prepared the sky-only edition. The low cloud shelf has a broken, golden edge above the horizon and a violet-blue underside. The approach looks toward the transition between the two. [Asset and credits](https://polyhaven.com/a/belfast_sunset_puresky) · [CC0 license](https://polyhaven.com/license)

The art pass compared the photographed cloud shelf with the sparse, smooth horizon in Rosendal and the broken blue-gray clouds in *Industrial Sunset*. Belfast supplies both the low opening and the continuous overhanging cloud bank for the terminal composition. [Industrial Sunset](https://polyhaven.com/a/industrial_sunset_puresky) · [Rosendal Park Sunset](https://polyhaven.com/a/rosendal_park_sunset_puresky)

`grade_clouds.py` crops the photographed sky above the horizon, cools its darker tones, preserves the warmer opening and encodes linear radiance divided by two in sRGB. The source is the publisher’s 4K HDR with SHA-256 `cafc52b99ce15d84bd039826a0333f5ab0259d8c1f4feb2f7faf5fafa039108a`. The game ships the small, locally graded derivative. The preparation script verifies its digest. To reproduce the grade, download the original and run the following command with NumPy, OpenCV and Pillow. [Original 4K Radiance HDR](https://dl.polyhaven.org/file/ph-assets/HDRIs/hdr/4k/belfast_sunset_puresky_4k.hdr)

```sh
python3 grade_clouds.py belfast_sunset_puresky_4k.hdr HarborClouds.jpg
```

The material restores the radiance scale before tonemapping. On the terminal plan the positive Y axis maps to panorama U = 0.62. The horizon stays level. Water uses one filtered panorama sample in the ripple-reflected direction. Local shore and ferry reflections interrupt the sky where the reflected ray hits the harbor. [Water material and source textures](../Water/README.md) The dock, terminal and characters retain their established fill from the 2K *Rosendal Park Sunset* cubemap in `HarborDusk.hdr`. The source digest is `e7163b63ca41ab52f6af9614df238ecf845b21b2a7865e0182b38540f158359a`. [Probe source and credits](https://polyhaven.com/a/rosendal_park_sunset_puresky)

To review the result, compare the approach, Two and ferry-answer frames at the same lens and exposure. Check for cloud detail above the canopy, a warm strip over the opposite shore, visual separation around the character’s numberling and ripple direction consistent with the bright portion of the sky. Check the iPad forward renderer separately.
