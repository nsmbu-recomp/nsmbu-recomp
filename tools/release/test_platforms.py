import unittest

import platforms


class Platforms(unittest.TestCase):
    def test_empty_and_all_are_every_family(self):
        self.assertEqual(platforms.normalize(""), platforms.KNOWN)
        self.assertEqual(platforms.normalize("all"), platforms.KNOWN)
        self.assertEqual(platforms.normalize(" ALL "), platforms.KNOWN)

    def test_android_only(self):
        self.assertEqual(platforms.normalize("android"), ("android",))
        self.assertEqual(platforms.normalize("apk"), ("android",))

    def test_list_aliases_and_order(self):
        self.assertEqual(platforms.normalize("linux,android"), ("linux", "android"))
        self.assertEqual(platforms.normalize("win mac"), ("macos", "windows"))
        self.assertEqual(platforms.normalize("android;linux,android"), ("linux", "android"))

    def test_unknown_and_blank_list_fail(self):
        with self.assertRaises(ValueError):
            platforms.normalize("ios")
        with self.assertRaises(ValueError):
            platforms.normalize(",")

    def test_github_output_flags(self):
        text = platforms.github_output("android")
        self.assertIn("macos=false\n", text)
        self.assertIn("linux=false\n", text)
        self.assertIn("windows=false\n", text)
        self.assertIn("android=true\n", text)
        self.assertIn("platforms=android\n", text)


if __name__ == "__main__":
    unittest.main()
