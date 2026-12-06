# Harbor water

A 34,848-triangle water sheet places its closest vertices 60 cm apart around the inhabited basin. The grid opens up beyond the piers and reaches the 10 km horizon. The vertex shader moves the actual surface around the hulls using two filtered wave heights. The surface uses a periodic directional wave spectrum. Red and green hold the slopes, blue holds wave height and alpha marks sharp crests. The material moves three filtered samples at different bearings and scales. Short ripples curve around the timber pilings. Waterline foam breaks into patches along the quay and twin hulls.

The reflected sky uses the same sunset panorama as the visible sky. Local rays can intercept either harbor bank, the jetty, pilings or the moored boats. A signed-distance map sliced directly from the mesh at its waterline positions the dark contact zone. Four orthographic profiles baked from the ferry mesh supply the passenger catamaran’s rail gaps, windows and two hulls. These reflection approximations use the berth and pier dimensions in `ACoastStage::BuildHarbor`. Update them when changing the harbor layout.

Regenerate the source textures with Python, NumPy and Pillow.

```sh
python3 bake_harbor.py
```

The game material uses three reads of the same 512-square field, one filtered sky read and local lookups for waterline distance and ferry color. The UE material builder embeds both shader snippets in the cooked graph.
