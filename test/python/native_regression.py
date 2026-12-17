"""Offline smoke tests for the native Linux driver. Run from the repository root."""
import contextlib
import os
import pathlib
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

CALLER = BUILD / "sick_generic_caller"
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
                proc = subprocess.Popen([CALLER, *args], stdout=log, stderr=subprocess.STDOUT)
                try:
                    for _ in range(200):
                        if b"Scanner ready for measurement" in path.read_bytes():
                            break
                        time.sleep(0.05)
                    else:
                        self.fail(path.read_text(errors="replace")[-1200:])
                    proc.send_signal(signal.SIGINT)
                    self.assertEqual(proc.wait(timeout=10), 0)
                finally:
                    if proc.poll() is None:
                        proc.kill()
                        proc.wait()

    def test_cloud_callback(self):
        lib = api.SickScanApiLoadLibrary([], str(BUILD / "libsick_scan_xd_shared_lib.so"))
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


if __name__ == "__main__":
    unittest.main(verbosity=2)
