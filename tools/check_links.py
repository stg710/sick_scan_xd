"""Checks all internal links in the Markdown and reStructuredText files of the repository.

Each link and image must point to a file or folder that is tracked by git (case-sensitive), and each #fragment
to an existing heading or HTML id. Links to other websites are not checked. Run from any folder:
    python3 tools/check_links.py
"""
import pathlib
import posixpath
import re
import subprocess
import sys
import urllib.parse

ROOT = pathlib.Path(__file__).resolve().parents[1]
THIRD_PARTY = ("test/docker/jsoncpp/",)

FENCE = re.compile(r"^[ >]*(`{3,}|~{3,})")
TARGET = r"(<[^>\n]+>|(?:[^\s()\\]|\\.|\([^\s()]*\))*)"
MARKDOWN_LINKS = (
    re.compile(r"\]\(\s*" + TARGET + r"(?:\s+(?:\"[^\"]*\"|'[^']*'))?\s*\)"),  # [text](target "title") and images
    re.compile(r"^ {0,3}\[[^\]^]+\]:\s*" + TARGET, re.MULTILINE),  # [label]: target
    re.compile(r"<(?:a|img|source)\b[^>]*?\b(?:href|src|srcset)\s*=\s*[\"']([^\"']+)[\"']", re.IGNORECASE),
)
RST_LINKS = (
    re.compile(r"^\s*\.\. (?:\|[^|]+\| )?(?:image|figure|include|literalinclude)::\s*(\S+)", re.MULTILINE),
    re.compile(r"`[^`<]*<([^`>]+)>`_"),
    re.compile(r"^\s*\.\. _[^:\n]+:[ \t]+(\S+)", re.MULTILINE),
)


def tracked_paths():
    """Returns all files tracked by git (or new and not ignored) and their folders."""
    output = subprocess.check_output(["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"], cwd=ROOT)
    files = {name for name in output.decode().split("\0") if name and (ROOT / name).exists()}
    folders = {str(parent) for name in files for parent in pathlib.PurePosixPath(name).parents}
    return files, folders


def strip_code(text):
    """Blanks fenced code blocks and inline code, keeps the line numbers."""
    lines, fence = [], None
    for line in text.split("\n"):
        match = FENCE.match(line)
        if fence:
            if match and match.group(1).startswith(fence):
                fence = None
            lines.append("")
        elif match:
            fence = match.group(1)
            lines.append("")
        else:
            lines.append(line)
    return re.sub(r"(`+)(?!`)(.+?)(?<!`)\1(?!`)", lambda code: " " * len(code.group(0)), "\n".join(lines))


def slug(heading):
    """Returns the anchor GitHub generates for a heading."""
    heading = re.sub(r"!?\[([^\]]*)\]\([^)]*\)", r"\1", heading)
    code = re.split(r"(`[^`]*`)", heading)
    code = [part.strip("`") if part.startswith("`") else re.sub(r"<[^>]+>|[*\\]", "", part) for part in code]
    return re.sub(r"[^\w\- ]", "", "".join(code).strip().lower()).replace(" ", "-")


def anchors(text):
    """Returns all anchors of a Markdown file: headings and HTML ids."""
    found, used = set(), {}
    plain = strip_code(text)
    # The original lines are used for the headings, because inline code is part of the anchor.
    for original, line in zip(text.split("\n"), plain.split("\n")):
        match = re.match(r" {0,3}#{1,6}\s+(.*?)(?:\s+#+)?\s*$", original) if line.strip() else None
        if match:
            name = slug(match.group(1))
            count = used.get(name, 0)
            used[name] = count + 1
            found.add(f"{name}-{count}" if count else name)
    found.update(re.findall(r"<[^>]+\b(?:id|name)\s*=\s*[\"']([^\"']+)[\"']", plain))
    return found


def links(name, text):
    """Yields (line number, target) of all links in a file."""
    markdown = name.endswith(".md")
    plain = strip_code(text) if markdown else text
    for pattern in MARKDOWN_LINKS if markdown else RST_LINKS:
        for match in pattern.finditer(plain):
            yield plain.count("\n", 0, match.start(1)) + 1, match.group(1).strip("<>")


def check_link(name, target, files, folders, read):
    """Returns an error text for a broken internal link, otherwise None."""
    if re.match(r"[a-zA-Z][a-zA-Z0-9+.-]*:|//", target):
        return None
    path, _, fragment = target.partition("#")
    path, fragment = urllib.parse.unquote(path.partition("?")[0]), urllib.parse.unquote(fragment)
    if not path and not fragment:
        return "empty link"
    if path.startswith("/"):
        linked = posixpath.normpath(path.lstrip("/") or ".")
    else:
        linked = posixpath.normpath(posixpath.join(posixpath.dirname(name), path)) if path else name
    if linked not in files and linked not in folders:
        return "file not found"
    if fragment and linked.endswith(".md") and fragment not in anchors(read(linked)):
        return "heading not found"
    return None


def main():
    files, folders = tracked_paths()

    def read(name):
        return (ROOT / name).read_text(encoding="utf-8")

    count, errors = 0, 0
    for name in sorted(files):
        if not name.endswith((".md", ".rst")) or name.startswith(THIRD_PARTY):
            continue
        for line, target in links(name, read(name)):
            count += 1
            error = check_link(name, target, files, folders, read)
            if error:
                errors += 1
                print(f"{name}:{line}: {error}: {target}")
    print(f"{count} links checked, {errors} broken.")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
