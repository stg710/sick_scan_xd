"""Unit tests of tools/build_manual.py. Run from the repository root: python3 test/python/test_build_manual.py"""
import pathlib
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "tools"))
import build_manual  # noqa: E402

PAGES = {
    "doc/a.md": "# A\n\n## Start\n\n[b](products/b.md) [start of b](products/b.md#start) [here](#start) `[x](y.md)`\n",
    "doc/products/b.md": "# B\n\n## Start\n\n![i](../i.png) [r](../../README.md#x) [w](https://example.com)\n\n```sh\n# [c](d.md)\n```\n",
}


class BuildManual(unittest.TestCase):
    def test_build(self):
        text = build_manual.build(PAGES)
        for line in ("## A", "### Start", "## B", "* [A](#a)", "  * [Start](#start)", "  * [Start](#start-1)",
                     "[b](#b) [start of b](#start-1) [here](#start) `[x](y.md)`",
                     "![i](i.png) [r](../README.md#x) [w](https://example.com)", "# [c](d.md)"):
            self.assertIn(line, text.split("\n"))


if __name__ == "__main__":
    unittest.main()
