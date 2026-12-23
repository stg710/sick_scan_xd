"""Offline smoke tests for the native driver (Linux and Windows). Run from the repository root:
    python test/python/native_regression.py <build folder> [test class or test]
"""
import contextlib
import json
import os
import pathlib
import re
import signal
import socket
import subprocess
import sys
import tempfile
import threading
import time
import unittest
import zipfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
BUILD = pathlib.Path(sys.argv.pop(1)).resolve()
sys.path.insert(0, str(ROOT / "python/api"))
import sick_scan_api as api
from ci_result import RUNNER

WINDOWS = os.name == "nt"


def build_file(name):
    """Returns the path of a build output. Multi-config generators (Visual Studio) put it in build/Release."""
    for folder in (BUILD, BUILD / "Release"):
        if (folder / name).exists():
            return folder / name
    return BUILD / name


CALLER = build_file("sick_generic_caller.exe" if WINDOWS else "sick_generic_caller")
LIBRARY = build_file("sick_scan_xd_shared_lib.dll" if WINDOWS else "libsick_scan_xd_shared_lib.so")
SAMPLE_TEST = build_file("scansegment_sample_test.exe" if WINDOWS else "scansegment_sample_test")
ROBUSTNESS_TEST = build_file("parser_robustness_test.exe" if WINDOWS else "parser_robustness_test")
SICK_SAMPLES = ROOT / "test/data/sick_scansegmentapi"
MODEL = os.environ.get("REPLAY_MODEL", "lms1xx")
LAUNCH = ROOT / "launch" / {
    "lms1xx": "sick_lms_1xx.launch",
    "mrs1xxx": "sick_mrs_1xxx.launch",
    "lrs4xxx": "sick_lrs_4xxx.launch",
    "tim7xx": "sick_tim_7xx.launch",
}[MODEL]


@contextlib.contextmanager
def replay():
    with tempfile.TemporaryDirectory() as folder:
        with zipfile.ZipFile(ROOT / "test/docker/data.zip") as archive:
            data = archive.extract(f"{MODEL}_test01_tcp_data.json", folder)
        with socket.socket() as sock:
            sock.bind(("127.0.0.1", 0))
            port = sock.getsockname()[1]
        with open(pathlib.Path(folder) / "server.log", "w+") as log:
            server = subprocess.Popen([sys.executable, "-u", str(ROOT / "test/python/sopas_json_test_server.py"),
                                       f"--tcp_port={port}", f"--json_file={data}", "--repeat=0",
                                       "--verbosity=1"], stdout=log, stderr=subprocess.STDOUT)
            try:
                for _ in range(100):
                    if "listening on tcp port" in (pathlib.Path(folder) / "server.log").read_text():
                        break
                    if server.poll() is not None:
                        raise RuntimeError((pathlib.Path(folder) / "server.log").read_text())
                    time.sleep(0.05)
                else:
                    raise TimeoutError("SOPAS replay did not start")
                yield [str(LAUNCH), "hostname:=127.0.0.1", f"port:={port}", "sw_pll_only_publish:=False"]
            finally:
                server.terminate()
                server.wait(timeout=5)


class NativeRegression(unittest.TestCase):
    def test_removed_scanners(self):
        for name in ("sick_lrs_36x0", "sick_lrs_36x1", "sick_oem_15xx", "sick_ldmrs",
                     "sick_nav_2xx", "sick_nav_31x", "sick_nav_350", "sick_mrs_6xxx"):
            with self.subTest(scanner=name):
                proc = subprocess.run([CALLER, LAUNCH, f"scanner_type:={name}", "hostname:=127.0.0.1"],
                                      capture_output=True, timeout=5)
                self.assertEqual(proc.returncode, 1)
                self.assertIn(f"Unsupported scanner type: {name}".encode(), proc.stdout + proc.stderr)

    def test_interrupt(self):
        with replay() as args, tempfile.TemporaryDirectory() as folder:
            path = pathlib.Path(folder) / "caller.log"
            with path.open("w") as log:
                # Windows delivers Ctrl+Break (SIGBREAK) to a process group, not SIGINT to a single process.
                flags = subprocess.CREATE_NEW_PROCESS_GROUP if WINDOWS else 0
                proc = subprocess.Popen([CALLER, *args], stdout=log, stderr=subprocess.STDOUT, creationflags=flags)
                try:
                    for _ in range(200):
                        if b"Scanner ready for measurement" in path.read_bytes():
                            break
                        time.sleep(0.05)
                    else:
                        self.fail(path.read_text(errors="replace")[-1200:])
                    proc.send_signal(signal.CTRL_BREAK_EVENT if WINDOWS else signal.SIGINT)
                    self.assertEqual(proc.wait(timeout=10), 0)
                finally:
                    if proc.poll() is None:
                        proc.kill()
                        proc.wait()

    def test_cloud_callback(self):
        lib = api.SickScanApiLoadLibrary([], str(LIBRARY))
        received = threading.Event()

        @api.SickScanPointCloudMsgCallback
        def cloud(handle, msg):
            if msg.contents.width > 0 and msg.contents.height > 0 and msg.contents.data.size > 0:
                received.set()

        with replay() as args:
            handle = api.SickScanApiCreate(lib)
            self.assertTrue(handle)
            try:
                self.assertEqual(api.SickScanApiInitByLaunchfile(lib, handle, " ".join(args)), 0)
                self.assertEqual(api.SickScanApiRegisterCartesianPointCloudMsg(lib, handle, cloud), 0)
                self.assertTrue(received.wait(15), "No point cloud received")
                self.assertEqual(api.SickScanApiDeregisterCartesianPointCloudMsg(lib, handle, cloud), 0)
            finally:
                self.assertEqual(api.SickScanApiClose(lib, handle), 0)
                self.assertEqual(api.SickScanApiRelease(lib, handle), 0)


def udp_check(launch, *packets, src_ip="127.0.0.1", seconds=20.0, full_duration=False, expect_imu=False, expect_topic=None):
    """Runs scansegment_udp_check.py in a separate process and returns its JSON result."""
    command = [sys.executable, str(ROOT / "test/python/scansegment_udp_check.py"), f"--library={LIBRARY}",
               f"--launch={launch}", f"--src_ip={src_ip}", f"--seconds={seconds}"]
    command += [f"--packets={packet}" for packet in packets]
    command += ["--full_duration"] if full_duration else []
    command += ["--expect_imu"] if expect_imu else []
    command += [f"--expect_topic={expect_topic}"] if expect_topic else []
    proc = subprocess.run(command, capture_output=True, text=True, errors="replace", timeout=seconds + 60)
    lines = proc.stdout.strip().splitlines()
    if proc.returncode != 0 or not lines or not lines[-1].startswith("{"):
        raise AssertionError(f"scansegment_udp_check.py failed with exit code {proc.returncode}:\n"
                             f"{proc.stdout[-3000:]}\n{proc.stderr[-3000:]}")
    return json.loads(lines[-1])


def write_recorded_telegrams(path):
    """Writes one telegram of each type and scanner from the recordings in data.zip, each preceded by its length."""
    keywords = (b"sSN LMDscandata ", b"sSN LMDradardata ", b"sSN InertialMeasurementUnit ", b"sSN LFErec ",
                b"sSN LIDoutputstate ", b"sSN LIDinputstate ", b"sRA field")
    with zipfile.ZipFile(ROOT / "test/docker/data.zip") as archive, open(path, "wb") as output:
        for name in sorted(name for name in archive.namelist() if name.endswith("_tcp_data.json")):
            found = {}
            for payload in re.findall(rb'"tcp\.payload": *"([0-9a-f:]+)"', archive.read(name)):
                telegram = bytes.fromhex(payload.replace(b":", b"").decode())
                start = 8 if telegram.startswith(b"\2\2\2\2") else 1
                for keyword in keywords:
                    if telegram.startswith(keyword, start) and len(telegram) > len(found.get(keyword, b"")):
                        found[keyword] = telegram
            for telegram in found.values():
                output.write(len(telegram).to_bytes(4, "little") + telegram)


class ParserRobustness(unittest.TestCase):
    """Parsers of the driver with truncated and modified telegrams. Memory errors are detected in the sanitizer build."""

    def test_modified_telegrams(self):
        with tempfile.TemporaryDirectory() as folder:
            telegrams = pathlib.Path(folder) / "telegrams.bin"
            write_recorded_telegrams(telegrams)
            proc = subprocess.run([ROBUSTNESS_TEST, telegrams, SICK_SAMPLES], capture_output=True, text=True,
                                  errors="replace", timeout=240)
        self.assertEqual(proc.returncode, 0, proc.stdout[-1000:] + proc.stderr[-6000:])


class ScanSegmentRegression(unittest.TestCase):
    """multiScan and picoScan: SICK ScanSegmentAPI sample segments and recorded UDP scan data."""

    def test_sick_sample_parser(self):
        proc = subprocess.run([SAMPLE_TEST, SICK_SAMPLES], capture_output=True, text=True, errors="replace", timeout=60)
        self.assertEqual(proc.returncode, 0, proc.stdout[-3000:] + proc.stderr[-3000:])

    def test_sick_sample_msgpack_udp(self):
        # sample.msgpack: 2 scans of 10 beams and 2 echos with distances 123.456 mm and 456.123 mm
        result = udp_check("sick_multiscan.launch scandataformat:=1", f"msgpack:{SICK_SAMPLES / 'sample.msgpack'}")
        self.assertGreater(result["clouds"], 0, result)
        self.assertEqual(result["points"], 40, result)
        self.assertEqual(result["ranges"], [0.123, 0.456], result)

    def test_sick_sample_compact_udp(self):
        result = udp_check("sick_multiscan.launch scandataformat:=2", f"compact:{SICK_SAMPLES / 'sample.compact'}")
        self.assertGreater(result["clouds"], 0, result)
        self.assertEqual(result["points"], 40, result)
        self.assertEqual(result["ranges"], [0.123, 0.456], result)

    def test_sick_sample_30deg_msgpack_udp(self):
        # sample_30deg.msgpack: 16 scans of 30 beams and 3 echos, sent in several datagrams
        result = udp_check("sick_multiscan.launch scandataformat:=1", f"msgpack:{SICK_SAMPLES / 'sample_30deg.msgpack'}")
        self.assertGreater(result["clouds"], 0, result)
        self.assertEqual(result["points"], 16 * 30 * 3, result)

    def test_picoscan_compact_recording(self):
        topic = "/cloud_polar_unstructured_fullframe"
        result = udp_check("sick_picoscan.launch", "zip:picoscan_compact_test01_udp_scandata.json", expect_topic=topic)
        self.assertGreater(result["clouds"], 0, result)
        self.assertIn(topic, result["topics"], result)

    def test_multiscan_compact_recording_with_imu(self):
        topic = "/cloud_polar_unstructured_fullframe"
        result = udp_check("sick_multiscan.launch", "zip:20260518_multiscan_01.json", expect_imu=True, expect_topic=topic)
        self.assertGreater(result["clouds"], 0, result)
        self.assertIn(topic, result["topics"], result)
        self.assertGreater(result["imu"], 0, result)
        self.assertTrue(result["imu_finite"], result)

    def test_udp_from_other_sender_dropped(self):
        # hostname is 127.0.0.1. Datagrams from 127.0.0.2 are dropped unless udp_accept_any_sender is set.
        packets = "zip:picoscan_compact_test01_udp_scandata.json"
        result = udp_check("sick_picoscan.launch", packets, src_ip="127.0.0.2", seconds=6, full_duration=True)
        self.assertGreater(result["sent"], 0, result)
        self.assertEqual(result["clouds"], 0, result)
        result = udp_check("sick_picoscan.launch udp_accept_any_sender:=True", packets, src_ip="127.0.0.2")
        self.assertGreater(result["clouds"], 0, result)


if __name__ == "__main__":
    unittest.main(testRunner=RUNNER)
