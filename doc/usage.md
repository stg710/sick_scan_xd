# Usage

## Starting with a new SICK device

The SICK device is delivered with a standard IP address `192.168.0.1`. Devices like picoScan100, multiScan100, LRS4000 and RMS1/2000 can be accessed through a web browser: `http://192.168.0.1`. Make sure the Ethernet interface is part of the same subnet. The Ethernet setting can be changed on this page `http://192.168.0.1/#/configuration/ethernet`.

For other devices, please use SICK SOPAS ET for Windows. When the tool is started, a search is performed which lists all Ethernet based SICK devices available in the network.

## Change IP address

The IP address of the device can be changed with a customized launch file. The following launch sequence is an example:

```sh
ros2 run sick_scan_xd sick_generic_caller ./src/sick_scan_xd/launch/sick_new_ip.launch hostname:=192.168.0.1 new_IP:=192.168.0.100
```

The launch file restarts the lidar after the address change and stops the sick_scan_xd node. After a few seconds of boot time the device is reachable at the new IP address. The Python script is experimental. It is known that some Ethernet adapters are not fully supported. As a fallback you can always use the SOPAS ET software under Windows.

## Test connection (Linux)

To test the settings on Linux you can use netcat to check whether a TCP connection to the device can be established: `nc -z -v -w5 $SCANNERIPADDRESS 2112`. The connection should be successfully established.

```sh
@ubuntu:~S nc -z -v -w5 192.168.0.71 2112
Connection to 192.168.0.71 2112 port [tcp/*] succeeded!
```

Unlike a ping, the connection attempt to the host PC will fail.

```sh
@ubuntu: ~$ nc -z-v -w5 192.168.0.110 2112
nc: connect to 192.168.0.110 port 2112 (tcp) failed: Connection refused
```

## Running the driver

The sick_scan_xd driver can be started on the command line by `sick_generic_caller <launchfile> [hostname:=<ip-address>]`. The start process varies slightly depending on the target OS:

On native Linux without ROS, call

```sh
sick_generic_caller <launchfile>
```

On Linux with ROS 2, call

```sh
source ./install/setup.bash
ros2 run sick_scan_xd sick_generic_caller ./src/sick_scan_xd/launch/<launchfile>
```

On native Windows without ROS, call

```sh
sick_generic_caller <launchfile>
```

On Windows with ROS 2, call

```sh
call .\install\setup.bat
ros2 run sick_scan_xd sick_generic_caller ./src/sick_scan_xd/launch/<launchfile>
```

The launch file depends on the device:

| Device | Launch file |
| --- | --- |
| [picoScan120](products/multiscan_picoscan.md) | `sick_picoscan_120.launch` |
| [picoScan150](products/multiscan_picoscan.md) | `sick_picoscan.launch` |
| [multiScan100](products/multiscan_picoscan.md) | `sick_multiscan.launch` |
| [LRS4000](products/lrs4000.md) | `sick_lrs_4xxx.launch` |
| [LMS1000](products/lms1000_mrs1000.md) with firmware 1.x | `sick_lms_1xxx.launch` |
| [LMS1000](products/lms1000_mrs1000.md) with firmware 2.x | `sick_lms_1xxx_v2.launch` |
| [MRS1000](products/lms1000_mrs1000.md) | `sick_mrs_1xxx.launch` |
| [LMS4000](products/lms4000.md) | `sick_lms_4xxx.launch` |
| [LMS5xx](products/lms5xx.md) | `sick_lms_5xx.launch` |
| [RMS1000, RMS2000](products/rms.md) | `sick_rms_xxxx.launch` |
| [TiM, LMS1xx](products/tim_lms1xx.md) | `sick_tim_<type>.launch`, `sick_lms_1xx.launch` |

The picoScan and multiScan devices also require `udp_receiver_ip:=<ip-address>`, the IP address of the computer running sick_generic_caller.

Common command is `hostname:=<ip-address>` to connect to a sensor with a given IP address. Default value is always the factory default IP address of the device. Further (common and device specific) options can be set via launch file, see [Parameters](#parameters) and configure the settings in the launch file corresponding to the device type.

On ROS 2 you can launch sick_generic_caller by python launch files, too. Use

```sh
ros2 launch sick_scan_xd <name>.launch.py <param>:=<value>
```

E.g. for picoScan150: `ros2 launch sick_scan_xd sick_picoscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100`. The launch.py-files on ROS 2 passes the corresponding launch file to the driver: [sick_picoscan.launch.py](../launch/sick_picoscan.launch.py) gives an example for picoScan150. Parameter can be overwritten:

* either by command line, e.g. `ros2 launch sick_scan_xd sick_picoscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100`,
* or by passing additional arguments in the launch.py-file, e.g. `node = Node(package='sick_scan_xd', executable='sick_generic_caller', arguments=[launch_file_path, 'hostname:=192.168.0.1', 'udp_receiver_ip:=192.168.0.100'])`

## Starting device with specific IP address

To start the device with a specific IP address, option `hostname:=<ip-address>` can be used.
The hostname is the IP address of the device, e.g. for a picoScan150 with the IP address `192.168.0.71`:

```sh
sick_generic_caller sick_picoscan.launch hostname:=192.168.0.71 udp_receiver_ip:=192.168.0.100                         # Linux native
ros2 run sick_scan_xd sick_generic_caller sick_picoscan.launch hostname:=192.168.0.71 udp_receiver_ip:=192.168.0.100   # Linux ROS 2
sick_generic_caller sick_picoscan.launch hostname:=192.168.0.71 udp_receiver_ip:=192.168.0.100                         # Windows native
ros2 run sick_scan_xd sick_generic_caller sick_picoscan.launch hostname:=192.168.0.71 udp_receiver_ip:=192.168.0.100   # Windows ROS 2
```

## Start multiple devices / nodes

Multiple nodes can be started to support multiple devices. In this case, multiple instances of sick_scan_xd have to be started, each node with different name and topic.

ROS 2 example to run two LMS5xx devices with IP address `192.168.0.1` and `192.168.0.2`:

```sh
ros2 run sick_scan_xd sick_generic_caller ./src/sick_scan_xd/launch/sick_lms_5xx.launch nodename:=sick_lms_5xx_1 hostname:=192.168.0.1 cloud_topic:=cloud_1 &
ros2 run sick_scan_xd sick_generic_caller ./src/sick_scan_xd/launch/sick_lms_5xx.launch nodename:=sick_lms_5xx_2 hostname:=192.168.0.2 cloud_topic:=cloud_2 &
```

To support multiple sensors, sick_scan_xd has to be started multiple times, with one sick_scan_xd-node for each sensor. By default, each sick_scan_xd-node connects to "192.168.0.1" and publishes its point cloud on topic "cloud". Therefore both the node name, the IP address of the sensor and the point cloud topic have to be configured differently for each node. Node name, IP address and point cloud topic can be configured in the launch file or by command line argument:
Topic, nodename and IP configuration in a launch file (example for LMS5xx):

```xml
    <launch>
        <arg name="nodename" default="sick_lms_5xx"/>
        <arg name="hostname" default="192.168.0.1"/>
        <arg name="cloud_topic" default="cloud"/>
        <node name="$(arg nodename)" pkg="sick_scan_xd" type="sick_generic_caller" respawn="false" output="screen">
            <param name="scanner_type" type="string" value="sick_lms_5xx"/>
            <param name="nodename" type="string" value="$(arg nodename)"/>
            <param name="hostname" type="string" value="$(arg hostname)"/>
            <param name="cloud_topic" type="string" value="$(arg cloud_topic)"/>
```

Topic, node name and IP configuration by command line (ROS 2 example for LMS5xx):

```sh
ros2 run sick_scan_xd sick_generic_caller ./src/sick_scan_xd/launch/sick_lms_5xx.launch nodename:=sick_lms_5xx_1 hostname:=192.168.0.1 cloud_topic:=cloud_1
ros2 run sick_scan_xd sick_generic_caller ./src/sick_scan_xd/launch/sick_lms_5xx.launch nodename:=sick_lms_5xx_2 hostname:=192.168.0.2 cloud_topic:=cloud_2
```

The script [run_linux_ros2_simu_lms5xx.bash](../test/scripts/run_linux_ros2_simu_lms5xx.bash) shows a complete example with emulation of two LMS5xx sensors and two sick_scan_xd nodes running concurrently using different nodenames and topics.

To run two multiScan100 or picoScan100 devices simultaneously, each sick_scan_xd node must be configured with different lidar IP addresses and UDP ports, different node names, different ROS topics and frame ids for each point cloud. Therefore the following launch file parameter should be overwritten by individual settings for each lidar:

* `hostname`: e.g. "192.168.0.190" and "192.168.0.98"
* `nodename`: e.g. sick_picoscan0" and "sick_picoscan1"
* `publish_frame_id`: e.g. "world0" and "world1"
* `publish_laserscan_segment_topic`: e.g. "scan0_segment" and "scan1_segment"
* `publish_laserscan_fullframe_topic`: e.g. "scan0_fullframe" and "scan1_fullframe"
* `imu_topic`: e.g. "imu0" and "imu1"
* `udp_port`: e.g. "56661" and "56662"
* `imu_udp_port`: e.g. "7503" and "7504"
* individual topics and frame ids for each customized point cloud, e.g.

  * replace all "topic=/cloud_" by "topic=/cloud0_" resp. "topic=/cloud1_"
  * replace all "frameid=world" by "frameid=world0" resp. "frameid=world1"

It is recommended to first verify the launch file configurations separately for each picoScan100 before running them simultaneously.
For picoScan100 and multiScan100, parameter udp_receiver_ip must be set to the IP address of the PC running sick_scan_xd. It is recommend to use IP addresses in the same subnet.

> [!NOTE]
> The sick_scan_xd API does not support running multiple lidars simultaneously in a single process. Currently the sick_scan_xd API does not support the single or multi-threaded use of 2 or more lidars in one process, since the sick_scan_xd library is not guaranteed to be thread-safe. To run multiple lidars simultaneously, we recommend using ROS or running sick_scan_xd in multiple and separate processes, so that each process serves one sensor.

## ROS 2 Lifecycle Node Support

### Overview

The sick_scan_xd driver provides optional ROS 2 Lifecycle Node support for advanced state management and controlled initialization/shutdown sequences. This feature is particularly useful for:

* **System Integration**: Coordinate scanner startup with other lifecycle-managed nodes
* **Fault Tolerance**: Implement graceful error recovery and state transitions
* **Deterministic Behavior**: Control exactly when the scanner starts and stops publishing data

Lifecycle support is **optional** and **opt-in**. The driver defaults to standard ROS 2 node behavior for backward compatibility.

---

### Quick Start

#### Standard Mode (Default)

```bash
# Standard autostart mode - scanner starts immediately
ros2 launch sick_scan_xd sick_picoscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100
```

The scanner automatically initializes, connects, and starts publishing data.

#### Lifecycle Mode

```bash
# Lifecycle mode - scanner waits for state transitions
ros2 launch sick_scan_xd sick_picoscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100 lifecycle_managed_node:=true
```

The scanner starts in the **Unconfigured** state and waits for lifecycle commands.

#### Transition to Active State

```bash
# Configure the node (load parameters, establish connection)
ros2 lifecycle set /sick_scan configure

# Activate the node (start data acquisition and publishing)
ros2 lifecycle set /sick_scan activate
```

### Understanding Lifecycle States

The ROS 2 Lifecycle Node follows a standardized state machine with four primary states.

For the official ROS 2 lifecycle state machine diagram and detailed explanation, see:

* [ROS 2 Lifecycle Design Document](https://design.ros2.org/articles/node_lifecycle.html)
* [ROS 2 Lifecycle Demonstration](https://docs.ros.org/en/rolling/p/lifecycle/)

#### State Diagram

```text
┌─────────────────┐
│  Unconfigured   │  ← Initial state, no resources allocated
└────────┬────────┘
         │ configure
         ▼
┌─────────────────┐
│    Inactive     │  ← Parameters loaded, ready for activation
└────────┬────────┘
         │ activate
         ▼
┌─────────────────┐
│     Active      │  ← Scanner running, data being published
└────────┬────────┘
         │ deactivate
         ▼
┌─────────────────┐
│    Inactive     │  ← Publishing stopped, connection maintained
└────────┬────────┘
         │ cleanup
         ▼
┌─────────────────┐
│  Unconfigured   │  ← Resources released, ready to reconfigure
└─────────────────┘

Additional transitions:
- shutdown: From any state → Finalized (emergency stop)
- error handling: Automatic transition to appropriate error state
```

#### State Descriptions

| State | Description | Resources | Publishing |
| --- | --- | --- | --- |
| **Unconfigured** | Initial state, no initialization | None | No |
| **Inactive** | Configured but not active | Parameters loaded, ready for connection | No |
| **Active** | Fully operational | All resources active | Yes |
| **Finalized** | Shutdown complete | All released | No |

---

### Enabling Lifecycle Mode

#### Command Line Method (Recommended)

The simplest way is to pass the argument when launching:

```bash
ros2 launch sick_scan_xd sick_picoscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100 lifecycle_managed_node:=true
```

This works with **any existing launch file** without modification.

Examples with Different Lidars

```bash
# picoScan100
ros2 launch sick_scan_xd sick_picoscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100 lifecycle_managed_node:=true

# multiScan100
ros2 launch sick_scan_xd sick_multiscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100 lifecycle_managed_node:=true

# LMS5xx
ros2 launch sick_scan_xd sick_lms_5xx.launch.py hostname:=192.168.0.1 lifecycle_managed_node:=true
```

### State Transitions

#### Configure (Unconfigured → Inactive)

The **configure** transition prepares the driver for operation without starting communication with the scanner.

Actions performed:

* Synchronize parameters from the lifecycle node to the internal driver
* Validate the scanner configuration
* Prepare the internal driver for hardware communication

> **Note**
>
> The hardware connection (TCP/UDP) is **not** established during this step.
> The connection is opened during the subsequent **activate** transition.

Command:

```bash
ros2 lifecycle set /sick_scan configure
```

---

#### Activate (Inactive → Active)

The **activate** transition starts normal scanner operation.

Actions performed:

* Establish the hardware connection
* Initialize the scanner
* Start data acquisition
* Enable all publishers

Command:

```bash
ros2 lifecycle set /sick_scan activate
```

Verify:

```bash
ros2 topic echo /scan
```

---

#### Deactivate (Active → Inactive)

The **deactivate** transition stops data publication while keeping the scanner connection alive.

Actions performed:

* Stop publishing sensor data
* Keep the hardware connection established

Command:

```bash
ros2 lifecycle set /sick_scan deactivate
```

---

#### Cleanup (Inactive → Unconfigured)

The **cleanup** transition releases all allocated resources and returns the node to its initial state.

Actions performed:

* Stop all scanner threads gracefully
* Close the hardware connection (TCP/UDP)
* Release all allocated resources
* Return to the **Unconfigured** state

> **Important**
>
> For **multiScan100** and **picoScan100**, this transition includes an enhanced shutdown sequence that prevents thread deadlocks during cleanup. Background threads (including the MsgPack exporter) are now signaled to terminate before they are joined, ensuring a reliable and deterministic shutdown.

Command:

```bash
ros2 lifecycle set /sick_scan cleanup
```

---

### Supported Devices

Lifecycle mode works with **all** sick_scan_xd compatible devices:

* **2D LiDAR**: TiM series, LMS series
* **3D LiDAR**: multiScan100, picoScan100, MRS1000, LRS4000
* **RADAR**: RMS series

---

### Command Reference

```bash

# Check current state
ros2 lifecycle get /sick_scan

# List available transitions
ros2 lifecycle list /sick_scan

# Monitor state changes
ros2 topic echo /sick_scan/transition_event

# Full lifecycle sequence
ros2 lifecycle set /sick_scan configure
ros2 lifecycle set /sick_scan activate
ros2 lifecycle set /sick_scan deactivate
ros2 lifecycle set /sick_scan cleanup
```

---

### Additional Resources

* [ROS 2 Lifecycle Design](https://design.ros2.org/articles/node_lifecycle.html)

## Parameters

For the launch file settings and the tag/values pairs the following keywords are supported:

| Parameter | Description | Default value |
| --- | --- | --- |
| `scanner_type` | Name of the used device and used to differentiate between the device properties within the software code. | |
| `min_ang` | Start scan angle in `rad` | -2.3998277 |
| `max_ang` | End scan angle in `rad` | +2.3998277 |
| `use_binary_protocol` | Switch between SOPAS Binary and SOPAS ASCII protocol | |
| `intensity` | Enable or disable transport of intensity values | |
| `intensity_resolution_16bit` | Switch between 8Bit (false) and 16Bit (true) | false (do not change) |
| `hostname` | IP address of device | 192.168.0.1 |
| `port` | IP port of the device (default: 2112) | 2112 (do not change) |
| `timelimit` | Time limit in `sec` | 5 (do not change) |
| `min_intensity` | End scan angle in `rad` | |
| `frame_id` | Frame id used for the published data | |
| `cloud_topic` | Topic name of the published pointcloud2 data | |

Tag/value pairs of the command line overwrite settings in the launch file.
The use of the parameters can be looked up in the launch files. This is also recommended as a starting point.

More device specific parameters:

* **Timestamps**: If parameter`sw_pll_only_publish` is true (default), an internal Software PLL is used to sync the scan generation timestamps to system timestamps. See [Timestamps and synchronization (Software PLL)](#timestamps-and-synchronization-software-pll) for details.
* **Angle correction**: MRS1000 lidars transmit accurate azimuth angles for each scan point. Therefore, the stride (angle increment) of the MRS1000 azimuth angles in polar and cartesian point clouds is not exactly constant. Since laserscan messages assume a constant angle increment, scan points in point cloud and laserscan messages have slightly different azimuth angles.
* **Field monitoring**: The **LMS5xx** family has [extended settings for field monitoring](products/lms5xx.md#field-evaluation-information).
* **Coordinate transform**: An optional coordinate transform can be applied to the point cloud. See [coordinate transforms](#coordinate-transforms) for details.
* **Radar devices**: For radar devices (RMS1000/RMS2000), radar raw targets or radar objects or both can be tracked and transmitted. You can activate parameter transmit_raw_targets, transmit_objects or both in the launch file:

   ```xml
   <param name="transmit_raw_targets" type="bool" value="false"/>
   <param name="transmit_objects" type="bool" value="true"/>
   ```

   By default, radar objects are tracked.

## ROS services

On ROS 2, services can be used to send COLA commands to the sensor. This can be very helpful for diagnosis, e.g. by querying the device status or its id.

Use the following examples to run a cola command on ROS 2:

```sh
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sMN IsSystemReady'}"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sRN SCdevicestate'}"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sEN LIDinputstate 1'}"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sEN LIDoutputstate 1'}"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sMN LMCstartmeas'}"
ros2 service call /SCdevicestate sick_scan_xd/srv/SCdevicestateSrv "{}" # query device state
ros2 service call /SCreboot sick_scan_xd/srv/SCrebootSrv "{}"           # execute a software reset on the device
ros2 service call /SCsoftreset sick_scan_xd/srv/SCsoftresetSrv "{}"     # save current parameter and shut down device
```

Use ROS service `SickScanExit` to stop the device and driver:

```sh
ros2 service call /SickScanExit sick_scan_xd/srv/SickScanExitSrv "{}" # stop device and driver on ROS 2
```

> [!NOTE]
>
> * The COLA commands are sensor specific. See the user manual and telegram listing for further details.
> * ROS services require installation of ROS 2, i.e. services for Cola commands are currently not supported on native Linux or native Windows.
> * ROS service "ColaMsg" should only be used for diagnosis. It is not recommended to change the lidar settings while the driver is running. Otherwise the driver settings can become different or inconsistent to the lidar settings. Restart the driver after changing lidar settings by SOAPS ET or SOPAS commands.
> * Some SOPAS commands like `sMN SetAccessMode 3 F4724744` stop the current measurement. In this case, the driver restarts after a timeout (5 seconds by default). To process those SOPAS commands without restart, you can
>   * send `sMN LMCstartmeas` and `sMN Run` to switch again into measurement mode within the timeout, or
>   * increase the driver timeout `read_timeout_millisec_default` in the launch file.

Additional services can be available for specific lidars. Service "GetContaminationResult" is e.g. available for MRS1000, LMS1000, multiScan100 and picoScan100:

```sh
# ROS 2 example for service GetContaminationResult (LMS1000)
ros2 service call /GetContaminationResult sick_scan_xd/srv/GetContaminationResultSrv "{}"
```

Service "GetContaminationData" is supported for LRS4000:

```sh
# ROS 2 example for service GetContaminationData (LRS4000 only)
ros2 service call /GetContaminationData sick_scan_xd/srv/GetContaminationDataSrv "{}"
```

### Cola commands

Cola commands can be sent for diagnosis and development using the ROS service ColaMsg. This service is implemented in sick_scan_xd and started by

```xml
<param name="start_services" type="bool" value="True"/>
```

in the launch file [sick_lms_5xx.launch](../launch/sick_lms_5xx.launch). The ROS service sends the given cola command to the lidar and returns its response.

Example for cola command `"sRN SCdevicestate"` and response `"sRA SCdevicestate \\x00"` with error status 0 (no error):

```xml
ros2 service call /sick_lms_5xx/ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sRN SCdevicestate'}"
response: "sRA SCdevicestate \\x00"
```

## ROS 2 example for messages and services

This example "ros2_example_application" contains a tiny ROS 2 example. It shows how to use sick_scan_xd messages and services in a ROS 2 application on Linux. Run the following steps to build sick_scan_xd:

1. Clone the repository parallel to your application folder. For this example we assume that a folder `workspace/src` exists, including a ROS 2 application that will use sick_scan_xd services and messages.

   ```sh
   pushd ./workspace/src
   git clone https://github.com/SICKAG/sick_scan_xd.git
   popd
   ```

2. As an example, we copy folder `workspace/src/sick_scan_xd/examples/ros2_example_application` to `workspace/src/ros2_example_application`. Folder `workspace/src/ros2_example_application` contains our ROS 2 example application. It is just a tiny example, which integrates and uses some sick_scan_xd messages and services. Please feel free to use this example as a starting point for a sick_scan_xd integration into your own ROS 2 project.

   ```sh
   cp -rf workspace/src/sick_scan_xd/examples/ros2_example_application workspace/src/ros2_example_application
   ```

   After this step, folder `workspace/src` should have the following 2 sub folders:

   ```sh
   workspace/src/sick_scan_xd
   workspace/src/ros2_example_application
   ```

3. Build sick_scan_xd as described in [Build on Linux ROS 2](installation.md#ros-2-on-linux):

   ```sh
   cd workspace
   source /opt/ros/$ROS_DISTRO/setup.bash # replace $ROS_DISTRO by your ros distro
   colcon build --packages-select sick_scan_xd --cmake-args " -DROS_VERSION=2" --event-handlers console_direct+
   source ./install/setup.bash
   ```

4. Build the ROS 2 example application:

   ```sh
   colcon build --packages-select sick_scan_ros2_example --event-handlers console_direct+
   ```

    > [!NOTE]
    > ROS 2 package `sick_scan_ros2_example` uses sick_scan_xd messages and services. File [package.xml](../package.xml) contains the following dependency to package sick_scan_xd:

   ```sh
   <depend>sick_scan_xd</depend>
   ```

   File [CMakeLists.txt](../CMakeLists.txt) contains the following dependencies to package sick_scan_xd:

   ```sh
   find_package(sick_scan_xd REQUIRED)
   ament_target_dependencies(
        sick_scan_ros2_example
        "rclcpp"
        "sensor_msgs"
        "std_msgs"
        "sick_scan_xd"
   )
   ```

   Please include these dependencies in your own ROS 2 project.

   File [sick_scan_ros2_example.cpp](../examples/ros2_example_application/src/sick_scan_ros2_example.cpp) shows how to include and use sick_scan_xd messages and services. Please feel free to use this example as a starting point for a sick_scan_xd integration into your own ROS2 project.

After successful build, the executable `sick_scan_ros2_example` has been generated in the install folder `workspace/install/sick_scan_ros2_example/lib/sick_scan_ros2_example`. Run the following steps to test `sick_scan_ros2_example`:

1. Connect a lidar and run the sick_scan_xd driver `sick_generic_caller`:

   ```sh
   cd workspace
   source ./install/setup.bash
   ros2 run sick_scan_xd sick_generic_caller ./src/sick_scan_xd/launch/<launchfile>
   ```

   See [Running the driver](#running-the-driver) for details.
2. Run `sick_scan_ros2_example`:

  ```sh
  ros2 run sick_scan_ros2_example sick_scan_ros2_example --ros-args -p topics:=sick_lms_5xx
  ```

  > [!NOTE]
  > Depending on your lidar, sick_scan_xd messages are published on different topics. Use parameter topics, e.g. `topics:=sick_lms_5xx` for an LMS5xx lidar. If in doubt, list all sick_scan_xd topics and services by `ros2 topic list` and `ros2 service list`.

## SOPAS mode

This driver supports both COLA-B (binary) and COLA-A (ASCII) communication with the  device. Binary mode is activated by default, since this mode generates less network traffic and enables more compatibility to all devices.
If the communication mode set in the device memory is different from that used by the driver, the device's communication mode is changed. This requires a restart of the TCP-IP connection, which can extend the start time by up to 30 seconds.

There are two ways to prevent this:

1. Recommended:
   * Set the communication mode with the SOPAS ET software to binary and save this setting in the device's EEPROM.
   * Set "use_binary_protocol" to default value "true".
2. Use the parameter "use_binary_protocol" to overwrite the default settings of the driver.

## Example startup sequence

The following protocol shows the typical start sequence when starting a SICK device. The MRS1000 is shown here as an example. However, the startup sequence is generally similar for all devices.

```sh
ros2 launch sick_scan_xd sick_mrs_1xxx.launch.py hostname:=192.168.0.1
```

## Timestamps and synchronization (Software PLL)

Often there is a requirement that the time stamp of the measurements should be calculated for each individual shot. This article explains some background information about the determination of these time stamps. Here the statements refer to the LMS511. However, they can be transferred to other lidars using the same logic.

![lms511_scan.png](lms511_scan.png)

The lidar sends a pulsed beam onto a rotating mirror. Since the speed of rotation is relatively low, this mirror serves as transmitter and receiver. The direction of rotation can be seen in the drawing.

25 scans per second means that the mirror makes 25 360° rounds per second. The actual laser unit is only active during the 190°. Therefore the so-called duty cycle is 190/360. The rotation is not accelerated, so that the lidar arrives at the same angular direction again after 40 ms (1/25). From the angular distance from shot to shot you can calculate the pulse rate of the laser. For example, if the angular difference from shot to shot is 0.1 degree, the so-called shot rate would be: 360/0.1 * 25 shots/second.

A scan means the group of all shots during one revolution. Just imagine the lidar as a lighthouse that rotates evenly and measures the distance values over time of flight in a certain sector (here 190°) with the above mentioned shot rate. Also you find some background material in the documentation of SICK.In the transmission protocol of the lidar two points in time are given in so-called ticks (resolution in microseconds):

1. Start of the scans in ticks
2. Start of IP data transfer from lidar to PC in ticks

It is assumed that the transfer between lidar and PC is near latency-free.
The software PLL generates an assignment between the tick of the IP data transmission and the system time of the PC via an estimated line mapping. On the basis of this straight line equation, the start of the scan is then calculated relative to the system time. This generation time stamp is the time of the first shot of the scan. This timestamp is assigned to the point cloud timestamp. From there, the rotation speed and the angular distance from shot to shot can be used to approximately calculate the time for each shot.

A software pll is used to convert LiDAR timestamps in ticks to the ROS system time.Many sensor devices, e.g. lidar devices, provide sensor data with timestamps. These timestamps can be synchronized with the current system time by additional hardware, e.g. by GPS. But without specialized hardware, sensor timestamps and system time is normally un-synchronized. Sensor timestamps are often quite accurate, but have a different time base and a bias to the system time or to other sensor clocks. This difference is estimated and compensated by this Software PLL.

The device has an internal time base of microseconds since system startup. Against this "tick" time base all time stamps are made in the device. When sending messages from the device, two time stamps are added:

1. scan generation ticks --> timestamp at the time of the first shot
2. scan transmission ticks --> time stamp for the transmission of the data

When data packets are received, they are timestamped by the driver against the system time in ros::time format.

![timing_syn.png](timing_sync.png)

The relationship between system time and ticks is then derived from the time stamps and kept synchronous.The time required for the transmission of data over the network is assumed to be short and constant and is therefore neglected. The function of the algorithms is shown.

![sequence_time_pll.png](sequence_time_pll.png)

To compensate the different time base and bias between sensor and system clock, the system time when receiving sensor data is gathered together with the sensor timestamp. While the system time is often measured in seconds resp. nanoseconds, the sensor timestamp is normally received in clock ticks. SoftwarePLL estimates the correlation between system time in nanoseconds and sensor ticks, and computes a corrected time from ticks. This way you know at which time stamp the data have been measured by your sensor.

SoftwarePLL is a generic module and independent from specific sensor types. It just uses the system timestamps and ticks, estimates their correlation and predicts the time from sensor ticks.SoftwarePLL computes a linear regression between ticks and system timestamps. The system time is measured immediately after receiving new sensor data, while sensor ticks represent the sensor clock at the time of measurement. Thus we have three different times for each measurement

* The time when the system receives the sensor data (receive time t_rec), measured in seconds resp. nanoseconds.
* The sensor ticks (or just ticks) at the time of the measurement. These ticks are contained in the sensor data and
received later by the system.
* The time of the measurement (measurement time t_mea). We don't know this time yet, but we estimate it from both the ticks
and their receive time t_rec using the SoftwarePLL.

During initialization, ticks and system timestamps are stored in fifo buffer (first-in, first-out). After initialization,
typically after N=7 measurements, a regression line is computed, i.e. the slope `m` (gradient) of a function
`f(ticks) = m  ticks + c` is estimated from ticks `x(i)` and timestamps `y(i)` by a linear regression
`m = (N  sum(x(i)  y(i)) - sum(x(i))  sum(y(i)))  (N  sum(x(i)  x(i)) - sum(x(i))sum(x(i)))` with `0 = i  N` and
unbiased values `x(i) = tick(i) - tick(0)`, `y(i) = t_rec(i) - t_rec(0)`.

![pll_regression.png](pll_regression.png)

The estimated system time `t_esti(i)` of a measurement can be computed from its sensor tick by `t_esti(i) = m  (ticks(i) - ticks(0)) + t_rec(0)`.
If the difference between estimated times `t_esti(i)` and the measured system timestamps `t_rec(i)` is small (typically
less than 100 milliseconds), the estimation can be considered to be valid. With a valid estimation of `m`, we can
get a corrected timestamp for new measurements by applying function `SoftwarePLLGetCorrectedTimeStamp`, which returns
the estimated system time of a measurement `t_esti  = m  (ticks - ticks(0)) + t_rec(0)`.

If the estimation is not valid (i.e. the difference between estimated times and measured system timestamps in the buffer is
significant), we can't estimate system timestamps from sensor ticks. If this happens more than a given number of times
after initialization (typically 20 times), the fifo is reset and a new initialization is done.

Use the following code snippet as an example:

```cpp
#include softwarePLL.h

// Create an instance of SoftwarePLL
SoftwarePLL& software_pll = SoftwarePLLInstance(Sensor1);

// Get system time t_rec in seconds and nanoseconds when receiving sensor data
rosTime t_rec = rosTimenow();
uint32_t sec = t_rec.nsec;
uint32_t nanosec = t_rec.nsec;

// Get sensor ticks from sensor data
uint32_t ticks = scanner_msg.ticks;

// Update SoftwarePLL
software_pll.UpdatePLL(sec, nanosec, ticks);

// Get corrected timestamp (time of measurement from ticks)
software_pll.GetCorrectedTimeStamp(sec, nanosec, ticks);
```

Due to their construction the **MRS1000** devices generate different layers at the same time which are output sequentially by the device firmware. In order to ensure that only point cloud messages that follow one another in time are sent, buffering can be activated in the driver.
![scannbuffering.png](scannbuffering.png)

## Coordinate transforms

Different lidars use different coordinate systems. sick_scan_xd transforms all points of the published  point clouds to the ROS coordinate system, independent of the lidar. The following figure shows the commonly used coordinate systems:

![3d_coordinate_system_comp.png](3d_coordinate_system_comp.png)

An additional coordinate transform can be applied to the pointcloud. This optional transform can be used to transform the  point clouds into a user defined coordinate system. If the lidar is e.g. mounted on a vehicle, the  point clouds can be transformed into a vehicle coordinates.

An additional coordinate transform can be configured by a 6D pose (x, y, z, roll, pitch, yaw) with a translational part (x, y, z) in `m` and a rotational part (roll, pitch, yaw) in `rad`.If configured, it will transform the point cloud from its "cloud" coordinates into user defined "world" coordinate system: `T[world,cloud] with P_world = T[world,cloud] * P_cloud` (parent: world, child: cloud). The final rotation is defined by: `Rotation = Rot[yaw] * Rot[pitch] * Rot[roll]` with roll = rotation about x-axis, pitch = rotation about y-axis and yaw = rotation about z-axis.

An additional transform can be configured in the launch file, e.g.

```xml
<!-- Apply an additional transform to the cartesian pointcloud, default: "0,0,0,0,0,0" (i.e. no transform) -->
<!-- > **_NOTE:_** add_transform_xyz_rpy is specified by 6D pose x, y, z, roll, pitch, yaw in [m] resp. [rad] -->
<!-- It transforms a 3D point in cloud coordinates to 3D point in user defined world coordinates: -->
<!-- add_transform_xyz_rpy := T[world,cloud] with parent "world" and child "cloud", i.e. P_world = T[world,cloud] * P_cloud -->
<param name="add_transform_xyz_rpy" type="string" value="0,0,0,0,0,0" />
```

Default value is `"0,0,0,0,0,0"`, i.e. no additional transform will be applied. The additional transform applies to cartesian lidar point clouds and visualization marker (fields). It is **NOT** applied to polar point clouds, radarscans or other messages. Note that sick_scan_xd configures an additional transform using (x, y, z, roll, pitch, yaw). In contrast, the ROS static_transform_publisher uses command line arguments in order x, y, z, yaw, pitch, roll.

Example using ROS static_transform_publisher with x=0, y=0, z=0, roll=15, pitch=-10, yaw=5 `deg`:

```sh
# static_transform_publisher
# rot_x = 5 deg: 0.0872665, rot_y = -10 deg: -0.1745329, rot_z = 15 deg: 0.2617994
ros2 run tf2_ros static_transform_publisher --x 0 --y 0 --z 0 --yaw 0.2617994 --pitch -0.1745329 --roll 0.0872665 parent_frame child_frame
ros2 run tf2_ros tf2_echo parent_frame child_frame
```

File [trafo_example.py](sick_scan_api/trafo_example.py) demonstrates how a transform can be computed.

For upside down mounted devices, the point cloud can be rotated by 180 deg about the x axis (180 deg roll angle). This additional rotation is configured in the launch file using parameter `add_transform_xyz_rpy` with value `"0,0,0,3.141592,0,0"`.

ROS message type `LaserScan` messages represent scan data for single layer lidars in a compact form. sick_scan_xd publishes LaserScan messages for the zero degree layer, which can be used e.g. for 2D-SLAM. For multi-layer lidars like the multiScan136, the LaserScan messages have different frame ids for each layer (the frame id is "\<frame\>_\<layer_id\>"). Note that the LaserScan messages represent the scan data for different layers without a projection to a 2D plane, i.e. except for the 0 degree layer, the elevation angle of the layer must be applied additionally.

To avoid layer dependent evaluation of LaserScan messages, it is recommended to use the 3D PointCloud2 messages. RTAB-Map can be used for 3D-SLAM, see [RTAB-Map support](#rtab-map-support) for an example using a multiScan100 lidar.

## IMU support (LRS4000 and MRS1000)

Devices of the **LRS4000** and **MRS1000** series are available with an optionally built-in IMU.For the IMU support of **multiScan100** and **picoScan100** refer to the device specific section.

By setting the following config parameter in the launch file, the output of [imu messages](https://docs.ros2.org/latest/api/sensor_msgs/msg/Imu.html) can be enabled with a compatible device. Currently the messages are published in the /imu Topic.

```xml
<param name="imu_enable" type="bool" value="True" />
<param name="imu_topic" type="string" value="imu"/>
<param name="imu_frame_id" type="string" value="imu_link"/>
```

The IMU Messages contain covariance matrices, these are currently determined from empirical values and are not measured specifically for each device.
The device provides additional information (tick timestamp and confidence) to the Imu messages these can be activated by activating the [SickImu messages](../msg/SickImu.msg).

IMU messages are only supported in SOPAS binary mode. Due to the high data rate of the IMU messages (100 Hz and more) while sending the standard messages at the same time, the ASCII mode is not supported. Please set the device to binary mode if you are using the IMU.

## Encoder support

If the device is mounted for mobile use or if the objects to be measured are in motion,the application will usually also need position data to further process the measured values. Encoders can be connected for this purpose. The encoder data is then available with the other measured values in a single scan and at the same interface. A volume,for example, can be calculated by evaluating the measurement data. The input frequency of the encoder signal must not exceed 50 kHz.The following encoders with push-pull output stage can be used:

1. Single-channel, only connected at encoder A, no direction detection.
2. Dual-channel (phase), connected at encoder A and encoder B; the pulses have a phase shift of 90°, making direction detection possible. By definition, during for‐ward motion (CW = clockwise) phase A precedes phase B; conversely, during reverse motion (CCW = counterclockwise) edge A rises before edge B.
3. Dual-channel (level), connected at encoder A and encoder B; the pulses are at encoder A; at encoder B, the direction is indicated by level 0 or level 1 (rarely).

![LMS4000 encoder connection](lms4xxx_encoder_connection.png "LMS4000 encoder connection")

See also [LMS4000 Manual](https://cdn.sick.com/media/docs/0/90/790/Operating_instructions_LMS4000_2D_LiDAR_sensors_en_IM0079790.PDF)

Example circuit to trigger encoder ticks: Whenever the switch is closed a potential of 24 V is applied to the encoder input A in mode (01 single-channel) this leads to an increase of the count by 1.

![encoder trigger](circuit.png "encoder trigger")

If the parameter `encoder_mode` is set to 1-4 in the launch file, the encoder is activated in the device in the corresponding mode (see list above).

The following encoder modes can be configured in the launch file or by commandline parameter:

* `encoder_mode:=-1`: Default value, i.e. encoder configuration not set
* `encoder_mode:=0`: Encoder off (supported by LMS5xx, LMS4000, LRS4000)
* `encoder_mode:=1`: Single increment (supported by LMS5xx, LMS4000, LRS4000)
* `encoder_mode:=2`: Direction recognition phase (supported by LMS5xx, LMS4000, LRS4000)
* `encoder_mode:=3`: Direction recognition level (supported by LMS5xx, LMS4000, LRS4000)
* `encoder_mode:=4`: Fixed increment speed/ticks (supported by LMS4000 only)

Encoder messages are published on topic `/encoder` synchronously to the point cloud messages. They contain a timestamp and the encoder value, e.g.:

```yaml
foo@bar:~$ros2 topic echo /encoder
header:
  seq: 20700
  stamp:
    secs: 1570722972
    nsecs:  28866142
  frame_id: "Encoder"
enc_count: 836
---
header:
  seq: 20701
  stamp:
    secs: 1570722972
    nsecs:  30598181
  frame_id: "Encoder"
enc_count: 836
---
header:
  seq: 20702
  stamp:
    secs: 1570722972
    nsecs:  32138020
  frame_id: "Encoder"
enc_count: 836
```

![Encoder data in SOPAS datagram](Encoder_data.png "Encoder data in SOPAS datagram")

![Set encoder config](set_encoder_settings.png "Set encoder config")

## Combination of devices

### multiScan100 and picoScan100

The following example shows a multiScan100 and a picoScan100 device running simultaneously. The IP address of the multiScan100 is `192.168.0.1` (default), the IP address of the picoScan100 has been set to `192.168.0.2`. The Linux-PC running sick_scan_xd uses IP address `192.168.0.100`.
`fping -a -q -g 192.168.0.0/24` shows all available devices in subnet `192.168.0.x`:

| **device** | **IP** |
| --- | --- |
| 192.168.0.1 | multiScan100 |
| 192.168.0.2 | picoScan100 |
| 192.168.0.100 | Linux-PC |

Open 192.168.0.1 and 192.168.0.2 in a browser to view the network settings with SOPASair:

![multiple_lidars_02.png](screenshots/multiple_lidars_02.png)

The frame ids and ROS topics of both lidars should be configured differently. Copy both launch files (sick_multiscan.launch and sick_picoscan.launch in this example) e.g. to lidar1.launch and lidar2.launch and replace ROS topics and frame ids, e.g.

* replace all "topic=/cloud_" by "topic=/cloud1_" in lidar1.launch
* replace all "topic=/cloud_" by "topic=/cloud2_" in lidar2.launch
* replace all "frameid=world" by "frameid=world1" in lidar1.launch
* replace all "frameid=world" by "frameid=world2" in lidar2.launch

![multiple_lidars_03.png](screenshots/multiple_lidars_03.png)

![multiple_lidars_04.png](screenshots/multiple_lidars_04.png)

Launch sick_scan_xd twice with two different launch files, IP addresses, node names, UDP ports, topic and frame ids.

Example:

```sh
ros2 launch sick_scan_xd lidar1.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100 nodename:=lidar1 udp_port:=2115 imu_udp_port:=7503 publish_frame_id:=world1 publish_laserscan_segment_topic:=scan1_segment publish_laserscan_fullframe_topic:=scan1_fullframe imu_topic:=imu1 &
```

```sh
ros2 launch sick_scan_xd lidar2.launch.py hostname:=192.168.0.2 udp_receiver_ip:=192.168.0.100 nodename:=lidar2 udp_port:=2116 imu_udp_port:=7504 publish_frame_id:=world2 publish_laserscan_segment_topic:=scan2_segment publish_laserscan_fullframe_topic:=scan2_fullframe imu_topic:=imu2 &
```

Rviz shows the point clouds of both lidars running simultaneously, with frame id `world1` for lidar1 (multiScan) and frame id `world2` for lidar2 (picoScan100):

![multiple_lidars_05.png](screenshots/multiple_lidars_05.png)

![multiple_lidars_06.png](screenshots/multiple_lidars_06.png)

If the 6D poses of the lidars are known, their coordinates can be transformed to a common frame by a static_transform_publisher. Example:

```sh
ros2 run tf2_ros static_transform_publisher --x 0 --y 0 --z 0 --yaw 0 --pitch 0 --roll 0 world world1 &
ros2 run tf2_ros static_transform_publisher --x 0 --y 0 --z 0 --yaw 0 --pitch 0 --roll 0 world world2 &
```

![multiple_lidars_07.png](screenshots/multiple_lidars_07.png)

The big purple dots show the picoScan100 pointcloud, the other points are the multiScan100 point clouds. Both are transformed to the common frame id `world`. Note that both point clouds do not match exactly, because the 6D poses are just assumed to be (x=0, y=0, z=0, yaw=0, pitch=0, roll=0) in this example.

The multiScan100 and picoScan100 scans can be visualized by rviz. The following screenshots show two examples of a multiScan100 pointcloud:

![msgpacks-emulator-rviz](20210929-tokenized-msgpacks-emulator-rviz.png)

![msgpacks-multiscan-rviz.png](20210929-tokenized-msgpacks-multiscan-rviz.png)

Note that sick_scan_xd publishes 2 pointclouds:

* The point cloud on topic `/cloud` is published for each scan segment.
* The point cloud on topic `/cloud_fullframe` collects all segments for a complete 360 degree full scan (360 degree for multiScan100, 276 degree for picoscan100).

Pointcloud callbacks defined in the [API](api.md#generic-driver-api) are called the same way: A callback registered with SickScanApiRegisterPolarPointCloudMsg is called

* with a segment_idx >= 0 for each scan segment, and
* with segment_idx := -1 for the complete 360 degree full scan.

### RMS1000 and LMS1000

This tutorial shows how to combine a RMS1000 radar with a LMS1000 lidar.
To demonstrate the lidar/radar combination, a RMS1000 and a LMS1000 device were put into operation. The sick_scan_xd driver and rviz were started on Linux.
Run the following steps:

1. Connect RMS1000 and LMS1000 and start sick_scan_xd with launch files sick_lms_1xxx.launch and sick_rms_xxxx.launch:

    ```sh
      ros2 launch sick_scan_xd sick_lms_1xxx.launch.py
      ros2 launch sick_scan_xd sick_rms_xxxx.launch.py
    ```

   Make sure, that different ROS node names and different IP-addresses are used.
   The following rviz screenshot shows both pointclouds:

   ![rms_1xxx_lms_1xx_combi_screenshot01.png](combination_rms_1xxx_lms_1xx/rms_1xxx_lms_1xx_combi_screenshot01.png)

   Note that each sensor has its own frame id and coordinate system. The RMS1000 uses the frame id "radar", the LMS1000 uses the frame id "cloud". To combine both sensor, we have to transform the radar frame and coordinates to the lidar frame and coordinates.
   Radar targets have multiple echos due to reflection.

2. Start a ROS static_transform_publisher to convert radar frames (frame id `/radar`) to lidar frames (frame id `/cloud`):

```sh
   ros2 run tf2_ros static_transform_publisher --x 0 --y 0 --z 0 --yaw 0 --pitch 0 --roll 0 /cloud /radar
```

   Using this transform, rviz displays both the radar and lidar pointcloud:

   ![rms_1xxx_lms_1xx_combi.png](combination_rms_1xxx_lms_1xx/rms_1xxx_lms_1xx_combi.png)

Alternatively, the radar frame id and an optional transform can be configured in the radar launch file (parameter "frame_id" and "add_transform_xyz_rpy").

## 3D models for URDF and Gazebo

The folder [urdf](../urdf) contains a xacro macro for each product, the folder [meshes](../meshes) the 3D models. The lidar macros include a simulated lidar for Gazebo Sim (gz-sim 8 or later) with the ranges and angles of the data sheet:

| **Product** | **File** | **Macro** |
| --- | --- | --- |
| picoScan100 | `sick_picoscan_1xx.urdf.xacro` | `sick_picoscan_1xx` |
| multiScan100 | `sick_multiscan.urdf.xacro` | `sick_multiscan` |
| MRS1000 | `sick_mrs1xxx.urdf.xacro` | `sick_mrs_1xxx` |
| LMS1000 | `sick_lms1xxx.urdf.xacro` | `sick_lms_1xxx` |
| LMS4000 | `sick_lms4xxx.urdf.xacro` | `sick_lms_4xxx` |
| LMS5xx | `sick_lms5xx.urdf.xacro` | `sick_lms_5xx` |
| LMS1xx | `sick_lms1xx.urdf.xacro` | `sick_lms_1xx` |
| LRS4000 | `sick_lrs4xxx.urdf.xacro` | `sick_lrs_4xxx` |
| RMS1000, RMS2000 | `sick_rms.urdf.xacro` | `sick_rms_xxxx` |
| TiM240 | `sick_tim240.urdf.xacro` | `sick_tim_240` |
| TiM4xx, TiM5xx, TiM7xx, TiM7xxS | `sick_scan.urdf.xacro` | `sick_tim_4xx`, `sick_tim_5xx`, `sick_tim_56x`, `sick_tim_57x`, `sick_tim_7xx`, `sick_tim_7xxS` |

All lidar macros have the parameters `name` and `ros_topic`, `sick_rms_xxxx` has the parameter `name` only. The link to attach to the robot is `<name>_mount_link`. Gazebo has no radar sensor, therefore the RMS model contains the housing and the sensor frame, but no simulated measurements. See [example.urdf.xacro](../urdf/example.urdf.xacro) for an example.

## Raspberry Pi support

Follow the build instructions for Linux to run sick_scan_xd on a Raspberry:

* [Build on Linux generic without ROS](installation.md#without-ros-on-linux)
* [Build on Linux ROS 2](installation.md#ros-2-on-linux)

Cmake option " -DRASPBERRY=1" activates compiler settings for the Raspberry. Laserscan messages and polar  point clouds are not published on the Raspberry due to performance reasons. The following screenshot shows sick_scan_xd running on a Raspberry Pi 4 connected to a multiScan100 lidar. A Linux-PC uses rviz to display the fullframe point cloud generated on the Raspberry. The ssh-terminal shows the sick_scan_xd log messages on the Raspberry:

![screenshot raspberry performance test](screenshots/raspberry-perftest-04.png)

On a Raspberry Pi 4, sick_scan_xd processes 240 messages/second with a mean latency of 2.7 milliseconds/message.

> [!NOTE]
> ARM processors support both little and big endian mode. sick_scan_xd has been tested on Raspberry Pi 4 using ROS 2 on Linux in little endian mode. You can check the endianness of your system with `lscpu`.

### Performance limitations

Due to the low power consumption of a Raspberry Pi, performance is critical for applications using sick_scan_xd, especially for multiScan100 lidars. Symptoms for performance problems can be e.g.:

* sick_scan_xd reports the loss of UDP packets or message drops
* sick_scan_xd does not publish the fullframe point cloud
* rviz shows flickering segment  point clouds even with increased decay time
* low frequency of segment or fullframe point cloud messages
* generally high system load

Performance problems can have very different reasons. Notes to help with the elimination of performance issues:

1. Use the latest Raspberry Pi 4. Previous Raspberry Pi models may work with sick_scan_xd, but are not supported officially.

2. Eliminate multiple echos. For most lidars, the echo filter is activated by default and only the last echo is transmitted. Check the launch file configuration and set parameter `filter_echos` if not yet done:

    ```xml
        <param name="filter_echos" type="int" value="2"/> <!-- FREchoFilter settings: 0: first echo, 1: all echos, 2: last echo -->
    ```

    For multiScan100 lidars, the echo filter is activated in the launch file by parameter `host_FREchoFilter`:

    ```xml
        <param name="host_FREchoFilter" type="int" value="2" />          <!-- Optionally set FREchoFilter with 0 for FIRST_ECHO (default, EchoCount=1), 1 for ALL_ECHOS (EchoCount=3), or 2 for LAST_ECHO (EchoCount=1) -->
        <param name="host_set_FREchoFilter" type="bool" value="True" />  <!-- If true, FREchoFilter is set at startup (default: false) -->
    ```

3. Run a basic performance test on ROS 2 using a tiny SOPAS test server and a UDP player to emulate a multiscan:

    ```sh
        # Start multiScan100 emulator (sopas test server)
        python3 ./src/sick_scan_xd/test/python/multiscan_sopas_test_server.py --tcp_port=2111 --cola_binary=0 &
        # Start rviz
        ros2 run rviz2 rviz2 -d ./src/sick_scan_xd/test/emulator/config/rviz2_cfg_multiscan_emu_360_perftest.rviz &
        sleep 1
        # Start sick_generic_caller with sick_scansegment_xd
        ros2 launch sick_scan_xd sick_multiscan.launch.py hostname:=127.0.0.1 udp_receiver_ip:="127.0.0.1" &
        sleep 3
        # Play udp packets to emulate multiScan
        python3 ./src/sick_scan_xd/test/python/multiscan_perftest_player.py --udp_port=2115 --repeat=100 --send_rate=100 --verbose=0 --prompt=0
    ```

    The result should look like the following screenshot:

    ![screenshot raspberry performance test](screenshots/raspberry-perftest-01.png)

    If you otherwise observe the loss of UDP packets, message drops, missing  point clouds or mean latency times significantly higher than 6 milliseconds/message, check the system load of your Raspberry and try to eliminate CPU or network intensive processes.

4. Start sick_scan_xd and the SOPAS test server on the Raspberry as above, but run the UDP player `multiscan_perftest_player.py` on another PC in your local subnet, e.g.

    ```sh
        python3 multiscan_perftest_player.py --dst_ip=192.168.1.27 --udp_port=2115 --repeat=1000 --send_rate=0 --force_delay=3.0e-3 --verbose=0 --prompt=0
    ```

    Replace the example IP address `192.168.1.27` with the IP address of your Raspberry Pi. Because the UDP data now comes from another host than the SOPAS test server (`hostname`), start sick_scan_xd with the additional option `udp_accept_any_sender:=True`. The result should look like the following screenshot:

    ![screenshot raspberry performance test](screenshots/raspberry-perftest-02.png)

    If you otherwise observe the loss of UDP packets, message drops, missing  point clouds or mean latency times significantly higher than 6 milliseconds/message, check the system load of your Raspberry and try to eliminate CPU or network intensive processes. sick_scan_xd (i.e. process sick_generic_caller) should consume ca. 80% of one core resp. cause ca. 20% of the total CPU load.

## Docker support

Docker support files are available in `test/docker/`.

## SLAM support

In robotic mapping and navigation, simultaneous localization and mapping (SLAM) is the computational problem of constructing or updating a map of an unknown environment while simultaneously keeping track of an agent's location within it. For further details please refer to <https://en.wikipedia.org/wiki/Simultaneous_localization_and_mapping> .
The following assumes that the SLAM algorithm works with a lidar  mounted on a mobile base. The mobile base (e.g. a robot) records the environment while driving and creates the map from it. The mobile base usually has a so-called inertial measurement unit (IMU). In principle, however, it is also possible to estimate the direction of movement from the chronological sequence of the laser scans by means of correlation observations. The lidar then virtually takes over the task of the IMU and other components (e.g. counting the wheel revolutions). The method of estimating the position and orientation (position estimation) of a mobile system based on data from its driving system is called odometry (cf. <https://en.wikipedia.org/wiki/Odometry>).

## RTAB-Map support

[RTAB-Map](https://introlab.github.io/rtabmap/) (Real-Time Appearance-Based Mapping) is a RGB-D, Stereo and Lidar Graph-Based SLAM approach, which can be used for 3D-SLAM in combination with multiScan100 or other SICK lidars. sick_scan_xd provides a 3D-SLAM example using RTAB-Map with the multiScan100 lidar. The following section describes how to install and run RTAB-Map with sick_scan_xd and a multiScan.

### Install RTAB-Map on ROS 2

Run the following steps to build rtabmap and sick_scan_xd on ROS 2:

1. Build the prerequisites for RTAB-Map:

    ```sh
        sudo apt-get install libboost-all-dev
        sudo apt-get install libeigen3-dev
        sudo apt-get install libsdl-image1.2-dev
        sudo apt-get install libsdl1.2-dev
        sudo apt-get install ros-humble-nav-msgs
        sudo apt-get install ros-humble-tf2-sensor-msgs
        sudo apt-get install ros-humble-imu-filter-madgwick
        sudo apt-get install python3-wstool
        sudo apt-get install ros-humble-scan-tools
        sudo apt install ros-humble-pcl-ros
        pushd /tmp
        git clone https://github.com/introlab/rtabmap.git rtabmap
        git clone https://github.com/ethz-asl/libnabo.git libnabo
        git clone https://github.com/ethz-asl/libpointmatcher.git libpointmatcher
        mkdir -p libnabo/build && pushd libnabo/build
        cmake ..
        cmake --build .
        sudo cmake --build . --target install
        popd
        mkdir -p libpointmatcher/build && pushd libpointmatcher/build
        cmake ..
        make -j4
        sudo make install
        popd
        sudo ldconfig
        mkdir -p rtabmap/build && pushd rtabmap/build
        cmake ..
        make -j4
        sudo make install
        popd
        sudo ldconfig
        popd
    ```

2. Build RTAB-Map and sick_scan_xd in your workspace:

    ```sh
        pushd src
        git clone --branch ros2 https://github.com/introlab/rtabmap_ros.git rtabmap_ros
        git clone https://github.com/SICKAG/sick_scan_xd.git
        popd
        rosdep update && rosdep install --from-paths src --ignore-src -r -y
        rm -rf ./build ./devel ./install ./build_isolated ./devel_isolated ./install_isolated ./log
        colcon build --symlink-install --cmake-args " -DROS_VERSION=2" " -DCMAKE_ENABLE_EMULATOR=1" "-DCMAKE_BUILD_TYPE=Release" --event-handlers console_direct+
        sudo ldconfig
    ```

### Run RTAB-MAP and multiScan100 on ROS 2

[sick_multiscan_rtabmap.launch.py](../launch/sick_multiscan_rtabmap.launch.py) provides a launch file to run 3D-SLAM using rtabmap and sick_scan_xd with a multiScan100 lidar. The SLAM parameters are examples taken from [rtabmap_examples/launch/test_ouster.launch](https://github.com/introlab/rtabmap_ros/blob/master/rtabmap_examples/launch/test_ouster.launch).

Run the following command to start rtabmap and sick_scan_xd with a multiScan100 lidar:

```sh
source ./install/setup.bash
ros2 launch sick_scan_xd sick_multiscan_rtabmap.launch.py hostname:="191.168.0.1" udp_receiver_ip:=" 191.168.0.100"
```

Replace parameter "hostname" with the IP address of the multiScan100 lidar and "udp_receiver_ip" with the IP address of the PC running sick_scan_xd. rtabmap provides services to switch to mapping or localization mode:

```sh
ros2 service call /rtabmap/resume std_srvs/srv/Empty                # resume after pause
ros2 service call /rtabmap/trigger_new_map std_srvs/srv/Empty       # start a new map
ros2 service call /rtabmap/set_mode_mapping std_srvs/srv/Empty      # set mapping mode
ros2 service call /rtabmap/set_mode_localization std_srvs/srv/Empty # set localization mode
```

## More tools

Various tools exist in the repository to improve the operation of the devices. It is also recommended to read the section [Troubleshooting and technical support](faq.md#troubleshooting-and-technical-support).
Overview of the tools:

* Search for device in the network: Use the Python3 tool "sick_generic_device_finder.py" in the tools/sick_generic_device_finder directory.
  The tools will output the IP addresses of the connected devices and some more information about the device.
  Call it with python3, i.e. `python3 sick_generic_device_finder.py`
* Setting new IP address: With the help of the parameter "new_IP" a new IP address can be assigned when calling the node sick_scan_xd.
  The launch file sick_new_ip.launch in the launch directory shows an example of how to use this parameter.
* IMU Delay Testing: This test program `tools/imu_delay_tester` plots the lidar measurement data of a spring-mass system over time. The two time series include the Z components of the IMU unit and the corresponding lidar measurements against an object whose width changes over height. run `pip install .` to install the software. The call is made according to the following logic: `python3 sickag/imu_delay_tester.py <CSV-Datafile>`
* Setting up a brand new device: To set up a brand new device,
  it is recommended to use the two tools "sick_generic_device_finder.py" to find the device in the network
  and the launch file sick_new_ip.launch to set a new IP address. If further settings are to be saved that cannot be made via ROS   parameters, we recommend using the Windows tool "Sopas ET" from SICK.
* Unit tests: For a quick unit test after installation without the sensor hardware, a test server is provided to simulate a device. See [Simulation](../CONTRIBUTING.md) for further details.
* Testing: The sick_scan_test program was developed for testing the driver. See [Testing](../CONTRIBUTING.md) for details.
