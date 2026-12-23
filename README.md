<div align="center">

<img src="doc/SICK-logo.svg" alt="SICK Logo" width="300"/>

# sick_scan_xd

ROS 2 Driver and tools for SICK LiDAR and RADAR devices

![Release](https://img.shields.io/github/v/release/SICKAG/sick_scan_xd?color=005aff&label=Release)
![OS](https://img.shields.io/badge/OS-Linux_|_Windows-005aff)
![CPU](https://img.shields.io/badge/CPU-x86__64_|_ARM64-005aff)
![Language](https://img.shields.io/badge/Language-C++_/_Python-005aff)
[![License](https://img.shields.io/badge/License-Apache_2.0-005aff)](LICENSE)

[Getting started](#getting-started) · [Documentation](#documentation) · [Complete manual](doc/manual.md) · [FAQ](doc/faq.md) · [CHANGELOG](CHANGELOG.rst)

</div>

This project provides a driver for SICK LiDARs and Radar sensors listed in the [supported SICK devices](#supported-sick-devices) section. The driver supports ROS 2 for both Linux and Windows.

Main features and characteristics:

* Support of ROS 2 for Linux and Windows
* Generic C/C++ and Python API for usage without ROS (Linux and Windows)
* SLAM support
* Compatible with x64 and ARM64 architecture (incl. Raspberry Pi)
* No dependencies to 3rd party libraries like boost

> [!TIP]
> **Search the documentation:** open the [complete manual](doc/manual.md) and press Ctrl+F. It contains all topics and products on one page.

## Supported SICK devices

Select a product for its launch files, settings and features:

| Product | Type | ROS 2 | Without ROS (C++, Python) | Launch file |
| --- | --- | :---: | :---: | --- |
| [**picoScan100**](doc/products/multiscan_picoscan.md) <sup>1</sup> | 2D LiDAR | ✅ | [SDK](https://github.com/SICKAG/sick_perception_sdk) <sup>2</sup> | `sick_picoscan.launch`, `sick_picoscan_120.launch` |
| [**multiScan100**](doc/products/multiscan_picoscan.md) | 3D LiDAR | ✅ | [SDK](https://github.com/SICKAG/sick_perception_sdk) <sup>2</sup> | `sick_multiscan.launch` |
| [**LRS4000**](doc/products/lrs4000.md) | 2D LiDAR | ✅ | [SDK](https://github.com/SICKAG/sick_perception_sdk) <sup>2</sup> | `sick_lrs_4xxx.launch` |
| [**LMS1000**](doc/products/lms1000_mrs1000.md) | 2D LiDAR | ✅ | ✅ | `sick_lms_1xxx.launch`, `sick_lms_1xxx_v2.launch` |
| [**MRS1000**](doc/products/lms1000_mrs1000.md) | 3D LiDAR | ✅ | ✅ | `sick_mrs_1xxx.launch` |
| [**LMS4000**](doc/products/lms4000.md) | 2D LiDAR | ✅ | ✅ | `sick_lms_4xxx.launch` |
| [**LMS5xx**](doc/products/lms5xx.md) | 2D LiDAR | ✅ | ✅ | `sick_lms_5xx.launch` |
| [**RMS1000**](doc/products/rms.md) | RADAR | ✅ | ✅ | `sick_rms_xxxx.launch` |
| [**RMS2000**](doc/products/rms.md) | RADAR | ✅ | ✅ | `sick_rms_xxxx.launch` |

All products are supported on Linux and Windows.

> [!NOTE]
>
> * <sup>1</sup> Supports native ROS 2 as well, see [SICK Knowledge Base](https://support.sick.com/sick-knowledgebase/article/?code=KA-09438).
> * <sup>2</sup> For applications without ROS, the [sick_perception_sdk](https://github.com/SICKAG/sick_perception_sdk) is recommended. This modern C++17 SDK provides access to sensor configuration, scan data, and integration examples.
> * [TiM2xx, TiM4xx, TiM5xx, TiM7xx, TiM7xxS and LMS1xx](doc/products/tim_lms1xx.md) are not maintained after V3.9. For these products, maintenance and support from SICK have been stopped.
> * The driver is not tested on macOS.
> * It is recommended to use a ROS 2 environment when using multiple devices simultaneously.
> * Publishing point cloud data requires ROS 2. On native Linux and native Windows, point cloud data are exported via API.

## Getting started

1. Install the driver:

   | System | Instructions |
   | --- | --- |
   | Linux with ROS 2 | [Prebuilt binaries](doc/installation.md#ros-2-install-prebuilt-binaries) or [build from sources](doc/installation.md#ros-2-build-from-sources) |
   | Windows with ROS 2 | [Build instructions](doc/installation.md#ros-2-on-windows-jazzy--lyrical) |
   | Linux without ROS | [Build instructions](doc/installation.md#without-ros-on-linux) |
   | Windows without ROS | [Build instructions](doc/installation.md#without-ros-on-windows) |

2. Connect the device and check the network connection with `ping <device-ip-address>`. The default address is `192.168.0.1`, see [Starting with a new SICK device](doc/usage.md#starting-with-a-new-sick-device).

3. Start the driver with the launch file of the device, on ROS 2 for example:

   ```sh
   source ./install/setup.bash
   ros2 launch sick_scan_xd sick_lms_5xx.launch.py hostname:=192.168.0.1
   ```

   The picoScan100 and the multiScan100 send their data to the address `udp_receiver_ip`, the IP address of the computer running the driver:

   ```sh
   ros2 launch sick_scan_xd sick_picoscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100
   ```

   See [First start](doc/installation.md#first-start) for the commands on Windows and without ROS.

Version 4 supports native builds and ROS 2. See the [migration guide](doc/migration.md) before upgrading an existing deployment.

## Documentation

| Page | Content |
| --- | --- |
| [**Complete manual**](doc/manual.md) | All pages below in one file, for searching with Ctrl+F |
| [Installation](doc/installation.md) | Binaries, build on Linux and Windows, with and without ROS 2 |
| [Usage](doc/usage.md) | IP address, parameters, multiple devices, services, lifecycle nodes, timestamps, transforms, IMU, encoder, SLAM, Raspberry Pi, 3D models |
| [API](doc/api.md) | C, C++ and Python API for applications without ROS |
| [FAQ](doc/faq.md) | Connection problems, missing data, build errors, technical support |
| [Software structure and tests](doc/internals.md) | Modules, messages, driver states, emulator |
| [Migration to version 4](doc/migration.md) | Removed devices and ROS 1 |

Products: [multiScan100 and picoScan100](doc/products/multiscan_picoscan.md) · [LRS4000](doc/products/lrs4000.md) · [LMS1000 and MRS1000](doc/products/lms1000_mrs1000.md) · [LMS4000](doc/products/lms4000.md) · [LMS5xx](doc/products/lms5xx.md) · [RMS1000 and RMS2000](doc/products/rms.md) · [TiM and LMS1xx](doc/products/tim_lms1xx.md)

## Support

Check the [FAQ](doc/faq.md) and the steps for [troubleshooting](doc/faq.md#troubleshooting-and-technical-support) first. For technical support open an [issue](https://github.com/SICKAG/sick_scan_xd/issues) with the device model, the startup log and the device configuration. For application support use [support.sick.com](https://support.sick.com).

## Creators and contribution

[Michael Lehning](http://www.lehning.de) on behalf of [SICK AG](https://www.sick.com/). This [documentation](CONTRIBUTING.md) is intended to provide background information on the maintenance and extension of the repository.

## License

This project is licensed under the [Apache License 2.0](LICENSE).
