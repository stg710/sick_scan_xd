"""Unit tests of tools/check_links.py. Run from the repository root: python3 test/python/test_check_links.py"""
import pathlib
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "tools"))
import check_links  # noqa: E402

PAGES = {
    "README.md": "# Title\n## Use `cmake` & go\n## Same\n## Same\n<a id=\"html\"></a>\n```sh\n# no heading\n```\n",
    "doc/guide.md": "# Guide\n",
    "doc/My Image.png": "",
}
FOLDERS = {".", "doc"}


class CheckLinks(unittest.TestCase):
    def check(self, target, name="README.md"):
        return check_links.check_link(name, target, set(PAGES), FOLDERS, PAGES.__getitem__)

    def test_valid(self):
        for target in ("doc/guide.md", "doc/guide.md#guide", "#use-cmake--go", "#same", "#same-1", "#html", "doc/", "doc",
                       "doc/My%20Image.png", "/doc/guide.md", "https://example.com/missing", "mailto:a@example.com"):
            self.assertIsNone(self.check(target), target)
        self.assertIsNone(self.check("../README.md#title", "doc/guide.md"))

    def test_broken(self):
        for target in ("missing.png", "doc/Guide.md", "#same-2", "#no-heading", "doc/guide.md#title", "../README.md", "#"):
            self.assertIsNotNone(self.check(target), target)

    def test_links_found(self):
        text = ("[a](a.md) ![b](b.png \"title\") [![c](c.png)](d.md)\n<img src=\"e.png\">\n[f]: f.md\n"
                "`[code](x.md)`\n```\n[code](y.md)\n```\n[g](g_(1).md) [h](<h i.md>)\n")
        targets = sorted(target for _, target in check_links.links("README.md", text))
        self.assertEqual(targets, ["a.md", "b.png", "c.png", "d.md", "e.png", "f.md", "g_(1).md", "h i.md"])
        rst = ".. image:: a.png\n`text <b.md>`_\n.. _c: c.md\n"
        self.assertEqual(sorted(target for _, target in check_links.links("x.rst", rst)), ["a.png", "b.md", "c.md"])


if __name__ == "__main__":
    unittest.main(verbosity=2)
