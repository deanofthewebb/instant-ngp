"""Geometry boundary and projection checks: python3 -m unittest discover -s tools."""

import math
import unittest

from import_map import clip_line, clip_segment, convert


class MapImportTests(unittest.TestCase):
    def test_crossing_with_both_endpoints_outside(self):
        self.assertEqual(clip_segment((-2, 0), (2, 0), (-1, -1, 1, 1)), ((-1, 0), (1, 0)))

    def test_parallel_line_outside_is_excluded(self):
        self.assertIsNone(clip_segment((-2, 2), (2, 2), (-1, -1, 1, 1)))

    def test_disconnected_segments_are_not_joined(self):
        lines = clip_line([[-2, 0], [0, 0], [2, 0], [2, 2], [0, 2], [0, 0]], (-1, -1, 1, 1))
        self.assertEqual(len(lines), 2)
        self.assertEqual(lines[0], [(-1, 0), (0, 0), (1, 0)])
        self.assertEqual(lines[1], [(0, 1), (0, 0)])

    def test_projection_is_north_up_and_aspect_preserving(self):
        data = {"type": "LineString", "coordinates": [[-1, -1], [0, 0], [1, 1]]}
        output, clipped = convert(data, (-1, -1, 1, 1), 300, 320, "Test credit")
        self.assertEqual(output["lines"], [[[-150, 150], [0, 0], [150, -150]]])
        self.assertEqual(output["extent"], [300, 300])
        self.assertEqual(clipped["credit"], "Test credit")

    def test_nonfinite_coordinates_rejected(self):
        with self.assertRaises(ValueError):
            clip_line([[0, 0], [math.inf, 0]], (-1, -1, 1, 1))

    def test_empty_intersection_is_error(self):
        with self.assertRaises(ValueError):
            convert({"type": "LineString", "coordinates": [[5, 5], [6, 6]]}, (-1, -1, 1, 1), 300, 320, "Test")


if __name__ == "__main__":
    unittest.main()
