"""Offline smoke tests for the ROS 2 driver node on Linux and Windows.

Run from the repository root with ROS 2 and the colcon install space sourced:
    python test/python/ros2_regression.py

Each test starts sick_generic_caller from the install space against a local test server and checks the ROS 2
messages it publishes:
  - LMS1xx: recorded SOPAS replay, point cloud and laser scan
  - multiScan: SICK ScanSegmentAPI sample segments and a recording with IMU data sent over UDP
  - Ctrl+C (Linux) resp. Ctrl+Break (Windows) stops the node
"""
import contextlib
import math
import os
import pathlib
import signal
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time
import unittest
import zipfile

import rclpy
from ament_index_python.packages import get_package_prefix, get_package_share_directory
from rclpy.executors import SingleThreadedExecutor
from rclpy.qos import qos_profile_sensor_data
from sensor_msgs.msg import Imu, LaserScan, PointCloud2

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "test/python"))
from scansegment_udp_check import free_port, load_packets  # noqa: E402

WINDOWS = os.name == "nt"
PREFIX = pathlib.Path(get_package_prefix("sick_scan_xd"))
CALLER = PREFIX / "lib/sick_scan_xd" / ("sick_generic_caller.exe" if WINDOWS else "sick_generic_caller")
LAUNCH = pathlib.Path(get_package_share_directory("sick_scan_xd")) / "launch"
SICK_SAMPLES = ROOT / "test/data/sick_scansegmentapi"


class Session:
    """One subscriber node and executor for all tests. Creating a node per test crashed rclpy on Windows."""

    def __init__(self):
        self.node = rclpy.create_node(f"ros2_regression_{os.getpid()}")
        self.executor = SingleThreadedExecutor()
        self.executor.add_node(self.node)
        self.lock = threading.Lock()  # serializes spinning and changes to the subscriptions
        self.stopped = threading.Event()
        self.thread = threading.Thread(target=self.spin, daemon=True)
        self.thread.start()

    def spin(self):
        while not self.stopped.is_set():
            with self.lock:
                self.executor.spin_once(timeout_sec=0.05)
            time.sleep(0.001)

    def close(self):
        self.stopped.set()
        self.thread.join(timeout=5)
        self.executor.remove_node(self.node)
        self.node.destroy_node()


SESSION = None


class Collector:
    """Subscribes to topics and keeps the received messages."""

    def __init__(self, topics):
        self.lock = threading.Lock()
        self.messages = {topic: [] for topic in topics}
        with SESSION.lock:
            # Sensor data QoS (best effort) is compatible with reliable and best effort publishers.
            self.subscriptions = [SESSION.node.create_subscription(
                msg_type, topic, lambda msg, topic=topic: self.add(topic, msg), qos_profile_sensor_data)
                for topic, msg_type in topics.items()]

    def add(self, topic, msg):
        with self.lock:
            if len(self.messages[topic]) < 200:
                self.messages[topic].append(msg)

    def count(self, topic):
        with self.lock:
            return len(self.messages[topic])

    def get(self, topic):
        with self.lock:
            return list(self.messages[topic])

    def close(self):
        with SESSION.lock:
            for subscription in self.subscriptions:
                SESSION.node.destroy_subscription(subscription)


@contextlib.contextmanager
def background(command, log_path, ready_text=None):
    """Starts a process with its output in log_path, optionally waits for ready_text, and stops it at the end."""
    flags = subprocess.CREATE_NEW_PROCESS_GROUP if WINDOWS else 0
    with open(log_path, "w") as log:
        proc = subprocess.Popen([str(part) for part in command], stdout=log, stderr=subprocess.STDOUT,
                                creationflags=flags)
    debugger = attach_debugger(proc) if str(command[0]) == str(CALLER) else None
    try:
        if ready_text:
            deadline = time.monotonic() + 15
            while ready_text not in pathlib.Path(log_path).read_text(errors="replace"):
                if proc.poll() is not None or time.monotonic() > deadline:
                    raise RuntimeError(f"{command[1] if len(command) > 1 else command[0]} did not start:\n"
                                       + pathlib.Path(log_path).read_text(errors="replace")[-3000:])
                time.sleep(0.05)
        yield proc
    finally:
        if proc.poll() is None:
            proc.kill()
        proc.wait(timeout=10)
        if debugger:
            try:
                debugger.wait(timeout=30)
            except subprocess.TimeoutExpired:
                debugger.kill()


def attach_debugger(proc):
    """Windows diagnostics: if ROS2_REGRESSION_CDB names cdb.exe, attach it to the driver. Ctrl+Break is passed
    on to the driver, and the call stacks of an access violation are printed to stdout."""
    cdb = os.environ.get("ROS2_REGRESSION_CDB")
    if not WINDOWS or not cdb:
        return None
    on_crash = "!analyze -v; .ecxr; kn 80; ~*kn 40; q"
    commands = f'sxi 0x40010005; sxi 0x40010008; sxe -c "kn 80; gn" -c2 "{on_crash}" av; g'
    debugger = subprocess.Popen([cdb, "-p", str(proc.pid), "-c", commands], stdin=subprocess.DEVNULL)
    time.sleep(3)  # let the debugger attach before the test continues
    return debugger


def interrupt(proc):
    """Sends Ctrl+C (Linux) resp. Ctrl+Break (Windows) and returns the exit code."""
    proc.send_signal(signal.CTRL_BREAK_EVENT if WINDOWS else signal.SIGINT)
    return proc.wait(timeout=20)


def log_tail(path):
    return pathlib.Path(path).read_text(errors="replace")[-4000:]


def wait_for(condition, seconds, action=None):
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        if condition():
            return True
        if action:
            action()
        else:
            time.sleep(0.1)
    return condition()


def cloud_ranges(msg):
    """Returns the rounded distances of the points of a PointCloud2 with float32 fields x, y and z."""
    offsets = {field.name: field.offset for field in msg.fields}
    endian = ">" if msg.is_bigendian else "<"
    data = bytes(msg.data)
    ranges = set()
    for n in range(msg.width * msg.height):
        base = n * msg.point_step
        x, y, z = (struct.unpack_from(endian + "f", data, base + offsets[name])[0] for name in ("x", "y", "z"))
        ranges.add(round(math.sqrt(x * x + y * y + z * z), 3))
    return ranges


class Ros2Regression(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)
        self.path = pathlib.Path(self.folder.name)

    def collector(self, topics):
        collector = Collector(topics)
        self.addCleanup(collector.close)
        return collector

    def test_lms1xx_replay(self):
        with zipfile.ZipFile(ROOT / "test/docker/data.zip") as archive:
            data = archive.extract("lms1xx_test01_tcp_data.json", self.path)
        port = free_port(socket.SOCK_STREAM)
        server = [sys.executable, "-u", ROOT / "test/python/sopas_json_test_server.py", f"--tcp_port={port}",
                  f"--json_file={data}", "--repeat=0", "--verbosity=1"]
        collector = self.collector({"/cloud": PointCloud2, "/scan": LaserScan})
        caller = [CALLER, LAUNCH / "sick_lms_1xx.launch", "hostname:=127.0.0.1", f"port:={port}",
                  "sw_pll_only_publish:=False"]
        with background(server, self.path / "server.log", "listening on tcp port"), \
                background(caller, self.path / "caller.log") as proc:
            received = wait_for(lambda: collector.count("/cloud") >= 3 and collector.count("/scan") >= 3, 30)
            self.assertTrue(received, log_tail(self.path / "caller.log"))
            cloud = collector.get("/cloud")[-1]
            self.assertGreater(cloud.width * cloud.height, 0)
            scan = collector.get("/scan")[-1]
            self.assertGreater(len(scan.ranges), 0)
            self.assertEqual(interrupt(proc), 0, log_tail(self.path / "caller.log"))

    def run_scansegment(self, launch_args, packet_specs, topics, done):
        """Runs the driver with a multiScan SOPAS test server and sends UDP packets until done() is true."""
        packets = [packet for spec in packet_specs for packet in load_packets(spec)]
        sopas_port = free_port(socket.SOCK_STREAM)
        ports = {"scan": free_port(socket.SOCK_DGRAM), "imu": free_port(socket.SOCK_DGRAM)}
        server = [sys.executable, "-u", ROOT / "test/python/multiscan_sopas_test_server.py",
                  f"--tcp_port={sopas_port}", "--cola_binary=0"]
        caller = [CALLER, *launch_args, "hostname:=127.0.0.1", "udp_receiver_ip:=127.0.0.1",
                  f"sopas_tcp_port:={sopas_port}", f"udp_port:={ports['scan']}", f"imu_udp_port:={ports['imu']}",
                  f"check_udp_receiver_port:={free_port(socket.SOCK_DGRAM)}"]
        collector = self.collector(topics)
        with background(server, self.path / "server.log", "listening on tcp port"), \
                background(caller, self.path / "caller.log") as proc, \
                socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sender:
            sender.bind(("127.0.0.1", 0))

            def send():
                for kind, datagram in packets:
                    sender.sendto(datagram, ("127.0.0.1", ports[kind]))
                    time.sleep(0.0005)

            received = wait_for(lambda: done(collector), 40, send)
            self.assertTrue(received, {topic: collector.count(topic) for topic in topics} | {
                "caller.log": log_tail(self.path / "caller.log")})
            self.assertEqual(interrupt(proc), 0, log_tail(self.path / "caller.log"))
        return collector

    def test_multiscan_sick_sample_msgpack(self):
        # sample.msgpack: 2 scans of 10 beams and 2 echos with distances 123.456 mm and 456.123 mm
        topic = "/cloud_unstructured_segments"
        collector = self.run_scansegment([LAUNCH / "sick_multiscan.launch", "scandataformat:=1"],
                                         [f"msgpack:{SICK_SAMPLES / 'sample.msgpack'}"], {topic: PointCloud2},
                                         lambda c: c.count(topic) >= 3)
        msg = collector.get(topic)[-1]
        self.assertEqual(msg.width * msg.height, 40)
        self.assertEqual(cloud_ranges(msg), {0.123, 0.456})

    def test_multiscan_sick_sample_compact(self):
        topic = "/cloud_unstructured_segments"
        collector = self.run_scansegment([LAUNCH / "sick_multiscan.launch", "scandataformat:=2"],
                                         [f"compact:{SICK_SAMPLES / 'sample.compact'}"], {topic: PointCloud2},
                                         lambda c: c.count(topic) >= 3)
        msg = collector.get(topic)[-1]
        self.assertEqual(msg.width * msg.height, 40)
        self.assertEqual(cloud_ranges(msg), {0.123, 0.456})

    def test_multiscan_recording_with_imu(self):
        topics = {"/cloud_unstructured_fullframe": PointCloud2, "/sick_scansegment_xd/imu": Imu}
        collector = self.run_scansegment([LAUNCH / "sick_multiscan.launch"], ["zip:20260518_multiscan_01.json"],
                                         topics, lambda c: all(c.count(topic) > 0 for topic in topics))
        self.assertGreater(collector.get("/cloud_unstructured_fullframe")[-1].width, 0)
        for imu in collector.get("/sick_scansegment_xd/imu"):
            values = [imu.orientation.x, imu.orientation.y, imu.orientation.z, imu.orientation.w,
                      imu.angular_velocity.x, imu.angular_velocity.y, imu.angular_velocity.z,
                      imu.linear_acceleration.x, imu.linear_acceleration.y, imu.linear_acceleration.z]
            self.assertTrue(all(math.isfinite(value) for value in values), imu)


if __name__ == "__main__":
    if WINDOWS:
        signal.signal(signal.SIGBREAK, signal.SIG_IGN)  # Ctrl+Break is meant for the driver only
    rclpy.init()
    SESSION = Session()
    try:
        result = unittest.main(verbosity=2, exit=False).result
    finally:
        SESSION.close()
        rclpy.shutdown()
    sys.exit(0 if result.wasSuccessful() else 1)
