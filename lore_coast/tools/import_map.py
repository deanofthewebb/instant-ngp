#!/usr/bin/env python3
"""Clip supplied GeoJSON and project its lines into an offline Godot X/Z map.

No network, API key, third-party Python package, or runtime map service is used.
The caller is responsible for rights/attribution for the supplied dataset.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
from pathlib import Path


def geometry_lines(geometry: dict) -> list:
    kind = geometry.get("type")
    coordinates = geometry.get("coordinates", [])
    if kind == "LineString":
        return [coordinates]
    if kind in ("MultiLineString", "Polygon"):
        return coordinates
    if kind == "MultiPolygon":
        return [ring for polygon in coordinates for ring in polygon]
    if kind == "GeometryCollection":
        return [line for child in geometry.get("geometries", []) for line in geometry_lines(child)]
    return []


def valid_point(point: list) -> tuple[float, float]:
    if len(point) < 2:
        raise ValueError("Every coordinate needs longitude and latitude")
    x, y = float(point[0]), float(point[1])
    if not math.isfinite(x) or not math.isfinite(y) or not -180 <= x <= 180 or not -90 <= y <= 90:
        raise ValueError("Expected finite WGS84 longitude/latitude coordinates")
    return x, y


def clip_segment(a: tuple, b: tuple, bounds: tuple) -> tuple | None:
    """Liang-Barsky clipping, including segments whose endpoints are outside."""
    west, south, east, north = bounds
    dx, dy = b[0] - a[0], b[1] - a[1]
    low, high = 0.0, 1.0
    for p, q in ((-dx, a[0] - west), (dx, east - a[0]), (-dy, a[1] - south), (dy, north - a[1])):
        if p == 0:
            if q < 0:
                return None
            continue
        ratio = q / p
        if p < 0:
            low = max(low, ratio)
        else:
            high = min(high, ratio)
        if low > high:
            return None
    return ((a[0] + low * dx, a[1] + low * dy), (a[0] + high * dx, a[1] + high * dy))


def clip_line(line: list, bounds: tuple) -> list:
    points = [valid_point(point) for point in line]
    result, current = [], []
    for a, b in zip(points, points[1:]):
        clipped = clip_segment(a, b, bounds)
        if clipped is None:
            if len(current) > 1:
                result.append(current)
            current = []
            continue
        start, end = clipped
        if current and math.dist(current[-1], start) > 1e-10:
            if len(current) > 1:
                result.append(current)
            current = []
        if not current:
            current = [start]
        if math.dist(current[-1], end) > 1e-10:
            current.append(end)
    if len(current) > 1:
        result.append(current)
    return result


def convert(data: dict, bounds: tuple, width: float, height: float, credit: str) -> tuple[dict, dict]:
    west, south, east, north = bounds
    if not (-180 <= west < east <= 180 and -90 < south < north < 90):
        raise ValueError("Bounds must be west,south,east,north; antimeridian crossing is unsupported")
    if not (math.isfinite(width) and math.isfinite(height) and width > 0 and height > 0):
        raise ValueError("Width and height must be finite positive numbers")
    if data.get("type") == "FeatureCollection":
        features = data.get("features", [])
    elif data.get("type") == "Feature":
        features = [data]
    else:
        features = [{"type": "Feature", "geometry": data, "properties": {}}]
    mid_lon, mid_lat = (west + east) / 2, (south + north) / 2
    longitude_factor = math.cos(math.radians(mid_lat))
    scale = min(width / ((east - west) * longitude_factor), height / (north - south))

    def project(point: tuple) -> list:
        return [round((point[0] - mid_lon) * longitude_factor * scale, 5), round((mid_lat - point[1]) * scale, 5)]

    clipped_features, projected_features, all_lines = [], [], []
    for feature in features:
        geometry = feature.get("geometry") or {}
        clipped_lines = [part for line in geometry_lines(geometry) for part in clip_line(line, bounds)]
        if not clipped_lines:
            continue
        properties = feature.get("properties") or {}
        kept = {key: properties[key] for key in ("name", "highway", "waterway", "natural", "featurecla", "scalerank") if key in properties}
        local_lines = [[project(point) for point in line] for line in clipped_lines]
        all_lines.extend(local_lines)
        clipped_features.append({"type": "Feature", "properties": kept, "geometry": {"type": "MultiLineString", "coordinates": clipped_lines}})
        projected_features.append({"properties": kept, "lines": local_lines})
    if not all_lines:
        raise ValueError("No usable geometry intersects the requested bounds")
    output = {
        "schema_version": 1,
        "credit": credit,
        "source_bounds_wgs84": list(bounds),
        "coordinate_convention": "[x,z], x east, z south; centered at geographic bbox midpoint",
        "projection": "local equirectangular; scaled to fit target dimensions while preserving aspect ratio",
        "extent": [round((east - west) * longitude_factor * scale, 5), round((north - south) * scale, 5)],
        "lines": all_lines,
        "features": projected_features,
    }
    clipped = {"type": "FeatureCollection", "bbox": list(bounds), "credit": credit, "features": clipped_features}
    return output, clipped


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path, help="WGS84 GeoJSON input; source must permit intended usage")
    parser.add_argument("output", type=Path, help="Offline JSON output for Godot")
    parser.add_argument("--bbox", required=True, help="west,south,east,north decimal degrees")
    parser.add_argument("--width", type=float, default=300)
    parser.add_argument("--height", type=float, default=320)
    parser.add_argument("--credit", required=True, help="Dataset attribution to preserve with exported geometry")
    parser.add_argument("--clipped-geojson", type=Path, help="Optionally also save clipped original geographic coordinates")
    args = parser.parse_args()
    try:
        bounds = tuple(float(value) for value in args.bbox.split(","))
        if len(bounds) != 4:
            raise ValueError("--bbox needs four numbers")
        source = args.input.read_bytes()
        output, clipped = convert(json.loads(source), bounds, args.width, args.height, args.credit)
        output["input_sha256"] = hashlib.sha256(source).hexdigest()
    except (ValueError, TypeError, OSError) as error:
        parser.error(str(error))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(output, indent=2) + "\n")
    if args.clipped_geojson:
        args.clipped_geojson.parent.mkdir(parents=True, exist_ok=True)
        args.clipped_geojson.write_text(json.dumps(clipped, indent=2) + "\n")
    print(f"Wrote {len(output['lines'])} lines / {sum(len(line) for line in output['lines'])} points to {args.output}")


if __name__ == "__main__":
    main()
