#!/usr/bin/env python3
import os
import sys
import unittest

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPTS = os.path.dirname(HERE)
sys.path.insert(0, SCRIPTS)
sys.path.insert(0, os.path.join(SCRIPTS, "checks"))
import _ground_shift as ground_shift


def _frame(x, y=350, color=(255, 200, 0)):
    image = Image.new("RGB", (1280, 720), (30, 40, 50))
    image.putpixel((x, y), color)
    return image


class Classify(unittest.TestCase):
    def test_sample(self):
        self.assertEqual(ground_shift.classify([-4, -4, -5, -3, -4]), "sample")

    def test_one_repeated_present_stays_sample(self):
        self.assertEqual(ground_shift.classify([0, -4, -4, -4, -4]), "sample")

    def test_logic_step(self):
        self.assertEqual(ground_shift.classify([8, 8, 8]), "logic-step")

    def test_split_wins_over_a_logic_step(self):
        self.assertEqual(ground_shift.classify([-8, -32, -32, -31, -32]), "split")

    def test_mixed_steps_stay_unknown(self):
        self.assertEqual(ground_shift.classify([-4, -16]), "unknown")

    def test_two_zeros_stay_unknown(self):
        self.assertEqual(ground_shift.classify([0, 0, -4]), "unknown")


class YellowEdge(unittest.TestCase):
    def test_min_x_is_the_left_edge(self):
        image = _frame(810)
        image.putpixel((807, 360), (255, 200, 0))
        self.assertEqual(ground_shift.yellow_min_x(image), 807)

    def test_ignores_yellow_outside_the_window(self):
        image = _frame(100, y=200)
        image.putpixel((807, 350), (255, 200, 0))
        self.assertEqual(ground_shift.yellow_min_x(image), 807)

    def test_ignores_a_brown_pixel(self):
        image = _frame(500, color=(140, 90, 40))
        self.assertIsNone(ground_shift.yellow_min_x(image))


if __name__ == "__main__":
    unittest.main()
