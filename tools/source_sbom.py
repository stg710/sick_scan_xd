"""Write a CycloneDX 1.6 source inventory for the checked-out revision."""
import ast
import json
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def inventory():
    components = {}

    def add(group, name, source, version=None, vendor=None):
        ref = f"{group}/{name}"
        item = components.setdefault(ref, {
            "type": "library", "group": group, "name": name, "bom-ref": ref,
            "properties": [],
        })
        item["properties"].append({"name": "sick_scan_xd:source", "value": source})
        if version:
            item["version"] = version
            item["purl"] = f"pkg:generic/{name}@{version}"
        if vendor:
            item["cpe"] = f"cpe:2.3:a:{vendor}:{name}:{version}:*:*:*:*:*:*:*"

    header = (ROOT / "include/tinyxml2/tinyxml2.h").read_text()
    tinyxml2 = ".".join(re.search(rf"TIXML2_{part}_VERSION = (\d+);", header)[1]
                       for part in ("MAJOR", "MINOR", "PATCH"))
    add("bundled", "tinyxml2", "driver/src/tinyxml2", tinyxml2, "tinyxml2_project")
    header = (ROOT / "test/docker/jsoncpp/include/json/version.h").read_text()
    jsoncpp = re.search(r'JSONCPP_VERSION_STRING\s+"([^"]+)"', header)[1]
    add("bundled-test", "jsoncpp", "test/docker/jsoncpp", jsoncpp, "jsoncpp_project")
    if not (ROOT / "test/data/sick_scansegmentapi/LICENSE").is_file():
        raise ValueError("Review bundled test data test/data/sick_scansegmentapi")
    add("bundled-test", "scansegmentapi-sample-files", "test/data/sick_scansegmentapi")
    for name, path in {
        "msgpack11": "driver/src/sick_scansegment_xd/msgpack11",
        "toojpeg": "roswrap/src/toojpeg",
        "gnu-getopt": "roswrap/src/getopt",
        "boost_wrap": "roswrap/src/include/boost_wrap",
        "rossimu": "roswrap/src/rossimu",
    }.items():
        if not (ROOT / path).is_dir():
            raise ValueError(f"Review bundled component {path}")
        add("bundled", name, path)

    manifest = ET.parse(ROOT / "package.xml")
    for path in ("package.xml", "examples/ros2_example_application/package.xml"):
        for node in ET.parse(ROOT / path).getroot():
            if node.tag.endswith("depend"):
                add("ros", node.text.strip(), f"{path}#{node.tag}")
    for path in sorted(ROOT.glob("examples/*/CMakeLists.txt")) + [ROOT / "CMakeLists.txt"]:
        for name in re.findall(r"^\s*find_package\((\w+)", path.read_text(), re.M):
            if name != manifest.findtext("name"):
                add("system" if name == "jsoncpp" else "ros", name, str(path.relative_to(ROOT)))

    # Read import names without importing or executing driver code.
    files = subprocess.check_output(["git", "ls-files", "*.py"], cwd=ROOT, text=True).splitlines()
    local = {Path(path).stem for path in files} | {"common"}
    ros = {"ament_index_python", "launch", "launch_ros", "rclpy", "sensor_msgs_py"}
    aliases = {"mpl_toolkits": "matplotlib", "pcapng": "python-pcapng"}
    for path in files:
        imports = set()
        for node in ast.walk(ast.parse((ROOT / path).read_bytes(), filename=path)):
            if isinstance(node, ast.Import):
                imports.update(alias.name.split(".")[0] for alias in node.names)
            elif isinstance(node, ast.ImportFrom) and node.module and not node.level:
                imports.add(node.module.split(".")[0])
        external = imports - local - sys.stdlib_module_names
        for name in sorted({aliases.get(mod, mod) for mod in external}):
            group = "ros" if name in ros or f"ros/{name}" in components else "python"
            add(group, name, path)
    for path in sorted((ROOT / "test/docker/dockerfiles").glob("dockerfile*")):
        for packages in re.findall(r"^RUN python3? -m pip install (.+)", path.read_text(), re.M):
            for name in packages.split():
                add("python", name, str(path.relative_to(ROOT)))

    revision = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    return {
        "bomFormat": "CycloneDX", "specVersion": "1.6", "version": 1,
        "metadata": {"component": {
            "type": "application", "name": manifest.findtext("name"),
            "version": manifest.findtext("version"),
            "properties": [{"name": "git:revision", "value": revision}],
        }},
        "components": [components[key] for key in sorted(components)],
    }


if __name__ == "__main__":
    json.dump(inventory(), sys.stdout, indent=2)
    print()
