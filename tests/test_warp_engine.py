import unittest
import numpy as np
from PIL import Image

from warp_engine import WarpOperation, render_warp


class WarpEngineTests(unittest.TestCase):
    def setUp(self):
        self.image = Image.fromarray(
            np.tile(np.arange(64, dtype=np.uint8)[None, :, None], (32, 1, 3)),
            "RGB")

    def test_empty_operations_are_identity(self):
        result = render_warp(self.image, [])
        self.assertTrue(np.array_equal(np.asarray(result), np.asarray(self.image)))

    def test_zero_strength_is_identity(self):
        op = WarpOperation("width", (32, 16), radius=20, strength=0)
        result = render_warp(self.image, [op])
        self.assertTrue(np.array_equal(np.asarray(result), np.asarray(self.image)))

    def test_push_changes_pixels(self):
        op = WarpOperation("push", (24, 16), (8, 0), radius=16)
        result = render_warp(self.image, [op])
        self.assertFalse(np.array_equal(np.asarray(result), np.asarray(self.image)))

    def test_width_changes_pixels(self):
        op = WarpOperation("width", (32, 16), radius=24, strength=.5)
        result = render_warp(self.image, [op])
        self.assertFalse(np.array_equal(np.asarray(result), np.asarray(self.image)))

    def test_invalid_mode_fails_fast(self):
        with self.assertRaises(ValueError):
            render_warp(self.image, [WarpOperation("unknown", (0, 0))])


if __name__ == "__main__":
    unittest.main()
