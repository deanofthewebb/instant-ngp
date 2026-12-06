# Offline geographic data

The bundled regional coastline is an excerpt of **Natural Earth 1:10m coastline**, a public-domain dataset. It provides an actual South Florida/Miami geographic reference without network calls, location access, tokens, or ongoing API fees. It is appropriate for a regional atlas illustration. It is generalized cartographic linework, not a street-level navigable city.

The playable Lore Coast street grid, neighborhoods, buildings, and island remain an original artistic layout. Do not label the gameplay minimap as an accurate Miami map or imply this dataset contains roads or buildings.

## Files

- `assets/maps/miami_coast.geojson`: clipped geographic coordinates in WGS84.
- `assets/maps/miami_coast.json`: projected offline geometry, with `lines` containing arrays of `[x,z]` points; east is positive X and south is positive Z. The points are centered on the bounding-box midpoint and preserve approximate regional aspect ratio.
- `assets/maps/PROVENANCE.json`: immutable source URL, source commit, source SHA-256, license evidence, processing notes, and limitations.
- `tools/import_map.py`: dependency-free, offline GeoJSON clipping and projection tool.

Suggested credit: **Made with Natural Earth.** The project's README explicitly describes Natural Earth as public domain and free for any type of project: [source license statement](https://github.com/nvkelso/natural-earth-vector/blob/ca96624a56bd078437bca8184e78163e5039ad19/README.md).

## Reproduce the asset

Download the immutable source URL from `PROVENANCE.json` to a local file, then run from `lore_coast/`:

```sh
python3 tools/import_map.py /path/to/ne_10m_coastline.geojson \
  assets/maps/miami_coast.json \
  --bbox=-80.5,25.3,-79.9,26.1 \
  --width 300 --height 320 \
  --credit 'Made with Natural Earth. Public domain; regional coastline, not navigation data.' \
  --clipped-geojson assets/maps/miami_coast.geojson
```

To reprocess the already bundled geographic excerpt without any download, pass `assets/maps/miami_coast.geojson` as the input and a temporary output path. The geometry will match; `input_sha256` will identify the excerpt rather than the full global source.

The importer accepts FeatureCollection, Feature, LineString, MultiLineString, Polygon, MultiPolygon, and GeometryCollection inputs. Polygon boundaries become lines; it does not triangulate land, infer road widths, create collisions, or turn geographic data into a complete game world. It clips segments even when both endpoints lie outside the requested rectangle. Antimeridian-spanning bounds are unsupported.

For a future street-data import, supply appropriately licensed WGS84 GeoJSON and preserve its required attribution with `--credit`. Validate road connectivity, building footprints, scale, terrain, and gameplay separately. Raw OpenStreetMap data carries ODbL obligations; Natural Earth's public-domain status does not apply to OSM or other supplied datasets.

## Access findings

A direct, read-only request to `api.openstreetmap.org` was rejected by this environment's outbound proxy (HTTP CONNECT 403). No policy bypass or network setting change was attempted. The successful Natural Earth acquisition used the allowed GitHub host. The game needs no live map service.

A separate Miami neighborhood dataset was inspected but excluded because its metadata traced the boundaries to Zillow and did not establish the data's intended-use license. It is not bundled.
