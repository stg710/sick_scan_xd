# Handover: input validation, UDP sender filter, ROS 2 fixes and cross-platform tests

This file is for the next developer or coding agent working on this branch. It says what was changed, how
it was built and tested, which problems came up on the way and how they were solved, and what is still open.

State as of 2026-12-18, commit `5ae52d9` on branch `claude/exciting-dijkstra-o54x3b`.

## 1. Current state

| Item | State |
| --- | --- |
| PR #1 `remove-retired-lidar-drivers` → `develop` | Merged (`882a2ea`). Removes the LD-LRS, LD-OEM, LD-MRS, NAV2xx, NAV3xx and MRS6124 drivers and ROS 1. |
| PR #2 `claude/exciting-dijkstra-o54x3b` → `remove-retired-lidar-drivers` | Open, all CI jobs green on `5ae52d9`. The PR description lists every change file by file. |
| `develop` vs. this branch | `develop` is the base branch plus the merge commit of PR #1. This branch merges into `develop` without conflicts. |

The CI results on `5ae52d9` (workflow `Driver regression`):

| Job | Result |
| --- | --- |
| `native`, Ubuntu 22.04 / 24.04 / 26.04 | 10 of 10 tests |
| `native`, Windows Server 2025 | 10 of 10 tests |
| `sanitizers` (ASan/UBSan, Ubuntu 24.04) | 10 of 10 tests, no sanitizer reports |
| `ros`, Humble / Jazzy / Lyrical (Linux containers) | 4 of 4 `ros2_regression.py` tests, `colcon test` 4 tests |
| `ros-windows`, Humble / Jazzy / Lyrical (RoboStack, MSVC) | 4 of 4 `ros2_regression.py` tests, `colcon test` 2 tests |

The separate workflow `Source SBOM and CVE review` (`dependency-review.yml`) is green too. It comes from the base branch.

## 2. What was changed

All paths are relative to the repository root. The PR #2 description has the same list with more detail.

### Driver: SOPAS over TCP

- `driver/src/sick_scan_common_tcp.cpp`, `include/sick_scan/sick_scan_common.h`:
  - CoLa-A and CoLa-B frames are limited to `MAX_SOPAS_FRAME_SIZE` (64 KiB).
  - After an invalid length, a missing ETX or a wrong checksum, the frame finder skips to the next start marker. Before, it cleared the whole buffer.
  - If no complete start marker follows, a partial marker is kept, so a marker split across two TCP reads is not lost.
  - `get_datagram` rejects empty datagrams and datagrams larger than the caller's buffer.
- `driver/src/sick_scan_common.cpp`:
  - `loopOnce` uses a heap receive buffer sized from `MAX_SOPAS_FRAME_SIZE`.
  - A point outside the allocated cloud is skipped instead of relying on `assert`.
- `include/sick_scan/template_queue.h`: the receive queue holds at most 1000 entries and drops the oldest.
- `driver/src/tcp/tcp.cpp`: `getaddrinfo` instead of `gethostbyname`.

### Driver: LMDscandata (TiM, LMS, MRS, LRS)

- `driver/src/sick_lmd_scandata_parser.cpp`:
  - Every declared 16-bit and 8-bit channel, the encoder block and the channel headers are checked to lie inside the telegram before decoding.
  - DIST and RSSI counts must match. Scale factors must be finite.
  - Values are decoded into a local buffer. The receive buffer is no longer byte-swapped in place.

### Driver: multiScan / picoScan parsers

- `driver/src/sick_scansegment_xd/msgpack11/msgpack11.cpp`: nesting depth limited to 64. Strings, binaries, arrays and maps longer than the remaining input are rejected.
- `driver/src/sick_scansegment_xd/msgpack_parser.cpp`:
  - `assert`s are replaced by runtime checks of element types, sizes and echo counts.
  - Invalid groups are skipped.
- `driver/src/sick_scansegment_xd/compact_parser.cpp`:
  - The module size must match the declared layout.
  - Angles, scale factors and IMU values must be finite and in range.
  - The layer map is limited to 16 entries and protected by a mutex.
  - Reads use `memcpy` instead of unaligned pointer casts. UBSan flagged the casts.
- `driver/src/sick_scansegment_xd/ros_msgpack_publisher.cpp`: the segment collector resets beyond 128 segments or 8 Mi points.

### Driver: UDP sender filter (behavior change)

- `include/sick_scansegment_xd/udp_sockets.h`, `udp_receiver.*`, `scansegment_threads.cpp`, `config.*`:
  - The scan and IMU receivers accept datagrams only from `hostname`.
  - The new parameter `udp_accept_any_sender` (default `False`) restores the old behavior, e.g. behind NAT.
  - If `hostname` is not a numeric IPv4 address, any sender is accepted and a warning is logged.
- Launch files with the new parameter: `sick_multiscan`, `sick_multiscan_rtabmap`, `sick_picoscan`, `sick_picoscan_120`, `sick_picoscan_single_echo`.
- Documented in `doc/migration.md`, `README.md` and `CHANGELOG.rst`.

### Driver: Windows and ROS 2

- `driver/src/sick_generic_caller.cpp`:
  - `SIGBREAK` (Ctrl+Break) stops the driver cleanly on Windows.
  - In ROS 2 mode, `main` releases the diagnostic updater and the node before `rclcpp::shutdown()`.
- `include/sick_scan/sick_generic_callback.h`: looking up listeners no longer inserts the node into the static registries. An empty listener list is erased.
- `driver/src/sick_scan_common.cpp`:
  - `releaseDiagnosticUpdater()` frees the shared static diagnostic updater.
  - `createDiagnosticUpdater()` creates it with a deleter that calls the destructor non-virtually (see 6.9).
  - `~SickScanCommon` removes its frequency diagnostic from the shared updater and deletes the adapter.
- `include/sick_scan/sick_scan_common.h`: the IMU parser is a member `scan_imu_` of each `SickScanCommon`. It used to be a function-local static.
- `driver/src/sick_generic_laser.cpp`: 1 s wait between failed initialization attempts.

### Build

- `CMakeLists.txt`:
  - The new target `scansegment_sample_test` (native builds only).
  - `;`, `"`, `\`, `` ` `` and `$` are removed from the git commit subject (`GITINFO`) before it becomes a compile definition.

### Tests and test data

- `test/data/sick_scansegmentapi/`: SICK AG's MIT-licensed ScanSegmentAPI sample segments, unchanged, with license and README. They are listed in `tools/source_sbom.py`.
- `test/src/sick_scansegment_xd/scansegment_sample_test.cpp`: parses the samples with `CompactDataParser` and `MsgPackParser` and checks SICK's documented values. A truncated compact segment must never be reported as complete.
- `test/python/scansegment_udp_check.py`: runs the driver through the native API with the multiScan SOPAS test server, sends UDP datagrams from a chosen source address and prints a JSON summary of what was received.
- `test/python/native_regression.py`: 10 tests, see section 3.6.
- `test/python/ros2_regression.py`: 4 ROS 2 tests, see section 3.6.
- `test/python/multiscan_pcap_player.py`, `multiscan_perftest_player.py`: send to 127.0.0.1 by default instead of broadcasting.

### CI (`.github/workflows/regression.yml`)

See section 4.

## 3. Building and testing

Run everything from the repository root unless noted otherwise.

### 3.1 Native Linux

```bash
cmake -S . -B build -DROS_VERSION=0 -DBUILD_DEBUG_TARGET=OFF
cmake --build build --parallel 4
sudo apt-get install -y python3-numpy
timeout -k 5 300 python3 test/python/native_regression.py build
```

`native_regression.py` takes the build folder as its first argument. It also looks in `<build>/Release` for
multi-config generators.

### 3.2 Native with ASan/UBSan

```bash
FLAGS="-g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined"
cmake -S . -B build-sanitizers -DROS_VERSION=0 -DBUILD_DEBUG_TARGET=OFF \
  -DCMAKE_C_FLAGS="$FLAGS" -DCMAKE_CXX_FLAGS="$FLAGS" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined" \
  -DCMAKE_SHARED_LINKER_FLAGS="-fsanitize=address,undefined"
cmake --build build-sanitizers --parallel 4
ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
LD_PRELOAD="$(gcc -print-file-name=libasan.so)" \
  timeout -k 5 300 python3 test/python/native_regression.py build-sanitizers
```

`LD_PRELOAD` is needed because the Python tests load the sanitized shared library into an unsanitized Python.

### 3.3 Native Windows

```bat
cmake -S . -B build -DROS_VERSION=0 -DBUILD_DEBUG_TARGET=OFF
cmake --build build --parallel 3 --config Release
python -m pip install numpy
python test\python\native_regression.py build
```

### 3.4 ROS 2 on Linux

With the official images (what CI does), inside `ros:<distro>-ros-base`:

```bash
mkdir -p ws/src && cd ws && git clone <this repo> src/sick_scan_xd
source /opt/ros/$ROS_DISTRO/setup.bash
apt-get update && rosdep update --rosdistro $ROS_DISTRO
rosdep install --from-paths src --ignore-src -y
colcon build --cmake-args -DROS_VERSION=2
source install/setup.bash
colcon test --return-code-on-test-failure && colcon test-result --verbose
apt-get install -y python3-numpy
timeout -k 5 600 python3 src/sick_scan_xd/test/python/ros2_regression.py
```

Without root or Docker, RoboStack works on Linux too. That is how the local checks for this branch were run:

```bash
micromamba create -y -n ros -c conda-forge -c robostack-jazzy python=3.12 ros-jazzy-ros-base \
  ros-jazzy-diagnostic-updater ros-jazzy-tf2-ros ros-jazzy-visualization-msgs ros-jazzy-nav-msgs \
  ros-jazzy-ament-cmake-gtest ros-jazzy-rosidl-default-generators colcon-common-extensions cmake ninja \
  compilers pkg-config numpy
micromamba activate ros
colcon build --cmake-args -DROS_VERSION=2 -DCMAKE_BUILD_TYPE=Release
# ASan build in a separate tree:
colcon build --build-base build-asan --install-base install-asan --cmake-args -DROS_VERSION=2 \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_FLAGS="-g -O1 -fno-omit-frame-pointer -fsanitize=address" \
  -DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address -DCMAKE_SHARED_LINKER_FLAGS=-fsanitize=address
source install-asan/setup.bash
ASAN_OPTIONS=detect_leaks=0 python3 src/sick_scan_xd/test/python/ros2_regression.py
```

`ros2_regression.py` finds the driver through `ament_index` (`get_package_prefix("sick_scan_xd")`). It
therefore tests whichever install tree was sourced last. An ASan report makes the driver exit with a non-zero
code, so the test's exit-code check catches it.

`BUILD_DEBUG_TARGET` defaults to `ON` and then forces `CMAKE_BUILD_TYPE=Debug`, whatever was passed. The
Linux builds above are therefore debug builds unless `-DBUILD_DEBUG_TARGET=OFF` is added.

### 3.5 ROS 2 on Windows (RoboStack + MSVC)

What the `ros-windows` job does, in a `cmd` shell:

```bat
micromamba create -n ros -c robostack-humble -c conda-forge --strict-channel-priority ^
  ros-humble-ros-base ros-humble-diagnostic-updater colcon-common-extensions cmake ninja numpy
micromamba activate ros
for /f "usebackq delims=" %i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%i\VC\Auxiliary\Build\vcvars64.bat"
colcon build --merge-install --cmake-args -G Ninja -DROS_VERSION=2 -DBUILD_DEBUG_TARGET=OFF ^
  -DCMAKE_BUILD_TYPE=RelWithDebInfo -DPython3_EXECUTABLE="%CONDA_PREFIX%\python.exe" ^
  -DPYTHON_EXECUTABLE="%CONDA_PREFIX%\python.exe" -DPython_EXECUTABLE="%CONDA_PREFIX%\python.exe"
call install\setup.bat
python -u -X faulthandler src\sick_scan_xd\test\python\ros2_regression.py
colcon test --merge-install --return-code-on-test-failure
```

Replace `humble` with `jazzy` or `lyrical` as needed. Why each flag is needed: sections 6.1 to 6.3.

### 3.6 Test inventory

`test/python/native_regression.py` (native builds, Linux and Windows):

| Test | What it checks |
| --- | --- |
| `NativeRegression.test_removed_scanners` | Retired scanner types exit with code 1 and "Unsupported scanner type". |
| `NativeRegression.test_interrupt` | LMS1xx replay (`test/docker/data.zip`) via `sopas_json_test_server.py`. Ctrl+C or Ctrl+Break gives exit code 0. |
| `NativeRegression.test_cloud_callback` | The native API delivers a point cloud from the LMS1xx replay. |
| `ScanSegmentRegression.test_sick_sample_parser` | Runs `scansegment_sample_test`. |
| `test_sick_sample_msgpack_udp`, `test_sick_sample_compact_udp` | SICK samples over UDP. Ranges are exactly 0.123 m and 0.456 m, 40 points. |
| `test_sick_sample_30deg_msgpack_udp` | The 30° sample, 1440 points. |
| `test_picoscan_compact_recording` | picoScan recording from `test/docker/data.zip`. |
| `test_multiscan_compact_recording_with_imu` | multiScan recording with IMU messages. |
| `test_udp_from_other_sender_dropped` | Datagrams from 127.0.0.2 are dropped by default and accepted with `udp_accept_any_sender:=True`. |

`test/python/ros2_regression.py` (ROS 2, Linux and Windows):

- Each test starts `sick_generic_caller` and subscribes through one shared rclpy node.
- At the end it stops the driver with Ctrl+C (Linux) or Ctrl+Break (Windows) and requires exit code 0.

| Test | What it checks |
| --- | --- |
| `test_lms1xx_replay` | `/cloud` and `/scan` are published. |
| `test_multiscan_sick_sample_msgpack`, `test_multiscan_sick_sample_compact` | `/cloud_unstructured_segments` has 40 points with ranges 0.123 m and 0.456 m. |
| `test_multiscan_recording_with_imu` | `/cloud_unstructured_fullframe` and `/sick_scansegment_xd/imu` have finite values. |

`colcon test` runs the package's own gtests, e.g. `sick_scan_start_test`.

Manual check of the SOPAS resynchronization (not in CI):

1. Run `test/python/split_cola_b_emulator.py` against `launch/sick_lms_5xx.launch`.
2. Expect all 141 scan telegrams to arrive although the start markers are split across TCP reads.

## 4. CI layout

All in `.github/workflows/regression.yml`:

- **Triggers:** `pull_request` (every target branch, so stacked PRs are tested too), `push` to `develop` and `workflow_dispatch`.
- **Concurrency:** `cancel-in-progress` per ref. Every push to the PR branch cancels the running workflow.
- **Pinning:** `actions/checkout` is pinned by commit (v7). `mamba-org/setup-micromamba` is pinned by commit (v3.2.1).

| Job | Runs on | What it does |
| --- | --- | --- |
| `native` | ubuntu-22.04/24.04/26.04, windows-2025 | Native build with `BUILD_DEBUG_TARGET=OFF`, install, `native_regression.py`. |
| `sanitizers` | ubuntu-24.04 | Native build with ASan/UBSan, `native_regression.py` with `halt_on_error`. |
| `ros` | `ros:<distro>-ros-base` container | rosdep, colcon build/test, `ros2_regression.py` (humble, jazzy, lyrical). |
| `ros-windows` | windows-2025 | RoboStack env via micromamba, MSVC + Ninja build, `ros2_regression.py`, `colcon test` (humble, jazzy, lyrical). |

The `ros-windows` job:

- **Shell:** `cmd /C call {0}`.
- **Exit codes:** every command is followed by `if %errorlevel% neq 0 exit /b 1` (see 6.4).
- **Crash stacks:** the step `Print crash stacks` runs only on failure.
  1. It enables Windows Error Reporting local dumps.
  2. It resets the inherited error mode (see 6.6) and reruns the ROS 2 tests.
  3. It prints the faulting stack of each dump with `cdb -z <dump> -c ".ecxr; kn 40; q"`.
  4. It always ends with `exit /b 0`, so the job stays red only because of the real test step.

## 5. How this state was reached (chronology)

The commits on the branch, oldest first. They are listed with `git log --oneline origin/remove-retired-lidar-drivers..HEAD`.

1. **Input validation in the drivers**
   - `886e31a` bounds SOPAS frame sizes and the receive queue.
   - `6992552` validates the LMDscandata channel layout before decoding.
   - `6a2c1cb` checks scan segment sizes in the msgpack and compact parsers.
2. **UDP sender filter**
   - `7315787`: multiScan/picoScan accept UDP data only from the lidar by default. Adds the `udp_accept_any_sender` parameter, the launch files and the docs.
3. **Sanitizer findings and CI**
   - `1c63725` fixes startup issues found with ASan/UBSan.
   - `f95cd47` adds the `sanitizers` job and pins `actions/checkout`.
4. **Merge with the base branch** (`09341fe`)
   - The base had fixed the worker-thread exit code, the native API lifetimes and the launch parser casts in its own way (`ad81590`). This branch took the base's versions there.
   - It kept its own, stricter LMDscandata layout validation.
5. **Smaller fixes**
   - `d90cdb8` keeps a partial CoLa start marker when resynchronizing.
   - `6569052` removes the unaligned reads in the compact parser (UBSan).
6. **Tests with SICK data**
   - `60aba6d` adds the ScanSegmentAPI samples and `scansegment_sample_test`.
   - `c1da9b4` replays UDP data through the driver: `scansegment_udp_check.py` and the new `native_regression.py` tests.
7. **Native tests on Windows**
   - `fcc5523` runs `native_regression.py` on `windows-2025`. It needed Ctrl+Break support in the driver and the Release folder lookup in the test.
   - `cb54524` fixes the MSVC build of the sample test.
8. **ROS 2 crash fixes**
   - `8fa750e`: the static callback registries and the static diagnostic updater kept the node alive past `rclcpp::shutdown()`, which aborted on Linux. The commit also fixes a use-after-free of `expectedFrequency_` in the diagnostic updater after a reconnect, and adds the 1 s retry delay.
9. **ROS 2 tests**
   - `2cb4678` adds `ros2_regression.py` and the `ros-windows` job.
10. **Getting the Windows ROS 2 job to build** (`82877da`, `77b966d`, `a79b7b2`)
    - Release mode (`BUILD_DEBUG_TARGET=OFF`).
    - The RoboStack Python for FindPython (sections 6.1, 6.2).
11. **Getting the Windows ROS 2 tests to report correctly** (`500adec`, `de4a184`)
    - Negative exit codes were not caught (section 6.4).
    - The test runner killed itself with Ctrl+Break (section 6.5).
    - rclpy crashed when a node was created per test (section 6.7).
12. **Node lifetime** (`bd465d3`)
    - The static IMU parser held the node and a pointer to the first `SickScanCommon`. It is now a member.
    - `main` destroys the node before `rclcpp::shutdown()`.
    - The `GITINFO` sanitizing (section 6.10).
13. **Finding the Humble-on-Windows crash** (`f9fb13a`, `2395b5f`)
    - Crash dumps and `cdb` stacks from CI (sections 6.6, 7.3).
14. **Fixing it** (`5ae52d9`)
    - The diagnostic updater is destroyed without a virtual call (section 6.9).

## 6. Pitfalls and lessons learned

### 6.1 `BUILD_DEBUG_TARGET` forces Debug

`option(BUILD_DEBUG_TARGET ... ON)` in `CMakeLists.txt` sets `CMAKE_BUILD_TYPE Debug` whatever was passed. On
Windows with ROS 2, a Debug build links against `python3X_d.lib`, which RoboStack does not ship. Always pass
`-DBUILD_DEBUG_TARGET=OFF` for release or CI builds. Changing the default is a separate decision for the
maintainers, because it changes how every user builds.

### 6.2 FindPython on Windows picks the wrong Python

FindPython looks in the registry first. On the runner it found the preinstalled Python instead of the conda
one. Set all three: `Python3_EXECUTABLE`, `PYTHON_EXECUTABLE` and `Python_EXECUTABLE`. Different ROS 2 CMake
modules read different ones.

### 6.3 MSVC environment in GitHub Actions

- Use `vswhere` + `vcvars64.bat` in a `cmd` shell (`shell: cmd /C call {0}`) and build with Ninja.
- The `windows-2025` image used here ships Visual Studio 18 2026 (MSVC 19.52).

### 6.4 Crash exit codes on Windows are negative

- An access violation exits with `0xC0000005`, which is negative as a signed int. `if errorlevel 1` does not catch it. Use `if %errorlevel% neq 0`.
- In Python, `Popen.returncode` reads `3221225477` for this code.
- This hid a crash once: the Lyrical job was green although its test runner had died.

### 6.5 Ctrl+Break and process groups

- `GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, pid)` reaches the whole process group.
- The driver is started with `CREATE_NEW_PROCESS_GROUP`.
- The test runner itself sets `signal.signal(signal.SIGBREAK, signal.SIG_IGN)`. Without that, a stray event killed it.
- The driver handles `SIGBREAK` like `SIGINT`.

### 6.6 Windows crash dumps from CI

- **Why no dumps by default:** the runner starts processes with an error mode that includes `SEM_NOGPFAULTERRORBOX` (`GetErrorMode()` returned 32771). Child processes inherit it, and it disables Windows Error Reporting, so `LocalDumps` alone produces nothing.
- **Fix:** call `ctypes.windll.kernel32.SetErrorMode(0)` in the test runner before starting the driver, with `LocalDumps` configured. The `Print crash stacks` step does exactly this.
- **Don't attach cdb to the running driver:** it swallowed the Ctrl+Break event, the driver never stopped, and every test timed out.

### 6.7 rclpy on Windows: one node per process

Creating and destroying an rclpy node per test crashed the test process on Jazzy/Windows, intermittently, in
`type_description_service`. `ros2_regression.py` therefore uses one `Session` node with one executor thread
for all tests. Subscriptions are created and destroyed under the session lock.

### 6.8 ROS 2 node lifetime and statics

A `rclcpp::Node` that is destroyed after `rclcpp::shutdown()`, by static destructors at exit, aborts on Linux
(`std::system_error` / rmw destroy errors).

Objects that held the node:

- **Static callback registries** in `driver/src/sick_generic_callback.cpp`. `operator[]` on lookup inserted the node.
- **The static diagnostic updater** in `driver/src/sick_scan_common.cpp`.
- **A function-local `static SickScanImu`** in `SickScanCommon::loopOnce`. It also held a pointer to the first `SickScanCommon` instance, which dangles after a reconnect.

When adding code, never keep a `rosNodePtr` or a pointer to `SickScanCommon` in a static. The radar singleton
(`SickScanRadarSingleton`) still holds the node, but it is a heap object that is never deleted, so it does
not destroy the node at exit.

### 6.9 RoboStack Humble on Windows: diagnostic_updater vftable

- **How the RoboStack Humble build is put together:**
  - `diagnostic_updater.dll` is built with `CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS`, and its headers have no `dllimport`.
  - The header still constructs `Updater` inline in the client.
- **What goes wrong:**
  - The client's reference to `Updater`'s vftable resolves to an import stub (`jmp [__imp_...]`) instead of the table.
  - Any virtual call on the updater then jumps into garbage.
  - The driver's only virtual call is the destructor, so it crashed at shutdown with `0xC0000005`.
  - This happened on every Humble test, and was already the case before this branch, at process exit.
- **Why Jazzy and Lyrical are not affected:** the constructor lives in the DLL there.
- **Fix:** `createDiagnosticUpdater()` creates the updater with a deleter that calls `updater->diagnostic_updater::Updater::~Updater()` (qualified, non-virtual) and then `::operator delete`. The dynamic type is always exactly `Updater`.
- **Rules:**
  - Do not call virtual functions of diagnostic_updater classes on MSVC. `add()` calls the virtual `addedTaskCallback`.
  - The upstream `#ifndef _MSC_VER` around `DiagnosedPublishAdapter` in `sick_scan_common.cpp` should stay.
- **How it was found:** `ln @rax` in cdb named the faulting address as `Updater::vftable`, and its bytes were `ff 25 ...`.

### 6.10 Git commit subject in a compile definition

`CMakeLists.txt` puts `git log -1 --pretty=%s` into `-DGITINFO=...`. A `;` in the subject split the compiler
command line, so the build failed for anyone building from a checkout of that commit. CI did not notice,
because it builds the PR merge commit, which has a different subject. The subject is sanitized now.

### 6.11 UDP sender filter and test players

- Broadcast datagrams carry the host's interface address as their source, not 127.0.0.1. The filter drops them.
- The test players therefore send to 127.0.0.1 by default.
- A remote player needs `udp_accept_any_sender:=True` on the driver.

### 6.12 Known test gaps

- `test_interrupt` fails for the lrs4xxx and tim7xx replays on the unmodified base as well. It is not run for them in CI.
- `doc/migration.md` runs only `test_cloud_callback` for those models.

### 6.13 rcl race on reconnect (not fixed)

- When the driver reconnects, its worker thread creates and destroys publishers and services while the executor spins on the main thread.
- ASan once reported a heap-use-after-free in `rcl_node_type_cache_register_type` during a tight retry loop on Jazzy.
- The 1 s retry delay makes this unlikely. A real fix needs entity creation moved to the executor thread, or a pause of the executor during re-initialization.

## 7. Debugging recipes

### 7.1 Which static object still holds the ROS 2 node at exit (Linux, gdb)

1. Start the LMS1xx replay server:

   ```bash
   python test/python/sopas_json_test_server.py --tcp_port=22114 --json_file=lms1xx_test01_tcp_data.json --repeat=0
   ```

   The JSON file is in `test/docker/data.zip`.
2. Run the driver under gdb:

   ```bash
   gdb --args <prefix>/lib/sick_scan_xd/sick_generic_caller <prefix>/share/sick_scan_xd/launch/sick_lms_1xx.launch \
     hostname:=127.0.0.1 port:=22114 sw_pll_only_publish:=False
   ```

3. Configure gdb with `handle SIGINT nostop noprint pass` and `break rclcpp::Node::~Node`.
4. Stop the driver with `kill -INT <pid>`, then run `bt`.
   - If the destructor runs from `__run_exit_handlers`, a static still holds the node.
   - To find which one, take the `_Sp_counted_base*` from frame 2 and search `.bss` and `.data` for that pointer. Use `find /g start, end, value` for each section from `info files`, then `info symbol` on each hit. That is how the static `scanImu` was found.
   - Expected now: `~Node` runs from `main` (`node.reset()`) before `rclcpp::shutdown`.

### 7.2 ASan with ROS 2

- Build a separate install tree with `-fsanitize=address` (section 3.4) and source it.
- Run `ros2_regression.py`.
- Use `detect_leaks=0`, because rclcpp has known leaks at exit.

### 7.3 Crash stacks on Windows CI

- Read the `Print crash stacks` step of a failed `ros-windows` job.
- For deeper analysis, extend the cdb command. These were useful:
  - `ln @rax`: the symbol at the faulting address
  - `dps @rbx-0x80 L60`: memory around the object, with symbols
  - `dt -r1 <type> @rcx`: decode the object
  - `lmf`: loaded modules with their paths
- Symbols for the driver come from the build folder. RelWithDebInfo writes PDBs.

## 8. Open items and next steps

In priority order:

1. **Change the base of PR #2 to `develop`.** PR #1 is merged, and the branch merges cleanly into `develop`. Then merge PR #2 after review.
2. **Hardware tests before a release.** All tests use recordings, SICK sample data and SOPAS test servers.
   - Run at least one TiM/LMS (LMDscandata path) and one multiScan or picoScan (UDP path, sender filter) on real hardware.
   - On Linux; ideally also on Windows.
   - Check a scanner reconnect: unplug and replug the network cable.
3. **Release notes and version.**
   - The UDP sender filter changes behavior for setups behind NAT or relays (`udp_accept_any_sender`).
   - PR #1 removes drivers and ROS 1.
   - Both together call for a major version bump and a migration note. `doc/migration.md` already has the content.
4. **`BUILD_DEBUG_TARGET` default:** consider changing the default to `OFF`, or document it clearly for Windows users (section 6.1).
5. **Reconnect design in ROS 2:** see section 6.13.
6. **lrs4xxx/tim7xx `test_interrupt`:** investigate the shutdown of those replays (section 6.12). This is an existing issue, not caused by this branch.

## 9. Working conventions on this branch

- **Commit messages and PR texts:** describe changes functionally (what changed and why). No AI model names or identifiers.
- **Tests:** never skip, disable or weaken a test to get CI green. Fix the cause or document it as a known gap (section 6.12).
- **CI after a push:** a push cancels the running workflow (`cancel-in-progress`). Check the run of the latest commit.
- **Windows ROS 2 jobs:** they take about 15 to 20 minutes, mostly for the RoboStack environment and the MSVC build.
- **Test inputs:** verify with valid data only, i.e. recordings, SICK samples and the existing test servers.
