# Migrating to the reduced driver

This branch breaks source and binary compatibility for device-specific clients. For rollback, retain the previous binary, launch configuration and matching API bindings together. The [pre-change fork revision](https://github.com/stg710/sick_scan_xd/tree/130e703bd96595b68395f35e8ff5ab3b16d3f09f) records the old interfaces.

## Device and application changes

| Product | Removed scanner type | Application impact |
| --- | --- | --- |
| LD-LRS | `sick_lrs_36x0`, `sick_lrs_36x1` | Remove the corresponding sector and upside-down launch profiles. LRS4000 keeps `sick_lrs_4xxx`. |
| LD-OEM | `sick_oem_15xx` | Remove the OEM launch profile. |
| LD-MRS | `sick_ldmrs` | Drop the external library, driver configuration and object-array integration. |
| NAV2xx | `sick_nav_2xx` | Remove the dedicated scanner and angle compensation setup. |
| NAV3xx | `sick_nav_31x`, `sick_nav_350` | Remove pose, reflector, landmark, odometry and mapping integrations. |
| MRS6124 | `sick_mrs_6xxx` | Remove 24-layer and echo-specific launch profiles. MRS1000 keeps `sick_mrs_1xxx`. |

There is no drop-in substitution. Do not select another scanner profile for removed hardware. The native caller rejects these names with a nonzero exit status.

* Remove C and Python calls for registering, deregistering, polling and freeing `LdmrsObjectArrayMsg` and `NavPoseLandmarkMsg`. Remove `SickScanApiNavOdomVelocityMsg` and `SickScanApiOdomVelocityMsg`. Both sent velocity to the removed positioning driver.
* Remove references to `SickScanLdmrs*`, `SickScanNav*` and `SickScanOdomVelocityMsg` types. Rebuild consumers with the matching header, wrapper and library. Replace any deployed Python bindings at the same time.
* Remove subscriptions or publishers for `SickLdmrsObject`, `SickLdmrsObjectArray`, `NAVPoseData`, `NAVOdomVelocity`, `NAVLandmarkData` and `NAVReflectorData`. The radar object and generic visualization APIs remain available.
* Remove `LDMRS`, `BUILD_WITH_LDMRS_SUPPORT` and `libsick_ldmrs` from build scripts. Use the standard Linux build scripts instead of the former `_no_ldmrs` variants.

## Platform migration

Use a fresh build directory or workspace. Do not source an older overlay. Select native mode with `-DROS_VERSION=0` or source a single ROS 2 environment and use `-DROS_VERSION=2`. ROS 1, catkin, dynamic reconfigure and the ROS 1 helper nodes have been retired. Port application nodes to rclcpp or rclpy, configure QoS explicitly and use RViz2. The XML files supply parameters to the driver in both modes. Use the matching Python launcher with `ros2 launch`.

| Target | ROS 2 environment |
| --- | --- |
| Ubuntu 22.04 | Humble |
| Ubuntu 24.04 | Jazzy |
| Ubuntu 26.04 | Lyrical |
| Windows 11 | See the [Windows build instructions](../README.md#ros-2-on-windows-jazzy--lyrical) |

Native mode is available independently of ROS on these 64-bit targets. Extended security maintenance does not extend this project's support window. CMake validates the ROS selector and the sourced distribution. The OS list describes support policy. It does not prevent other systems from compiling the native code.

## multiScan and picoScan UDP sources

The scan data and IMU receivers for multiScan and picoScan now accept UDP datagrams only from the lidar's `hostname` address. They drop datagrams from any other sender and log a warning. If the lidar's data reaches the host from a different source address, for example through NAT or a relay, set `udp_accept_any_sender:=True`. If `hostname` is not a numeric IPv4 address, the receivers accept any sender and log a warning. `udp_sender` remains the local address that the receivers bind to.

The test players `multiscan_pcap_player.py` and `multiscan_perftest_player.py` now send to 127.0.0.1 by default instead of broadcasting, because broadcast datagrams carry the host's interface address as their source. To send to another host, pass `--dst_ip`, and start the driver there with `udp_accept_any_sender:=True`.

The test servers `sopas_json_test_server.py`, `multiscan_sopas_test_server.py` and `test/emulator/test_server.py` listen on 127.0.0.1 by default. Pass `--host 0.0.0.0` if the driver runs on another computer.

## Verification

Run the following on Linux from the repository root with Python 3 and NumPy available.

```sh
cmake -S . -B build -DROS_VERSION=0
cmake --build build --parallel 4
python3 test/python/native_regression.py build
for model in mrs1xxx lrs4xxx tim7xx; do
  REPLAY_MODEL=$model python3 test/python/native_regression.py build NativeRegression.test_cloud_callback || exit 1
done
```

The tests use local SOPAS replays. For deployments, also check timestamps, coordinate frames, field services and shutdown on the actual device. See the [validation report](retirement-report.md) for coverage and outstanding tests.
