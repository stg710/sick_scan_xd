# Installation

Target platforms are 64-bit Ubuntu 22.04 (Humble), 24.04 (Jazzy), 26.04 (Lyrical) and Windows 11. Native builds require no ROS installation. Use one ROS 2 environment per terminal.

| **Target** | **CMake settings** | **Build script** |
| --- | --- | --- |
| Linux, native | ROS_VERSION=0 | `cd test/scripts && chmod a+x ./*.bash && ./makeall_linux.bash` |
| Linux, ROS 2 | ROS_VERSION=2 | `cd test/scripts && chmod a+x ./*.bash && ./makeall_ros2.bash` |
| Windows, native | ROS_VERSION=0 | `cd test\\scripts && make_win64_vs2019.cmd` |
| Windows, ROS 2 | ROS_VERSION=2 | `cd test\\scripts && make_ros2.cmd` |

If you are using ROS, set your ROS-environment before running one of these scripts, e.g.

* `source /opt/ros/humble/setup.bash` for ROS 2 humble.

## ROS 2 on Linux

To build or install sick_scan_xd on Linux with ROS 2, you can build sick_scan_xd from sources or install prebuilt binaries.

### ROS 2: Install prebuilt binaries

> The packages of a ROS distribution can be older than this version. Build from source to use the changes described in the migration guide.

Run the following steps to install sick_scan_xd on Linux with ROS 2 humble:

```sh
sudo apt update
sudo apt-get install ros-humble-sick-scan-xd
```

After successful installation, you can run sick_scan_xd using `ros2 launch sick_scan_xd <launchfile>.py`, e.g. `ros2 launch sick_scan_xd sick_picoscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100` for picoScan150. sick_scan_xd can be removed by `sudo apt-get remove ros-humble-sick-scan-xd`.

> [!NOTE]
> ROS 2 humble Debian packages require Ubuntu 22 or newer, see <https://docs.ros.org/en/humble/Installation/Ubuntu-Install-Debians.html> for system requirements.

### ROS 2: Build from sources

Run the following steps to build sick_scan_xd on Linux with ROS 2:

1. Create a workspace folder, e.g. `sick_scan_ws` (or any other name):

   ```sh
   mkdir -p ./sick_scan_ws
   cd ./sick_scan_ws
   ```

2. Clone the repository:

   ```sh
   mkdir ./src
   pushd ./src
   git clone https://github.com/SICKAG/sick_scan_xd.git
   popd
   ```

3. Build sick_generic_caller:

   ```sh
   source /opt/ros/humble/setup.bash # replace humble by your ros distro
   colcon build --packages-select sick_scan_xd --cmake-args " -DROS_VERSION=2" --event-handlers console_direct+
   source ./install/setup.bash
   ```

   For ROS versions other than humble, please replace `source /opt/ros/humble/setup.bash` with your ROS distribution.

To build sick_generic_caller without multiScan100/picoScan100/sick_scansegment_xd support, switch off option `BUILD_WITH_SCANSEGMENT_XD_SUPPORT` in [CMakeLists.txt](../CMakeLists.txt) or call cmake with option `-DSCANSEGMENT_XD=0`:

```sh
colcon build --packages-select sick_scan_xd --cmake-args " -DROS_VERSION=2" " -DSCANSEGMENT_XD=0" --event-handlers console_direct+
```

Depending on the ROS 2 distribution, package diagnostic_updater might not be found (compiler error: `diagnostic_updater.hpp not found`). In this case package diagnostic_updater has to be installed by

```sh
sudo apt install ros-${ROS_DISTRO}-diagnostic-updater
sudo apt install ros-${ROS_DISTRO}-diagnostic-msgs
# E.g. to install diagnostic_updater on humble, run
# sudo apt-get install ros-humble-diagnostic-updater
# sudo apt install ros-humble-diagnostic-msgs
```

By default, sick_scan_xd builds with compiler flag `-O3` (optimization level for max speed). The optimization level can be overwritten (e.g. for debugging) by cmake flag `-DO=0` (compiler flags `-g -O0`), `-DO=1` (for compiler flags `-O1`) or `-DO=2` (for compiler flags `-O2`).

> [!NOTE]
> To create source code documentation by doxygen, run

```sh
cd ./doxygen
doxygen ./docs/Doxyfile
```

## ROS 2 on Windows (Jazzy & Lyrical)

### Table of Contents for ROS 2 on Windows

1. Scope and Design Principles
2. Prerequisites
3. ROS 2 Jazzy on Windows via Pixi (RoboStack)
   3.1 Prepare Workspace
   3.2 Create Pixi Project
   3.3 Pixi Configuration (pixi.toml)
   3.4 Install ROS 2 Jazzy
   3.5 Activate and Test Environment
   3.6 Notes (Jazzy)
4. ROS 2 Lyrical on Windows (ZIP + Pixi)
   4.1 Prepare Workspace
   4.2 Pixi Configuration
   4.3 Download ROS 2 Lyrical Windows Binary
   4.4 Unzip ROS 2 Binary
   4.5 Environment Entry Point
   4.6 Test ROS 2 Lyrical
   4.7 Notes (Lyrical)
5. Build sick_scan_xd on Windows (Jazzy / Lyrical)
   5.1 Workspace Setup
   5.2 Clone Repositories
   5.3 Verify Environment
   5.4 Clean Before First Build
   5.5 python_d.exe Workaround
   5.6 Build Commands
   5.7 Overlay and Run
   5.8 Environment Notes
   5.9 Cleanup to Ensure Complete Rebuild
   5.10 Build sick_generic_caller
6. Debugging with Visual Studio
7. Optional Build Variants
8. Rules, Anti-Patterns, and Support Checklist
9. Useful Resources and Hints

### 1. Scope and Design Principles

* Windows 11 only
* Pixi is used for Python/tooling management
* ROS 2 Jazzy: fully Pixi-managed (RoboStack)
* ROS 2 Lyrical: official Windows ZIP + Pixi tooling
* ROS 2 Lyrical: official Windows binary + Pixi tooling
* Single, explicit environment entry point
* No hidden state, no implicit sourcing

### 2. Prerequisites

1. Install Visual Studio 2019 Community or Professional  
   * Visual Studio 2022 also works (adapt paths accordingly)  
2. Install [Pixi](https://pixi.sh)
3. Use Developer Command Prompt for Visual Studio (x64 Native Tools)

Developer Command Prompt fallback (if needed):

```bat
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\Community\Common7\Tools\VsDevCmd.bat" -arch=amd64 -host_arch=amd64
```

### 3. ROS 2 Jazzy on Windows via Pixi (RoboStack)

#### 3.1 Prepare workspace

```bat
mkdir C:\pixi_ws
cd C:\pixi_ws
```

#### 3.2 Create Pixi project

```bat
pixi init
```

#### 3.3 Pixi configuration (pixi.toml)

Replace the auto-generated file with:

```toml
[project]
name = "ros2_jazzy"
version = "0.1.0"
channels = [
  "https://prefix.dev/conda-forge",
  "https://prefix.dev/robostack-jazzy"
]
platforms = ["win-64"]

[dependencies]
python = "3.12.*"
ros-jazzy-desktop = "*"
colcon-common-extensions = "*"
pip = "*"
ninja = ">=1.13.1,<2"
ros-jazzy-diagnostic-updater = "*"
```

#### 3.4 Install ROS 2 Jazzy

```bat
pixi install
pixi shell
```

#### 3.5 Activate and test

```bat
ros2 run demo_nodes_cpp talker
```

#### 3.6 Notes (Jazzy)

* Do not mix with ZIP-based ROS installs
* Always start with `pixi shell`
* Pixi manages Python and middleware DLLs

### 4. ROS 2 Lyrical on Windows (ZIP + Pixi)

#### 4.1 Prepare workspace

```bat
mkdir C:\pixi_ws
cd C:\pixi_ws
```

#### 4.2 Pixi configuration

```powershell
irm https://raw.githubusercontent.com/ros2/ros2/refs/heads/lyrical/pixi.toml -OutFile pixi.toml
pixi install
```

#### 4.3 Download ROS 2 Lyrical Windows Binary

From GitHub ROS2 releases:

ros2-lyrical-YYYYMMDD-windows-release-amd64.zip

#### 4.4 Unzip ROS 2 binary

Extract to:

C:\pixi_ws\ros2-windows

Expected:

local_setup.bat  
setup.bat  
bin\  
Scripts\  
Lib\  
share\  

#### 4.5 Environment entry point

Create file C:\pixi_ws\ros2_prepare.cmd:

```bat
@echo off
pixi shell || goto :error
call C:\pixi_ws\ros2-windows\local_setup.bat || goto :error

set RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
set ROS_LOCALHOST_ONLY=1
set ROS_DISABLE_ROS2CLI_DAEMON=1

set RCUTILS_LOGGING_USE_STDOUT=1
set RCUTILS_LOGGING_BUFFERED_STREAM=0

echo === ROS 2 Lyrical environment ready ===
goto :eof

:error
exit /b 1
```

#### 4.6 Test ROS 2 Lyrical

```bat
ros2 run demo_nodes_cpp talker
```

#### 4.7 Notes (Lyrical)

* Do not call setup.bat manually
* Use one ROS 2 environment per terminal
* CycloneDDS recommended

### 5. Build sick_scan_xd on Windows (Jazzy / Lyrical)

#### 5.1 Workspace setup

```bat
cd C:\pixi_ws
mkdir sick_scan_xd_ws
cd sick_scan_xd_ws
mkdir src
cd src
```

#### 5.2 Clone repositories

```bat
git clone https://github.com/SICKAG/sick_scan_xd.git
```

#### 5.3 Verify environment

```bat
echo %CMAKE_PREFIX_PATH%
```

Expected example:

C:\pixi_ws\ros2-windows;C:\pixi_ws\ros2-windows\opt\...

#### 5.4 Clean before first build

```bat
cd C:\pixi_ws\sick_scan_xd_ws
rmdir /s /q build 2>nul
rmdir /s /q install 2>nul
rmdir /s /q log 2>nul
```

#### 5.5 python_d.exe workaround

Ensure that file

C:\pixi_ws\.pixi\envs\default\python_d.exe

exists.

If it is not there, copy python.exe to python_d.exe.  
This is needed due to a bug in the ROS 2 build for “RelWithDebInfo”.

```bat
copy C:\pixi_ws\.pixi\envs\default\python.exe C:\pixi_ws\.pixi\envs\default\python_d.exe
```

#### 5.6 Build commands

```bat
colcon build --packages-select sick_scan_xd ^
  --cmake-args "-DROS_VERSION=2" ^
  --event-handlers console_direct+
```

If successful, you will see:

```txt
Summary: 1 package finished successfully
```

#### 5.7 Overlay and run

Activate the workspace:

```bat
call install\setup.bat
```

Then test a launch file (adjust for your sensor type):

```bat
ros2 launch sick_scan_xd sick_multiscan.launch.py ^
  hostname:=192.168.0.1 ^
  udp_receiver_ip:=192.168.0.100 ^
  tick_to_timestamp_mode:=2
```

#### 5.8 Environment Notes

| Variable | Purpose | Typical Content |
| --- | --- | --- |
| `CMAKE_PREFIX_PATH` | Where CMake finds installed packages | ROS 2 install and workspace paths |
| `AMENT_PREFIX_PATH` | ROS 2’s ament-specific search path | Similar to CMAKE_PREFIX_PATH |
| `colcon` | ROS 2 build tool | Uses both variables automatically |

#### 5.9 Cleanup to ensure complete rebuild

```bat
rmdir /s /q .\build
rmdir /s /q .\install
rmdir /s /q .\log
del /f /q .\src\CMakeLists.txt
```

#### 5.10 Build sick_generic_caller

```bat
colcon build --packages-select sick_scan_xd ^
  --cmake-args "-DROS_VERSION=2" ^
  --event-handlers console_direct+

call .\install\setup.bat
```

### 6. Debugging with Visual Studio

If you find it useful, you can try to run the code in the MS Visual Studio environment:

a) Launch pixi environment and change to the sick_scan_xd repository  
b) call .\install\setup.bat  
c) Change to project type `RelWithDebInfo`  
d) Run sick_generic_caller with the following command line:

C:\pixi_ws\sick_scan_xd_ws\install\sick_scan_xd\share\sick_scan_xd\launch\sick_multiscan.launch hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100 --ros-args

> [!NOTE]
> To build sick_generic_caller without multiScan100/picoScan100/sick_scansegment_xd support, switch off option `BUILD_WITH_SCANSEGMENT_XD_SUPPORT` in CMakeLists.txt or call cmake with option `-DSCANSEGMENT_XD=0`:

```bat
colcon build --packages-select sick_scan_xd ^
  --cmake-args "-DROS_VERSION=2" "-DSCANSEGMENT_XD=0" ^
  --event-handlers console_direct+
```

### 7. Optional Build Variants

(see command above)

### 8. Rules, Anti-Patterns, and Support Checklist

Rules:

* Always use documented entry point
* Always clean when switching environments
* Always use Developer Command Prompt

Support checklist:

1. where ros2
2. where python
3. Exact colcon build command
4. Entry point used

### 9. Useful Resources and Hints

* For ROS 2 Jazzy on Windows, the RoboStack/Pixi setup described above is recommended.
* For ROS 2 Lyrical on Windows, use the official ROS 2 Windows binary ZIP together with Pixi for tooling.
* For ROS 2 Lyrical on Windows, use the official ROS 2 Windows binary ZIP together with Pixi for tooling.
* See also the FAQ section for the keyword "Windows ROS 2".

## Without ROS on Linux

Run the following steps to build sick_scan_xd on Linux (no ROS required):

1. Create a workspace folder, e.g. `sick_scan_ws` (or any other name):

   ```sh
   mkdir -p ./sick_scan_ws
   cd ./sick_scan_ws
   ```

2. Clone the repository:

   ```sh
   git clone https://github.com/SICKAG/sick_scan_xd.git
   ```

3. Build sick_generic_caller and libsick_scan_xd_shared_lib.so:

   ```sh
   mkdir -p ./build
   pushd ./build
   rm -rf ./*
   export ROS_VERSION=0
   cmake -DROS_VERSION=0 -G "Unix Makefiles" ../sick_scan_xd
   make -j4
   sudo make -j4 install
   popd
   ```

To build sick_generic_caller without multiScan100/picoScan100 support, switch off option `BUILD_WITH_SCANSEGMENT_XD_SUPPORT` in [CMakeLists.txt](../CMakeLists.txt) or call cmake with option `-DSCANSEGMENT_XD=0`:

   ```sh
   cmake -DROS_VERSION=0 -DSCANSEGMENT_XD=0 -G "Unix Makefiles" ../sick_scan_xd
   ```

By default, sick_scan_xd builds with compiler flag `-O3` (optimization level for max speed). The optimization level can be overwritten (e.g. for debugging) by cmake flag `-DO=0` (compiler flags `-g -O0`), `-DO=1` (for compiler flags `-O1`) or `-DO=2` (for compiler flags `-O2`).

To create source code documentation by doxygen, run

```sh
cd ./doxygen
doxygen ./docs/Doxyfile
```

## Without ROS on Windows

To install sick_scan_xd on Windows, follow the steps below:

1. If you have not already done so, please install Visual Studio. We recommend using Visual Studio 2019 Community or Professional Edition, or a newer version (see also the special note for 2026).

2. Create a workspace folder, e.g. `sick_scan_ws` (or any other name):

   ```sh
   mkdir sick_scan_ws
   cd sick_scan_ws
   ```

3. Clone the repository:

   ```sh
   git clone https://github.com/SICKAG/sick_scan_xd.git
   ```

4. Build sick_generic_caller and sick_scan_xd_shared_lib.dll with cmake and Visual Studio 2019 or Visual Studio 2022:

   ```sh
   cd sick_scan_xd
   set _os=x64
   set _cmake_string=Visual Studio 16 2019
   set _msvc=Visual Studio 2019
   set _cmake_build_dir=build
   if not exist %_cmake_build_dir% mkdir %_cmake_build_dir%
   pushd %_cmake_build_dir%
   cmake -DROS_VERSION=0 -G "%_cmake_string%" ..
   cmake --build . --clean-first --config Debug
   cmake --build . --clean-first --config Release
   REM open sick_scan_xd.sln in Visual Studio 2019 for development and debugging
   popd
   ```

   For development or debugging, open file `sick_scan_xd\build\sick_scan_xd.sln` in Visual Studio. To install the library and header in the system folder, run `cmake --build . --target install` with admin privileges.

   Replace `_cmake_string` and `_msvc` by

   ```sh
   set _cmake_string=Visual Studio 17 2022
   set _msvc=Visual Studio 2022
   ```

   for Visual Studio 2022:

   ```bat
   cd sick_scan_xd
   REM Set environment variables
   set _os=x64
   set _cmake_string=Visual Studio 17 2022
   set _msvc=Visual Studio 2022
   set _cmake_build_dir=build
   REM Create the build directory if it doesn't exist
   if not exist %_cmake_build_dir% mkdir %_cmake_build_dir%
   REM Navigate to the build directory
   pushd %_cmake_build_dir%
   REM Run CMake to configure the project (using Visual Studio 2022)
   cmake -DROS_VERSION=0 -G "%_cmake_string%" ..
   REM Build the project in Debug and Release modes
   cmake --build . --clean-first --config Debug
   cmake --build . --clean-first --config Release
   REM Note: Open sick_scan_xd.sln in Visual Studio 2022 for development and debugging
   REM Return to the previous directory
   popd
   ```

  After successful build, binary files `sick_generic_caller.exe` and `sick_scan_xd_shared_lib.dll` are created in folders `sick_scan_xd\build\Debug` and `sick_scan_xd\build\Release`.

### Building on Windows with Visual Studio 2026 (MSVC v18)

Important note for Windows users: Visual Studio **2026** ships with **MSVC toolset version 18**, which requires **CMake ≥ 4.2.0**. Older CMake versions (including the one delivered through **WinGet**) are **not compatible**. You must install CMake **4.2.0 or newer** directly from the official CMake website.

#### Requirements

* Visual Studio **2026**
* MSVC **v18**
* CMake **≥ 4.2.0** (download from cmake.org)

#### Example build procedure (Windows, Visual Studio 2026)

```bat
cd sick_scan_xd

REM Set environment variables
set _os=x64
set _cmake_string=Visual Studio 18 2026
set _msvc=Visual Studio 2026
set _cmake_build_dir=build

REM Create the build directory if it doesn't exist
if not exist %_cmake_build_dir% mkdir %_cmake_build_dir%

REM Navigate to the build directory
pushd %_cmake_build_dir%

REM Run CMake to configure the project
cmake -DROS_VERSION=0 -G "%_cmake_string%" ..

REM Build the project in Debug and Release modes
cmake --build . --clean-first --config Debug
cmake --build . --clean-first --config Release

REM Note: Open sick_scan_xd.sln in Visual Studio 2026 for development and debugging

REM Return to previous directory
popd
```

> [!NOTE]
> To build sick_generic_caller without multiScan100/picoScan100 support, switch off option
> `BUILD_WITH_SCANSEGMENT_XD_SUPPORT` in [CMakeLists.txt](../CMakeLists.txt) or call cmake with option `-DSCANSEGMENT_XD=0`:

```sh
cmake -DROS_VERSION=0 -DSCANSEGMENT_XD=0 -G "%_cmake_string%" ..
```

## First start

For **Linux without ROS**: Use the sick_scan_xd API and run `sick_scan_xd_api_test <launchfile> hostname:=<sensor-ip-address> udp_receiver_ip:=<host-ip-address>`, e.g.:

```sh
cd ./sick_scan_ws
export LD_LIBRARY_PATH=.:`pwd`/build:$LD_LIBRARY_PATH  # append absolute path to the build folder
./build/sick_scan_xd_api_test ./sick_scan_xd/launch/sick_picoscan.launch hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100
```

For **Linux with ROS 2**: Run `ros2 launch sick_scan_xd <launchfile> hostname:=<sensor-ip-address> udp_receiver_ip:=<host-ip-address>`, e.g.:

```sh
cd ./sick_scan_ws
source ./install/setup.bash
ros2 launch sick_scan_xd sick_picoscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100
```

For **Windows without ROS**: Use the sick_scan_xd API and run `sick_scan_xd_api_test <launchfile> hostname:=<sensor-ip-address> udp_receiver_ip:=<host-ip-address>`, e.g.:

```sh
cd .\sick_scan_ws\sick_scan_xd
set PATH=.;.\build;..\build\Debug;%PATH%
.\build\Debug\sick_scan_xd_api_test.exe launch/sick_picoscan.launch hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100
```

For **Windows with ROS 2**: Run `ros2 launch sick_scan_xd <launchfile> hostname:=<sensor-ip-address> udp_receiver_ip:=<host-ip-address>`, e.g.:

```sh
cd .\sick_scan_ws
call .\install\setup.bat
ros2 launch sick_scan_xd sick_picoscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100
```
