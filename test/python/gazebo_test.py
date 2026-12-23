#!/usr/bin/env python3
"""Loads the URDF models into Gazebo Sim and checks the simulated scans and the collision models.

Requires the commands xacro and gz (gz-sim 8 or later). Runs without a display and without a GPU.
"""
import json
import math
import os
import pathlib
import re
import signal
import subprocess
import tempfile
import time
import unittest
import xml.etree.ElementTree as xml

ROOT = pathlib.Path(__file__).resolve().parents[2]
WALL_DISTANCE = 1.5  # from the scan center to the wall in m
SPACING = 400.0  # between two lidars in m, larger than their range
TIMEOUT = 90  # seconds until the first message of a topic

# Macro: (file, number of layers), 0 layers for a radar, which Gazebo can't simulate
MODELS = {
    "sick_tim_240": ("sick_tim240.urdf.xacro", 1),
    "sick_tim_4xx": ("sick_scan.urdf.xacro", 1),
    "sick_tim_5xx": ("sick_scan.urdf.xacro", 1),
    "sick_tim_56x": ("sick_scan.urdf.xacro", 1),
    "sick_tim_57x": ("sick_scan.urdf.xacro", 1),
    "sick_tim_7xx": ("sick_scan.urdf.xacro", 1),
    "sick_tim_7xxS": ("sick_scan.urdf.xacro", 1),
    "sick_lms_1xx": ("sick_lms1xx.urdf.xacro", 1),
    "sick_lms_1xxx": ("sick_lms1xxx.urdf.xacro", 1),
    "sick_lms_4xxx": ("sick_lms4xxx.urdf.xacro", 1),
    "sick_lms_5xx": ("sick_lms5xx.urdf.xacro", 1),
    "sick_lrs_4xxx": ("sick_lrs4xxx.urdf.xacro", 1),
    "sick_mrs_1xxx": ("sick_mrs1xxx.urdf.xacro", 4),
    "sick_multiscan": ("sick_multiscan.urdf.xacro", 16),
    "sick_picoscan_1xx": ("sick_picoscan_1xx.urdf.xacro", 1),
    "sick_rms_xxxx": ("sick_rms.urdf.xacro", 0),
}


def run(*command):
    proc = subprocess.run([str(arg) for arg in command], capture_output=True, text=True, timeout=TIMEOUT)
    if proc.returncode != 0:
        raise AssertionError(f"{command} failed with exit code {proc.returncode}:\n{proc.stdout}\n{proc.stderr}")
    return proc.stdout


def load_model(folder, macro, file, layers):
    """Expands the macro and returns the root of the URDF and the model converted to SDF."""
    source, urdf = folder / f"{macro}.xacro", folder / f"{macro}.urdf"
    topic = f'ros_topic="{macro}"' if layers else ""
    source.write_text(f"""<robot xmlns:xacro="http://ros.org/wiki/xacro" name="{macro}">
        <xacro:include filename="{ROOT / 'urdf' / file}" />
        <xacro:{macro} name="laser" {topic} />
        </robot>""")
    text = run("xacro", source).replace("package://sick_scan_xd/", f"file://{ROOT}/")
    urdf.write_text(text)
    return xml.fromstring(text), xml.fromstring(run("gz", "sdf", "-p", urdf)).find("model")


def place(model, name, x, y, z, static):
    model = xml.fromstring(xml.tostring(model))
    model.set("name", name)
    for tag in ("pose", "static"):
        for element in model.findall(tag):
            model.remove(element)
    xml.SubElement(model, "pose").text = f"{x} {y} {z} 0 0 0"
    xml.SubElement(model, "static").text = str(static).lower()
    return xml.tostring(model, encoding="unicode")


def box(name, x, y, z, size):
    shape = f"<geometry><box><size>{size}</size></box></geometry>"
    return f"""<model name="{name}"><static>true</static><pose>{x} {y} {z} 0 0 0</pose><link name="link">
        <visual name="visual">{shape}</visual><collision name="collision">{shape}</collision></link></model>"""


class GazeboTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(folder.cleanup)
        path = pathlib.Path(folder.name)
        world = ["""<sdf version="1.9"><world name="test"><gravity>0 0 -9.8</gravity>
            <plugin filename="gz-sim-physics-system" name="gz::sim::systems::Physics" />
            <plugin filename="gz-sim-scene-broadcaster-system" name="gz::sim::systems::SceneBroadcaster" />
            <plugin filename="gz-sim-sensors-system" name="gz::sim::systems::Sensors">
            <render_engine>ogre2</render_engine></plugin>"""]
        cls.urdf = {}
        for index, (macro, (file, layers)) in enumerate(MODELS.items()):
            cls.urdf[macro], model = load_model(path, macro, file, layers)
            y = index * SPACING
            # A fixed lidar in front of a wall
            world.append(place(model, f"{macro}_scan", 0, y, 10, True))
            world.append(box(f"{macro}_wall", WALL_DISTANCE + 0.05, y, 10, "0.1 8 4"))
            # A second one falls on a platform outside of the scan plane
            for sensor in model.iter("link"):
                for element in sensor.findall("sensor"):
                    sensor.remove(element)
            world.append(box(f"{macro}_platform", 0, y, -0.5, "2 2 1"))
            world.append(place(model, f"{macro}_drop", 0, y, 0.3, False))
        (path / "world.sdf").write_text("\n".join(world) + "</world></sdf>")

        os.environ["GZ_PARTITION"] = f"sick_scan_xd_{os.getpid()}"
        cls.log = open(path / "gazebo.log", "w+")
        cls.addClassCleanup(cls.log.close)
        cls.gazebo = subprocess.Popen(["gz", "sim", "-s", "-r", "-v", "2", "--headless-rendering", str(path / "world.sdf")],
                                      stdout=cls.log, stderr=subprocess.STDOUT, start_new_session=True)
        cls.addClassCleanup(cls.stop)

    @classmethod
    def stop(cls):
        os.killpg(cls.gazebo.pid, signal.SIGKILL)
        cls.gazebo.wait()

    def receive(self, topic):
        try:
            proc = subprocess.run(["gz", "topic", "--echo", "--json-output", "-n", "1", "-t", topic],
                                  capture_output=True, text=True, timeout=TIMEOUT)
            # The command can print further messages of a fast sensor before it stops.
            return json.JSONDecoder().raw_decode(proc.stdout.lstrip())[0]
        except (subprocess.TimeoutExpired, json.JSONDecodeError):
            self.log.seek(0)
            self.fail(f"No message on {topic}, Gazebo exit code {self.gazebo.poll()}:\n{self.log.read()[-3000:]}")

    def test_all_products_have_a_model(self):
        header = (ROOT / "include/sick_scan/sick_generic_parser.h").read_text()
        products = set(re.findall(r'#define SICK_SCANNER_\w+_NAME "(\w+)"', header))
        self.assertTrue(products)
        macros = set(MODELS) | {"sick_picoscan"}  # macro sick_picoscan_1xx
        self.assertEqual(products - macros, set())

    def test_scans(self):
        for macro, (_, layers) in MODELS.items():
            if layers == 0:
                self.assertIsNone(self.urdf[macro].find(".//sensor"))
                continue
            with self.subTest(macro):
                scan = self.receive(f"/{macro}")
                sensor = self.urdf[macro].find(".//sensor")
                samples = int(sensor.findtext(".//horizontal/samples"))
                # The frame of the scan is the link of the sensor, so ROS can transform the scan.
                self.assertEqual(scan["frame"], self.urdf[macro].find(".//gazebo[sensor]").get("reference"))
                self.assertIsNotNone(self.urdf[macro].find(f"link[@name='{scan['frame']}']"))
                self.assertEqual(scan["count"], samples)
                self.assertEqual(scan["verticalCount"], layers)
                self.assertEqual(len(scan["ranges"]), samples * layers)
                self.assertAlmostEqual(scan["angleMin"], float(sensor.findtext(".//horizontal/min_angle")), 3)
                self.assertAlmostEqual(scan["angleMax"], float(sensor.findtext(".//horizontal/max_angle")), 3)
                ranges = [float(value) for value in scan["ranges"]]
                hits = [value for value in ranges if math.isfinite(value)]
                # The wall is the closest object. Shorter ranges are hits on the housing.
                noise = 5 * float(sensor.findtext(".//noise/stddev"))
                self.assertGreater(min(hits), WALL_DISTANCE - 0.1 - noise)
                elevation = float(sensor.findtext(".//vertical/min_angle"))  # of the first layer
                self.assertAlmostEqual(ranges[samples // 2], WALL_DISTANCE / math.cos(elevation), delta=0.1 + noise)

    def heights(self):
        """Returns the simulation time and the heights of the falling models."""
        message = self.receive("/world/test/pose/info")
        stamp = message["header"]["stamp"]
        poses = {pose["name"]: pose["position"].get("z", 0) for pose in message["pose"]}
        return int(stamp.get("sec", 0)) + stamp.get("nsec", 0) * 1e-9, {macro: poses[f"{macro}_drop"] for macro in MODELS}

    def test_collision_models(self):
        # Wait until all models have fallen and rest for one second of simulation time.
        end = time.monotonic() + TIMEOUT
        start, resting = self.heights()
        while time.monotonic() < end:
            time.sleep(0.2)
            now, heights = self.heights()
            if any(height > 0.25 or abs(height - resting[macro]) > 0.001 for macro, height in heights.items()):
                start, resting = now, heights
            elif now - start >= 1:
                break
        for macro, height in heights.items():
            with self.subTest(macro):
                self.assertGreater(height, -0.01, "fell through the platform")
                self.assertLess(height, 0.25, "did not fall")


if __name__ == "__main__":
    unittest.main(verbosity=2)
