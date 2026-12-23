"""Runs the driver for multiScan or picoScan with a local SOPAS test server, sends UDP scan data
and reports the received point clouds and IMU messages as JSON on the last line of stdout.

Used by native_regression.py. Each run uses its own process, because the driver API keeps global state.

Packet sources (--packets, repeatable):
  zip:<member>         UDP datagrams recorded in test/docker/data.zip, a json list of
                       [timestamp, hex] (scan data) or [timestamp, port, hex] (port 7503: imu data)
  msgpack:<file>       a msgpack payload without framing, sent as STX + length + payload + CRC32
  compact:<file>       a compact telegram including STX and CRC, sent unchanged
Telegrams longer than one Ethernet frame are split into datagrams of 1472 bytes like a sensor does.
"""
import argparse
import ctypes
import json
import os
import pathlib
import socket
import struct
import subprocess
import sys
import threading
import time
import zipfile
import zlib

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "python/api"))
import sick_scan_api as api

MAX_DATAGRAM = 1472


def free_port(kind):
    with socket.socket(socket.AF_INET, kind) as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]


def fragments(telegram):
    return [telegram[n:n + MAX_DATAGRAM] for n in range(0, len(telegram), MAX_DATAGRAM)]


def load_packets(spec):
    """Returns a list of (kind, datagram) with kind "scan" or "imu"."""
    source, _, name = spec.partition(":")
    if source == "zip":
        with zipfile.ZipFile(ROOT / "test/docker/data.zip") as archive:
            entries = json.loads(archive.read(name))
        return [("imu" if len(entry) == 3 and entry[1] == 7503 else "scan", bytes.fromhex(entry[-1])) for entry in entries]
    payload = pathlib.Path(name).read_bytes()
    if source == "msgpack":
        telegram = b"\x02\x02\x02\x02" + struct.pack("<I", len(payload)) + payload + struct.pack("<I", zlib.crc32(payload))
    elif source == "compact":
        telegram = payload
    else:
        raise ValueError(f"unknown packet source {spec}")
    return [("scan", datagram) for datagram in fragments(telegram)]


class Receiver:
    """Collects polar point clouds and imu messages from the driver API callbacks."""

    def __init__(self):
        self.lock = threading.Lock()
        self.clouds = 0
        self.points = 0
        self.topics = set()
        self.ranges = set()
        self.imu = 0
        self.imu_finite = True
        self.cloud_callback = api.SickScanPointCloudMsgCallback(self.on_cloud)
        self.imu_callback = api.SickScanImuMsgCallback(self.on_imu)

    def on_cloud(self, handle, msg_ptr):
        msg = msg_ptr.contents
        num_points = msg.width * msg.height
        offset = None
        for n in range(msg.fields.size):
            if api.ctypesCharArrayToString(msg.fields.buffer[n].name) == "range":
                offset = msg.fields.buffer[n].offset
        ranges = set()
        if offset is not None and msg.data.size >= num_points * msg.point_step:
            data = ctypes.string_at(msg.data.buffer, msg.data.size)
            for n in range(num_points):
                value = struct.unpack_from("<f", data, n * msg.point_step + offset)[0]
                if value > 0:
                    ranges.add(round(value, 3))
        with self.lock:
            self.clouds += 1
            self.points = max(self.points, num_points)
            self.topics.add(api.ctypesCharArrayToString(msg.topic))
            if len(self.ranges) < 1000:
                self.ranges.update(ranges)

    def on_imu(self, handle, msg_ptr):
        msg = msg_ptr.contents
        values = [msg.orientation.x, msg.orientation.y, msg.orientation.z, msg.orientation.w,
                  msg.angular_velocity.x, msg.angular_velocity.y, msg.angular_velocity.z,
                  msg.linear_acceleration.x, msg.linear_acceleration.y, msg.linear_acceleration.z]
        with self.lock:
            self.imu += 1
            self.imu_finite = self.imu_finite and all(value == value and abs(value) != float("inf") for value in values)

    def done(self, expect_imu, expect_topic):
        with self.lock:
            return (self.clouds > 0 and (self.imu > 0 or not expect_imu)
                    and (expect_topic in self.topics or not expect_topic))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--library", required=True)
    parser.add_argument("--launch", required=True, help="launch file and arguments, e.g. \"sick_picoscan.launch scandataformat:=2\"")
    parser.add_argument("--packets", action="append", required=True)
    parser.add_argument("--src_ip", default="127.0.0.1", help="source address of the udp datagrams")
    parser.add_argument("--seconds", type=float, default=20.0, help="maximum time to send")
    parser.add_argument("--full_duration", action="store_true", help="always send for --seconds, e.g. if nothing should be received")
    parser.add_argument("--expect_imu", action="store_true", help="send until an imu message is received")
    parser.add_argument("--expect_topic", help="send until a point cloud with this topic is received")
    args = parser.parse_args()

    packets = [packet for spec in args.packets for packet in load_packets(spec)]
    sopas_port = free_port(socket.SOCK_STREAM)
    ports = {"scan": free_port(socket.SOCK_DGRAM), "imu": free_port(socket.SOCK_DGRAM)}
    launch = (f"{ROOT / 'launch' / args.launch} hostname:=127.0.0.1 udp_receiver_ip:=127.0.0.1 sopas_tcp_port:={sopas_port} "
              f"udp_port:={ports['scan']} imu_udp_port:={ports['imu']} check_udp_receiver_port:={free_port(socket.SOCK_DGRAM)}")

    server = subprocess.Popen([sys.executable, "-u", str(ROOT / "test/python/multiscan_sopas_test_server.py"),
                               f"--tcp_port={sopas_port}", "--cola_binary=0"],
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    lib = api.SickScanApiLoadLibrary([], args.library)
    handle = api.SickScanApiCreate(lib)
    receiver = Receiver()
    sent = 0
    try:
        line = server.stdout.readline()
        while line and "listening on tcp port" not in line:
            line = server.stdout.readline()
        threading.Thread(target=server.stdout.read, daemon=True).start()  # drain server output
        if api.SickScanApiInitByLaunchfile(lib, handle, launch) != 0:
            raise RuntimeError("SickScanApiInitByLaunchfile failed")
        api.SickScanApiRegisterPolarPointCloudMsg(lib, handle, receiver.cloud_callback)
        api.SickScanApiRegisterImuMsg(lib, handle, receiver.imu_callback)
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sender:
            sender.bind((args.src_ip, 0))
            deadline = time.monotonic() + args.seconds
            while time.monotonic() < deadline and (args.full_duration or not receiver.done(args.expect_imu, args.expect_topic)):
                for kind, datagram in packets:
                    sender.sendto(datagram, ("127.0.0.1", ports[kind]))
                    sent += 1
                    time.sleep(0.0005)
        time.sleep(1.0)
        api.SickScanApiDeregisterPolarPointCloudMsg(lib, handle, receiver.cloud_callback)
        api.SickScanApiDeregisterImuMsg(lib, handle, receiver.imu_callback)
    finally:
        api.SickScanApiClose(lib, handle)
        api.SickScanApiRelease(lib, handle)
        server.terminate()
        server.wait(timeout=10)
    with receiver.lock:
        result = {"sent": sent, "clouds": receiver.clouds, "points": receiver.points, "topics": sorted(receiver.topics),
                  "ranges": sorted(receiver.ranges)[:50], "imu": receiver.imu, "imu_finite": receiver.imu_finite}
    print(json.dumps(result), flush=True)
    os._exit(0)  # do not wait for driver threads at interpreter shutdown


if __name__ == "__main__":
    main()
