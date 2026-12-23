# Handover: input validation, security review, individual CI checks and repository linting

This file serves two purposes: it describes the pull request for reviewers (sections 1 and 2), and it lets the
next developer or coding agent rebuild the same result from scratch (sections 3 to 6). Section 7 holds the
pitfalls, section 8 debugging recipes and section 9 what is still open.

State as of 2026-12-23 on branch `claude/dreamy-curie-cmzoc2` (PR #3 into `develop`).

## 1. Summary

### 1.1 Pull requests

| Pull request | State |
| --- | --- |
| PR #1 `remove-retired-lidar-drivers` | Merged. Removes the LD-LRS, LD-OEM, LD-MRS, NAV2xx, NAV3xx and MRS6124 drivers and ROS 1. |
| PR #2 `claude/exciting-dijkstra-o54x3b` | Merged. Frame limits, UDP sender filter, ROS 2 shutdown fixes, Windows tests (section 2.2). |
| PR #3 `claude/dreamy-curie-cmzoc2` | This work (section 2.1). The checks on the pull request show the current CI result. |

### 1.2 What PR #3 contains

| Requirement | Solution |
| --- | --- |
| See in the pull request which part is red | One job per check. Build and tests are separate jobs, tests are split by test class (section 4). |
| Markdown follows the common rules | `markdownlint-cli2` with all default rules except those listed in `.markdownlint-cli2.yaml`. |
| Spelling in all files | `codespell` over the whole repository, configured in `.codespellrc`. |
| Internal links are valid | `tools/check_links.py` checks links to files, images and headings. |
| Comments are correct and current | All comments reviewed. Wrong, outdated, commented-out and obvious ones removed, German ones translated. |
| Security review | Input checks in all parsers, unused network code removed, test with malformed telegrams, static analysis, hardening flags. |

### 1.3 Behavior changes in PR #3

- An invalid IP address or port in the configuration is rejected with an error. Before, it was used as far as it could be read.
- A scan or measurement frequency of 0 gives a `scan_time` or `time_increment` of 0 instead of infinity.
- Password hashes appear as `<hidden>` in the log.
- The z components of radar velocities in the C/C++ and Python API are correct. Before, they repeated the y component.
- Partial point clouds of multi-layer lidars contain the right columns.
- When the monitoring ends an unresponsive driver, it ends its own process directly and no longer runs a shell command.
- The test servers `sopas_json_test_server.py`, `multiscan_sopas_test_server.py` and `test/emulator/test_server.py` listen on 127.0.0.1. Pass `--host 0.0.0.0` to reach them from another computer.
- Folders created for msgpack exports are no longer writable for all users.
- Linux builds use `-fstack-protector-strong`, `-Werror=format-security` and read-only relocations.

No parameter, topic, service or exported API function was removed or renamed.

## 2. What was changed

All paths are relative to the repository root.

### 2.1 PR #3, by commit

#### `d915586` Review comments

Comments and commented-out code in 84 files. No functional change.

#### `0f16e8c` Fix spelling, add `.codespellrc`

Includes identifiers and log messages, as long as they are not part of an interface. Third-party sources and recorded data are excluded.

#### `af28644` Format Markdown, add `.markdownlint-cli2.yaml`

#### `0e82373` Split the CI

- New workflows `lint.yml` and `codeql.yml`, new reusable workflows `native.yml`, `ros-linux.yml` and `ros-windows.yml`, new action `.github/actions/robostack`.
- `regression.yml` only holds the matrix of systems and ROS distributions.
- `tools/check_links.py` with `test/python/test_check_links.py`.

#### `6ebbb17` Validate telegram content

- `binScanf.cpp`: every conversion is limited to the remaining input.
- `sick_generic_field_mon.cpp`: field number and size of each field configuration are checked.
- `sick_generic_imu.cpp`, `sick_generic_parser.cpp`, `sick_generic_radar.cpp`: work on a zero-terminated copy and check the number of fields before access.
- `sick_scan_common.cpp`: lengths in replies are limited to the reply, IP addresses are parsed by `parseIpAddress`, search for STX/ETX stays inside the received data.
- `sick_generic_radar.*`: unused file simulation removed.

#### `8f2d304` Harden input handling

- Removed without replacement, because nothing used them: `SopasBase.cpp/.hpp`, most of `sick_scan_common_nw.*`, the testbed in `dataDumper.*`, `makeAngleValid`.
- `msgpack_parser.cpp`, `sick_scan_parse_util.cpp`, `sick_generic_imu.cpp`: angles are normalized with `std::remainder` or `fmod`. Groups with angles outside of +/- 4 pi are skipped.
- `sick_scan_common.h`, `sick_scan_common_tcp.h`: all plain members have an initial value.
- `sick_scan_services.cpp`: hex values must have the expected length, result index bounds fixed.
- `udp_sockets.h`: requests a receive buffer of 1 MiB and logs the actual size if the system grants less.
- `sick_generic_monitoring.cpp`, `api_impl.cpp`, `launchparser.cpp`, `tcp.cpp`, `Time.cpp`, `tinyxml.h`: see section 1.3 and the diff.

#### `9032df8` Test with malformed telegrams

- `test/src/parser_robustness_test.cpp` and the class `ParserRobustness` in `native_regression.py` (section 3.6).
- `CMakeLists.txt`: hardening flags. GCC-only flags are now set for GCC only, so clang builds work too.

#### `3566a0a` Static analysis and ARM64

- `.clang-tidy` with checks for defects only, no style rules. New lint job `Static analysis`.
- `ubuntu-24.04-arm` in the native matrix.

### 2.2 PR #2 (merged)

#### Driver: SOPAS over TCP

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

#### Driver: LMDscandata (TiM, LMS, MRS, LRS)

- `driver/src/sick_lmd_scandata_parser.cpp`:
  - Every declared 16-bit and 8-bit channel, the encoder block and the channel headers are checked to lie inside the telegram before decoding.
  - DIST and RSSI counts must match. Scale factors must be finite.
  - Values are decoded into a local buffer. The receive buffer is no longer byte-swapped in place.

#### Driver: multiScan / picoScan parsers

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

#### Driver: UDP sender filter (behavior change)

- `include/sick_scansegment_xd/udp_sockets.h`, `udp_receiver.*`, `scansegment_threads.cpp`, `config.*`:
  - The scan and IMU receivers accept datagrams only from `hostname`.
  - The new parameter `udp_accept_any_sender` (default `False`) restores the old behavior, e.g. behind NAT.
  - If `hostname` is not a numeric IPv4 address, any sender is accepted and a warning is logged.
- Launch files with the new parameter: `sick_multiscan`, `sick_multiscan_rtabmap`, `sick_picoscan`, `sick_picoscan_120`, `sick_picoscan_single_echo`.
- Documented in `doc/migration.md`, `README.md` and `CHANGELOG.rst`.

#### Driver: Windows and ROS 2

- `driver/src/sick_generic_caller.cpp`:
  - `SIGBREAK` (Ctrl+Break) stops the driver cleanly on Windows.
  - In ROS 2 mode, `main` releases the diagnostic updater and the node before `rclcpp::shutdown()`.
- `include/sick_scan/sick_generic_callback.h`: looking up listeners no longer inserts the node into the static registries. An empty listener list is erased.
- `driver/src/sick_scan_common.cpp`:
  - `releaseDiagnosticUpdater()` frees the shared static diagnostic updater.
  - `createDiagnosticUpdater()` creates it with a deleter that calls the destructor non-virtually (see 7.9).
  - `~SickScanCommon` removes its frequency diagnostic from the shared updater and deletes the adapter.
- `include/sick_scan/sick_scan_common.h`: the IMU parser is a member `scan_imu_` of each `SickScanCommon`. It used to be a function-local static.
- `driver/src/sick_generic_laser.cpp`: 1 s wait between failed initialization attempts.

#### Build

- `CMakeLists.txt`:
  - The new target `scansegment_sample_test` (native builds only).
  - `;`, `"`, `\`, `` ` `` and `$` are removed from the git commit subject (`GITINFO`) before it becomes a compile definition.

#### Tests and test data

- `test/data/sick_scansegmentapi/`: SICK AG's MIT-licensed ScanSegmentAPI sample segments, unchanged, with license and README. They are listed in `tools/source_sbom.py`.
- `test/src/sick_scansegment_xd/scansegment_sample_test.cpp`: parses the samples with `CompactDataParser` and `MsgPackParser` and checks SICK's documented values. A truncated compact segment must never be reported as complete.
- `test/python/scansegment_udp_check.py`: runs the driver through the native API with the multiScan SOPAS test server, sends UDP datagrams from a chosen source address and prints a JSON summary of what was received.
- `test/python/native_regression.py`: see section 3.6.
- `test/python/ros2_regression.py`: 4 ROS 2 tests, see section 3.6.
- `test/python/multiscan_pcap_player.py`, `multiscan_perftest_player.py`: send to 127.0.0.1 by default instead of broadcasting.

## 3. Building and testing

Run everything from the repository root unless noted otherwise.

### 3.1 Native Linux

```bash
cmake -S . -B build -DROS_VERSION=0 -DBUILD_DEBUG_TARGET=OFF
cmake --build build --parallel 4
sudo apt-get install -y python3-numpy
timeout -k 5 300 python3 test/python/native_regression.py build
```

`native_regression.py` takes the build folder as its first argument and optionally a test class or test, e.g.
`ParserRobustness`. The classes can run in parallel. The script also looks in `<build>/Release` for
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

Replace `humble` with `jazzy` or `lyrical` as needed. Why each flag is needed: sections 7.1 to 7.3.

### 3.6 Test inventory

`test/python/native_regression.py` (native builds, Linux and Windows):

| Test | What it checks |
| --- | --- |
| `ParserRobustness.test_modified_telegrams` | Runs `parser_robustness_test`: shortened and randomly modified recordings through every parser. |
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

The robustness test can run longer or with another seed. `telegrams.bin` is the file that
`write_recorded_telegrams()` in `native_regression.py` writes:

```bash
build-sanitizers/parser_robustness_test telegrams.bin test/data/sick_scansegmentapi <seed> <modifications per telegram>
```

It only checks that the parsers neither crash nor hang, not their results. It finds most defects in the
sanitizer build. It does not cover the ROS publishers and the SOPAS command exchange.

### 3.7 Lint checks

These are the commands of `lint.yml` and `dependency-review.yml`:

```bash
npx markdownlint-cli2@0.25.0
pipx run codespell==2.4.1
python3 tools/check_links.py && python3 test/python/test_check_links.py
git ls-files -z '*.yml' '*.yaml' | xargs -0 pipx run yamllint==1.38.0 --strict
actionlint   # 1.7.12, also runs shellcheck on the scripts in the workflows
python3 tools/source_sbom.py > sick_scan_xd.cdx.json
```

Static analysis takes about two minutes on four cores:

```bash
cmake -S . -B build-clang -DROS_VERSION=0 -DBUILD_DEBUG_TARGET=OFF \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
git ls-files -z 'driver/src/*.cpp' ':!driver/src/tinyxml' ':!*msgpack11*' ':!*lifecycle_node*' \
  | xargs -0 -P 4 -n 1 clang-tidy -p build-clang --quiet
```

## 4. CI layout

| Workflow | Checks in the pull request |
| --- | --- |
| `lint.yml` | `Markdown`, `Internal links`, `Spelling`, `Workflow and YAML files`, `Static analysis`, `Launch files and Python syntax` |
| `regression.yml` | `Native <system> / Build` and `/ Test <class>` for Ubuntu 22.04, 24.04, 26.04, 24.04 ARM64 and Windows 2025 |
| `regression.yml` | `Sanitizers / Build` and `/ Test <class>` (ASan and UBSan, stops at the first report) |
| `regression.yml` | `ROS 2 <distro> Linux` and `ROS 2 <distro> Windows`, each `/ Build` and `/ Test node`, for Humble, Jazzy and Lyrical |
| `codeql.yml` | `Analyze C and C++`, `Analyze Python`, `Analyze workflows` with the `security-extended` queries |
| `dependency-review.yml` | `SBOM and published advisories` |

- **Triggers:** `pull_request` for every target branch, `push` to `develop` and `workflow_dispatch`. CodeQL and the dependency review also run weekly.
- **Structure:** `regression.yml` calls `native.yml`, `ros-linux.yml` and `ros-windows.yml`. Each builds once, uploads the result as an artifact and starts one job per test group.
- **A new native test class** needs an entry in the matrix of `native.yml`. A class without an entry does not run in CI.
- **Concurrency:** a push cancels the running workflows of the same branch.
- **Permissions:** read only. Only CodeQL may write security events.
- **Pinning:** actions by commit, tools by version, downloaded archives by checksum.
- **Not covered:** thread sanitizer, leak detection and a sanitizer build with ROS 2.

`ros-windows.yml`:

- **Shell:** `cmd /C call {0}`.
- **Exit codes:** every command is followed by `if %errorlevel% neq 0 exit /b 1` (see 7.4).
- **Crash stacks:** the step `Print crash stacks` runs only on failure.
  1. It enables Windows Error Reporting local dumps.
  2. It resets the inherited error mode (see 7.6) and reruns the ROS 2 tests.
  3. It prints the faulting stack of each dump with `cdb -z <dump> -c ".ecxr; kn 40; q"`.
  4. It always ends with `exit /b 0`, so the job stays red only because of the real test step.

## 5. Rebuilding PR #3 from scratch

Start from the merge commit of PR #2 (`336f705`). The order matters: comments first, because spelling and
Markdown fixes would otherwise touch text that is removed later. After each step, run the native tests
(section 3.1) and commit.

1. **Comments.** Go through all tracked files except third-party code.
   - Check each comment against the code. Remove commented-out code, wrong or outdated statements, and versions or dates that will be outdated soon.
   - Keep comments that explain a protocol, a unit or a workaround. Compare the code without comments before and after.
2. **Spelling.** Add `.codespellrc`, run `codespell`, and fix by hand. Do not rename topics, parameters, message fields, SOPAS commands or exported functions.
3. **Markdown.** Add `.markdownlint-cli2.yaml` with the exceptions documented there. Run `markdownlint-cli2 --fix`, then fix the rest by hand, mostly code block languages and heading levels.
4. **Links.** Write `tools/check_links.py`: only files tracked by git count, names are case-sensitive, and heading anchors follow GitHub's rules. Test the checker itself with broken links.
5. **CI.** Create the workflows from section 4. Transfer the binaries as a tar archive, because the artifact upload drops the executable flag.
6. **Input validation.** For each function that receives data from the network, follow each length, count and index from the telegram to its use.
   - Check it against the number of bytes received, in 64 bit or by subtraction, so the check cannot overflow.
   - Reject the telegram with a warning and continue with the next one. Never use `assert` for received data.
   - Text functions (`strtok`, `sscanf`, `strchr`) need a zero-terminated copy.
   - Floating-point values need a check for finite values before loops or integer conversions.
7. **Remaining review.** Look at the configuration (launch files, ports, addresses), logs, processes, temporary files, file permissions and test servers. Remove unused network code instead of repairing it.
8. **Robustness test.** Write `parser_robustness_test.cpp`. As a cross-check, build it against the sources before step 6 with sanitizers. It must fail there.
9. **Static analysis and hardening.** Add `.clang-tidy`, the lint job and the compiler flags.
10. **Verify.** Run all tests in the normal and the sanitizer build, all lint checks, then push and check every job.

Steps 8 and 9 and the larger UDP buffer followed a comparison with Ouster's public `ouster-ros` and `ouster-sdk`:

| Practice at Ouster | Decision |
| --- | --- |
| Large UDP receive buffer with a message if the system limits it | Adopted |
| `clang-tidy` with `bugprone` checks | Adopted, limited to checks that find defects |
| ARM64 builds | Adopted for the native driver |
| Job timeouts, concurrency, read-only permissions | Already present. Actions are pinned by commit here, by tag there. |
| Tests with several ROS middlewares | Not adopted. The driver has no middleware-specific code. |
| Supported versions and response times in the security policy | Not adopted. This is a decision of the maintainers. |

### 5.1 History of PR #2

The commits of PR #2, oldest first:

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
    - The RoboStack Python for FindPython (sections 7.1, 7.2).
11. **Getting the Windows ROS 2 tests to report correctly** (`500adec`, `de4a184`)
    - Negative exit codes were not caught (section 7.4).
    - The test runner killed itself with Ctrl+Break (section 7.5).
    - rclpy crashed when a node was created per test (section 7.7).
12. **Node lifetime** (`bd465d3`)
    - The static IMU parser held the node and a pointer to the first `SickScanCommon`. It is now a member.
    - `main` destroys the node before `rclcpp::shutdown()`.
    - The `GITINFO` sanitizing (section 7.10).
13. **Finding the Humble-on-Windows crash** (`f9fb13a`, `2395b5f`)
    - Crash dumps and `cdb` stacks from CI (sections 7.6, 8.3).
14. **Fixing it** (`5ae52d9`)
    - The diagnostic updater is destroyed without a virtual call (section 7.9).

## 6. Files to know

| File | Purpose |
| --- | --- |
| `.markdownlint-cli2.yaml`, `.codespellrc`, `.yamllint`, `.clang-tidy` | Lint configuration with the reason for each exception |
| `tools/check_links.py` | Internal link check |
| `tools/source_sbom.py`, `tools/check_sbom.py` | Inventory of bundled sources and review of published advisories |
| `test/python/native_regression.py`, `ros2_regression.py` | Test entry points |
| `test/src/parser_robustness_test.cpp` | Malformed telegrams |
| `.github/SECURITY.md` | How to report vulnerabilities |

## 7. Pitfalls and lessons learned

### 7.1 `BUILD_DEBUG_TARGET` forces Debug

`option(BUILD_DEBUG_TARGET ... ON)` in `CMakeLists.txt` sets `CMAKE_BUILD_TYPE Debug` whatever was passed. On
Windows with ROS 2, a Debug build links against `python3X_d.lib`, which RoboStack does not ship. Always pass
`-DBUILD_DEBUG_TARGET=OFF` for release or CI builds. Changing the default is a separate decision for the
maintainers, because it changes how every user builds.

### 7.2 FindPython on Windows picks the wrong Python

FindPython looks in the registry first. On the runner it found the preinstalled Python instead of the conda
one. Set all three: `Python3_EXECUTABLE`, `PYTHON_EXECUTABLE` and `Python_EXECUTABLE`. Different ROS 2 CMake
modules read different ones.

### 7.3 MSVC environment in GitHub Actions

- Use `vswhere` + `vcvars64.bat` in a `cmd` shell (`shell: cmd /C call {0}`) and build with Ninja.
- The `windows-2025` image used here ships Visual Studio 18 2026 (MSVC 19.52).

### 7.4 Crash exit codes on Windows are negative

- An access violation exits with `0xC0000005`, which is negative as a signed int. `if errorlevel 1` does not catch it. Use `if %errorlevel% neq 0`.
- In Python, `Popen.returncode` reads `3221225477` for this code.
- This hid a crash once: the Lyrical job was green although its test runner had died.

### 7.5 Ctrl+Break and process groups

- `GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, pid)` reaches the whole process group.
- The driver is started with `CREATE_NEW_PROCESS_GROUP`.
- The test runner itself sets `signal.signal(signal.SIGBREAK, signal.SIG_IGN)`. Without that, a stray event killed it.
- The driver handles `SIGBREAK` like `SIGINT`.

### 7.6 Windows crash dumps from CI

- **Why no dumps by default:** the runner starts processes with an error mode that includes `SEM_NOGPFAULTERRORBOX` (`GetErrorMode()` returned 32771). Child processes inherit it, and it disables Windows Error Reporting, so `LocalDumps` alone produces nothing.
- **Fix:** call `ctypes.windll.kernel32.SetErrorMode(0)` in the test runner before starting the driver, with `LocalDumps` configured. The `Print crash stacks` step does exactly this.
- **Don't attach cdb to the running driver:** it swallowed the Ctrl+Break event, the driver never stopped, and every test timed out.

### 7.7 rclpy on Windows: one node per process

Creating and destroying an rclpy node per test crashed the test process on Jazzy/Windows, intermittently, in
`type_description_service`. `ros2_regression.py` therefore uses one `Session` node with one executor thread
for all tests. Subscriptions are created and destroyed under the session lock.

### 7.8 ROS 2 node lifetime and statics

A `rclcpp::Node` that is destroyed after `rclcpp::shutdown()`, by static destructors at exit, aborts on Linux
(`std::system_error` / rmw destroy errors).

Objects that held the node:

- **Static callback registries** in `driver/src/sick_generic_callback.cpp`. `operator[]` on lookup inserted the node.
- **The static diagnostic updater** in `driver/src/sick_scan_common.cpp`.
- **A function-local `static SickScanImu`** in `SickScanCommon::loopOnce`. It also held a pointer to the first `SickScanCommon` instance, which dangles after a reconnect.

When adding code, never keep a `rosNodePtr` or a pointer to `SickScanCommon` in a static. The radar singleton
(`SickScanRadarSingleton`) still holds the node, but it is a heap object that is never deleted, so it does
not destroy the node at exit.

### 7.9 RoboStack Humble on Windows: diagnostic_updater vftable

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

### 7.10 Git commit subject in a compile definition

`CMakeLists.txt` puts `git log -1 --pretty=%s` into `-DGITINFO=...`. A `;` in the subject split the compiler
command line, so the build failed for anyone building from a checkout of that commit. CI did not notice,
because it builds the PR merge commit, which has a different subject. The subject is sanitized now.

### 7.11 UDP sender filter and test players

- Broadcast datagrams carry the host's interface address as their source, not 127.0.0.1. The filter drops them.
- The test players therefore send to 127.0.0.1 by default.
- A remote player needs `udp_accept_any_sender:=True` on the driver.

### 7.12 Known test gaps

- `test_interrupt` fails for the lrs4xxx and tim7xx replays on the unmodified base as well. It is not run for them in CI.
- `doc/migration.md` runs only `test_cloud_callback` for those models.

### 7.13 rcl race on reconnect (not fixed)

- When the driver reconnects, its worker thread creates and destroys publishers and services while the executor spins on the main thread.
- ASan once reported a heap-use-after-free in `rcl_node_type_cache_register_type` during a tight retry loop on Jazzy.
- The 1 s retry delay makes this unlikely. A real fix needs entity creation moved to the executor thread, or a pause of the executor during re-initialization.

### 7.14 tar on Windows runners

GNU tar in Git Bash reads `D:\...` as the name of a remote host. `native.yml` therefore writes the archive with
a relative path and moves it afterwards.

### 7.15 clang-tidy

- It fails on compiler flags that clang does not know. Use a build folder configured with clang.
- TinyXML gives two reports about its attribute list. Both are false: the analyzer does not follow the removal from the ring list.
- `bugprone-signed-char-misuse` and `bugprone-string-literal-with-embedded-nul` are off, because radar fields are signed and SOPAS commands contain zero bytes on purpose.

### 7.16 TinyXML checksum

`tools/check_sbom.py` compares the checksum of the TinyXML parser before it accepts two known advisories.
After a change of `tinyxmlparser.cpp`, check the Debian fixes again and update the checksum.

### 7.17 Uninitialized members

Members of `SickScanCommon` that are only set when a parameter is configured had random values otherwise. UBSan
found this only in some runs. Give each new member an initial value in the class.

## 8. Debugging recipes

### 8.1 Which static object still holds the ROS 2 node at exit (Linux, gdb)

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

### 8.2 ASan with ROS 2

- Build a separate install tree with `-fsanitize=address` (section 3.4) and source it.
- Run `ros2_regression.py`.
- Use `detect_leaks=0`, because rclcpp has known leaks at exit.

### 8.3 Crash stacks on Windows CI

- Read the `Print crash stacks` step of a failed `ros-windows` job.
- For deeper analysis, extend the cdb command. These were useful:
  - `ln @rax`: the symbol at the faulting address
  - `dps @rbx-0x80 L60`: memory around the object, with symbols
  - `dt -r1 <type> @rcx`: decode the object
  - `lmf`: loaded modules with their paths
- Symbols for the driver come from the build folder. RelWithDebInfo writes PDBs.

## 9. Open items

In priority order:

1. **Hardware tests before a release.** All tests use recordings, SICK sample data and test servers.
   - Test at least one TiM or LMS, one radar if available, and one multiScan or picoScan.
   - Check a reconnect: unplug and replug the network cable.
   - Check the fields and IMU data, because their parsers changed.
2. **Release notes and version.** Removed drivers, the UDP sender filter and section 1.3 call for a major version. `doc/migration.md` has the content.
3. **`topic_radar` parameter:** `sick_generic_radar.cpp` reads it into the wrong variable, so the configured topic is ignored. A fix changes the published topic name for users who set it.
4. **ASCII `DeviceIdent`:** the text lengths are read as decimal numbers, SOPAS uses hexadecimal ones. This matters for names with ten or more characters.
5. **`SickScanConfigInternal::getBoolValue`** returns `false` for the text `true`.
6. **Reconnect in ROS 2:** see section 7.13.
7. **`BUILD_DEBUG_TARGET` default:** see section 7.1.
8. **`test_interrupt` with lrs4xxx and tim7xx:** see section 7.12.
9. **Security policy:** supported versions, response times and a private contact for this fork.

## 10. Working conventions

- **Commit messages and PR texts:** describe what changed and why. No AI model names or identifiers.
- **Security:** keep details of vulnerabilities out of commits, issues and pull requests, see [the security policy](.github/SECURITY.md).
- **Tests:** never skip, disable or weaken a test to get CI green. Fix the cause or document it as a known gap.
- **CI after a push:** a push cancels the running workflow. Check the run of the latest commit.
- **Windows ROS 2 jobs** take about 15 to 20 minutes, mostly for the RoboStack environment and the MSVC build.
