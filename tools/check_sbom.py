"""Summarize Grype matches without hiding version matches for patched sources."""
import hashlib
import json
import sys
from pathlib import Path

# Debian tinyxml 2.6.2-7 patches applied in 36de25c. Re-review on source changes.
PATCHED = "22e8344cc3cb03da72cb64640d99a690d0e39381838c54d24ff7cfc471133053"
BACKPORTS = {"CVE-2021-42260", "CVE-2023-34194"}
PARSER = Path(__file__).resolve().parents[1] / "driver/src/tinyxml/tinyxmlparser.cpp"


def check(report, digest):
    pending = 0
    for match in report["matches"]:
        artifact = match["artifact"]
        cve = match["vulnerability"]["id"]
        patched = (artifact["id"] == "bundled/tinyxml" and artifact["version"] == "2.6.2"
                   and cve in BACKPORTS and digest == PATCHED)
        label = "backport verified" if patched else "review required"
        print(f'{artifact["id"]} {artifact["version"]} {cve} ({label})')
        if not patched:
            pending += 1
    print(f"{pending} matches require review.")
    return pending


if __name__ == "__main__":
    report = json.loads(Path(sys.argv[1]).read_text())
    sys.exit(1 if check(report, hashlib.sha256(PARSER.read_bytes()).hexdigest()) else 0)
