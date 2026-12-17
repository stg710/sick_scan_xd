"""Local CoLa B emulator for testing fragmented TCP start markers.

Run from the repository root while exercising a native lidar client on port 2112.
The built-in scan fixture is used when the scan data file is empty.
"""

import importlib.util
from pathlib import Path
import time


emulator_path = Path(__file__).resolve().parents[1] / "emulator" / "test_server.py"
spec = importlib.util.spec_from_file_location("sick_scan_test_server", emulator_path)
emulator = importlib.util.module_from_spec(spec)
spec.loader.exec_module(emulator)


def send_fragmented(self, telegram, verbosity):
    if len(telegram) > 500 and telegram[:4] == b"\x02" * 4:
        # A leading noise byte forces resynchronization. The marker then
        # arrives in two TCP reads, exercising the partial-marker path.
        self.clientsocket.sendall(b"\x00" + telegram[:2])
        time.sleep(0.05)
        self.clientsocket.sendall(telegram[2:])
    else:
        self.clientsocket.sendall(telegram)


emulator.TestServer.sendBinaryTelegram = send_fragmented

if __name__ == "__main__":
    server = emulator.TestServer(2112)
    server.connect()
    server.run(20.0, "/dev/null")
