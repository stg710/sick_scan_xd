# Driver retirement and validation report

13 December 2026 · stg710/sick_scan_xd · base [130e703](https://github.com/stg710/sick_scan_xd/commit/130e703bd96595b68395f35e8ff5ab3b16d3f09f)

## Review decision

Ready for source review. Release validation remains open for ROS 2, Windows 11 and physical sensors. The [migration guide](migration.md) maps the six product families to eight removed scanner identifiers and lists the incompatible interfaces.

## Changes

* Removed dedicated driver paths, startup commands, polling, NAV positioning and angle compensation, the 24-layer profile, LD-MRS transport integration, associated launches, ROS interfaces and API callbacks. Kept shared SOPAS handling, LRS4000, MRS1000 and the other scanner registrations.
* Removed the catkin build, ROS 1 conditionals, tooling, legacy visualization profiles and obsolete distribution selectors. The native implementation still uses bundled message and time compatibility headers under `roswrap`. Their historical directory names do not indicate an installed ROS dependency.
* Updated the build instructions, release documentation, contribution guide, Docker test selection and examples. Kept previous changelog entries as historical records. The shared upstream recording archive remains unchanged. A fresh test setup extracts 48 active files and skips 15 files for retired models. Existing unpacked folders are user-managed.
* Replaced an exception thrown as a heap pointer with a caught value exception. Driver startup now reports an unsupported scanner and exits with an error. Reworked interrupt handling so the signal handler only stores a lock-free flag. The scanner thread handles shutdown and its owner joins it. The original replay exposed a self-join error during interruption.
* Bounded text conversion for SOPAS command tokens and output range replies. Removed fixed-size copies for the location name and command-line node name. These defensive changes cover code encountered during removal. No dedicated security audit or exploit testing was performed.

## Test evidence

The build host ran Debian 13 with GCC 14.2 and CMake 4.5.1. This is a portability check outside the Ubuntu release matrix. For the optional emulator build a temporary CMake package definition exposed the repository's bundled JsonCpp 1.9.5 because the host lacked the system development package.

| Check | Result |
| --- | --- |
| Native Linux, scan segment support enabled | Static and shared library, CLI, C API example, Docker test executable, emulator and test server built. Installation to a temporary prefix succeeded. |
| Native Linux, scan segment support disabled | Shared library built with `-DSCANSEGMENT_XD=0`. |
| Removed identifiers | All eight returned exit code 1 with the rejected scanner name. |
| Local TCP replay through the Python/C API | LMS1xx, MRS1000, LRS4000 and TiM7xx each delivered a nonempty Cartesian point cloud. Callback deregistration, close and release succeeded. |
| Shutdown | LMS1xx CLI reached measurement readiness and returned 0 on SIGINT. |
| API surface | 40 exported SickScanApi symbols. Two loader functions declared by the header live in the C wrapper. No retired device exports remained. |
| Platform checks | CMake rejected ROS 1, Foxy, Galactic, Iron and Kilted. Humble, Jazzy and Lyrical passed selection, then stopped at the missing ament_cmake dependency. |
| Source checks | Python syntax, Bash syntax, XML parsing of the package and launch files, scanner launch argument references and Git whitespace checks passed. |

The [native regression suite](../test/python/native_regression.py) uses the recorded LMS1xx data by default. See [verification commands](migration.md#verification) for the other models.

## Before release

1. Run clean colcon builds and tests on Ubuntu 22.04/Humble, 24.04/Jazzy and 26.04/Lyrical. Include lifecycle transitions, TF, services, QoS and the RTAB-Map launch.
2. Build the native and ROS 2 Windows 11 targets. Exercise DLL loading, callbacks and shutdown with the matching bindings.
3. Validate timestamps, point coordinates, scan layers, field status and restart behavior against hardware. Include UDP multiScan/picoScan and radar. The replay checks establish data delivery only.
4. Review the breaking API changes and assign a release version before publishing. The package version was left unchanged.
