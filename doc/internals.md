# Software structure and tests

Use cases and main features for sick_scan_xd:

* Provide a point cloud to the user/application
* Provide a common high level interface for all supported devices
* Provide driver software on Linux and Windows, generic, ROS 2
* Receive and convert scan data, publish point cloud
* Run startup, configuration and setup
* Support different protocols (Cola-A, Cola-B, TCP, UDP, Compact, MSGPACK)
* Implement parser for different telegrams (scandata, scancfg, fields, etc.)

## Software overview and structure

This overview describes the most important modules and their relationship. The following figures show the most important software blocks:

![software_overview_01](software_overview_01.png)

![software_overview_02](software_overview_02.png)

sick_scan_xd contains 6 main functional blocks:

* sick_generic_caller and sick_generic_laser for initialization and setup:
  * Read configuration from launch file:
    * ROS 2 and generic: `LaunchParser` (ros-wrapper)
  * Lidar specific setup:
    * class `sick_scan_xd::SickGenericParser`: lidar specific properties and messages parsing
    * Set and get device specific properties: number of layers, angular resolution, etc.
    * Parse and convert scan data, input: scan data (ascii or binary datagram), output: `ros::sensor_msgs::LaserScan`
    * class `sick_scan_xd::SickScanCommonTcp`: receive TCP messages, convert and publish point cloud
  * Start ROS services:
    * class `sick_scan_xd::SickScanServices`: register ROS services, convert from/to SOPAS
  * Start monitoring:
    * class `sick_scan_xd::SickScanMonitor`: monitor scan data, reinit on timeout
    * class `sick_scan_xd::PointCloudMonitor`: monitor point cloud, reinit on timeout
* sick_scan_common for the most common  devices (LMS, LRS, MRS, RMS, etc.):
  * Implementation by SickScanCommon and SickScanCommonTcp
  * Uses SickGenericParser for lidar specific properties and parsing
  * Runs common tasks for LMS/LRS/MRS/RMS:
  * Run SOPAS startup sequence
  * Run TCP receiver thread
  * Process telegrams: parse and convert to point cloud
  * Publish point cloud
* sick_scansegment_xd for multiScan100 and picoScan100 lidars using SOPAS, MSGPACK and Compact via UDP communication
* sick_scan_services for ROS services
* sick_generic_monitoring for monitoring and re-initialization in case of errors (e.g. network errors).

The following figures show these 6 functional blocks:

![software_overview_03](software_overview_03.png)

![software_overview_04](software_overview_04.png)

The function blocks depend on and use the underlying system (ROS, TCP, etc.):

[Driver components (PlantUML source)](driverComponentsDiagram1.txt)

### Message handling

Message receiving and message handling are decoupled, i.e. both tasks run in separate thread and exchange messages via a FIFO-buffer. This way, message handling cannot block TCP recv and vice versa. The following figure shows the message handling:

![software_overview_05](software_overview_05.png)

The following figure shows the sequence diagram for a LMDscandata telegram:

![messageSequenceDiagram1](messageSequenceDiagram1.png)

Incoming TCP messages and exported point cloud messages are monitored. sick_scan_xd reinitializes the lidar and the TCP connection in case of timeouts.

### Driver states and timeouts

The driver runs in two different states:

1. Initialization: The device is initialized and configured by a list of SOPAS commands

2. Measurement: The device is operational, scan data are transmitted and the point cloud is published. After start, the driver enters initialization mode. After successful initialization, the driver switches automatically into measurement mode.

The communication between driver and device is monitored. In case of communication timeouts, e.g. due to network problems, the TCP connection is reset and the device is re-initialized. The driver uses 3 different timeouts (i.e time since last message received from lidar):

1. In measurement mode: If no messages arrive for 5 seconds `timeout 0`, the TCP/IP connection is closed. After a short delay, the TCP connection is reopened and the driver switches to initialization mode and reinitializes the Lidar.

2. In initialization mode: If no messages received after 120 sec `Timeout 1` the TCP/IP connection is closed. After a short delay, the TCP connection is reopened and the driver switches to initialization mode and reinitializes the Lidar.

3. In any mode: If no messages received after 150 sec `Timeout 2` the driver terminates.

> [!NOTE]
> The internal timer is reset on successful communication. i.e. the timeout refers to the time of the last message from the device. If there was no message yet, then the time of program start is used.

All timeouts can be configured in the launch file:

```xml
<param name="message_monitoring_enabled" type="bool" value="True" />      <!-- Enable message monitoring with reconnect+reinit in case of timeouts, default: true -->
<param name="read_timeout_millisec_default" type="int" value="5000"/>     <!-- 5 sec read timeout in operational mode (measurement mode), default: 5000 milliseconds -->
<param name="read_timeout_millisec_startup" type="int" value="120000"/>   <!-- 120 sec read timeout during startup (sensor may be starting up, which can take up to 120 sec.), default: 120000 milliseconds -->
<param name="read_timeout_millisec_kill_node" type="int" value="150000"/> <!-- 150 sec point cloud timeout, ROS node will be killed if no point cloud published within the last 150 sec., default: 150000 milliseconds -->
```

The following diagram shows the transition between the driver states:

![driverStatesDiagram](driverStatesDiagram1.png)

> [!NOTE]
> Timeout 2 (i.e. no device message after 150 seconds) terminates the driver. By default, the driver does not restart automatically. It is therefore recommended to run the driver within an endless loop, e.g. in bash:

```sh
while true ; do ros2 launch sick_scan_xd <launchfile> [<arguments>] ; done
```

The following table summarizes the timeout parameter:

| Parameter | Default value | Description |
| --- | --- | --- |
| message_monitoring_enabled | True | Enable message monitoring with reconnect+reinit in case of timeouts |
| read_timeout_millisec_default | 5000 | Read timeout in operational mode (measurement mode) |
| read_timeout_millisec_startup | 120000 | Read timeout during startup (sensor may be starting up, which can take up to 120 sec.) |
| read_timeout_millisec_kill_node | 150000 | Point cloud timeout, ROS node will be killed if no point cloud published within the last 150 sec. |

Details of timeout settings:

* message_monitoring_enabled: Enable or disable timeouts and monitoring. Disabling deactivates any error handling in case of network problems. Recommended default value: True
* read_timeout_millisec_default: Read timeout in milliseconds in operational (measurement) mode. If no datagrams are received from lidar within 5 seconds (default), the TCP socket is closed and the lidar is reinitialized.
* read_timeout_millisec_startup: Read timeout in milliseconds during initialization after startup. If SOPAS commands are not responded within 120 seconds (default), the TCP socket is closed and lidar is reinitialized.
* read_timeout_millisec_kill_node: point cloud timeout in milliseconds in operational (measurement) mode. If the sick_scan_xd does not publish a point cloud within the last 150 seconds, the sick_scan_xd process is killed. Should never happen, but is the last resort to exit after any kind of error (e.g. socket hangs up and blocks after network trouble).
* All timeouts configured in milliseconds
* To disable timeouts (not recommended):
  * Set message_monitoring_enabled = false, or
  * Set timeouts to "infinite" values, i.e MAX_INT = 2147483647 milliseconds (24.9 days)
* To disable point cloud monitoring (not recommended):
  * read_timeout_millisec_kill_node <= 0 deactivates point cloud monitoring
* Parameter read_timeout_millisec_default and read_timeout_millisec_startup: value 0 and negative values are currently NOT mapped to other values, i.e. will cause an immediately timeout error. Use value 2147483647 or message_monitoring_enabled = false to deactivate read timeouts (not recommended)
* TCP timeouts depend on system settings. On Ubuntu, parameter `tcp_syn_retries` specifies the amount of retries before tcp open fails if no device is connected. The TCP timeout on opening a new tcp connection is `2^(tcp_syn_retries + 1) - 1`, which leads to a timeout of 127 seconds with the default value tcp_syn_retries=6. To decrease the value, add the line `net.ipv4.tcp_syn_retries = 2` in file `/etc/sysctl.conf` and reinit sysctl with `sudo sysctl -p`.

### sick_scansegment_xd

sick_scansegment_xd implements support for multiScan100 and picoScan100 lidars using SOPAS, MSGPACK and Compact via and UDP. It has 5 functional blocks:

* class `sick_scansegment_xd::MsgPackThreads`:
  * Init and run all sick_scansegment_xd components
  * SOPAS startup (multiScan100, picoScan100)
* class `sick_scansegment_xd::UdpReceiver`:
  * Run UDP receiver thread
* class `sick_scansegment_xd::MsgPackConverter`:
  * Parse and convert msgpack
  * Collect scan segments
* class `sick_scansegment_xd::MsgPackValidator`:
  * Validate msgpack and scansegments
* class `sick_scansegment_xd::RosMsgpackPublisher`:
  * Publish point cloud (single segments)
  * Publish cloud_fullframe (fullframe pointcloud, 360 deg for multiScan100 resp. 270 deg for picoScan100)

The following figure shows the component diagram for sick_scansegment_xd:

![driverComponentsDiagram2](driverComponentsDiagram2.png)

Message receiving, converting and publishing run in 3 separate threads and exchange their messages via a FIFO-buffer. The following figure shows the sequence diagram for a multiScan100 msgpack:

![messageSequenceDiagram2](messageSequenceDiagram2.png)

The following figure shows the sequence diagram for a picoScan100 and compact format:

![messageSequenceDiagram3](messageSequenceDiagram3.png)

### Files and folders

The source files for the sick_scan_xd core can be found in the following folders:

* driver/src: source files
* include: header files
* launch: configuration
* msg: ROS messages definitions
* srv: ROS services definitions
* roswrap: ROS wrapper (ROS 2 and generic)

These folders are required to build sick_generic_caller. Additional folders for sick_scan_xd support, development and test are:

* test: test scripts and emulator
* tools: additional development tools

## Simulation and unit test

sick_scan_xd provides a tiny server for offline tests which simulates a basic lidar. It just accepts TCP connections, responds to SOPAS requests with predefined responses and sends lidar data from file. See [Simulation](../CONTRIBUTING.md) for further details. Note that the simulation does not emulate or replace a lidar, it just supports basic unit tests.

Open a new terminal and run the following steps to test the API against a LMS5xx simulation using the [python example](api.md#usage-examples):

1. Build library `libsick_scan_xd_shared_lib.so` incl. emulator with option `-DCMAKE_ENABLE_EMULATOR=1`:

```sh
   mkdir -p ./src/build
   pushd ./src/build
   rm -rf ./*
   cmake -DROS_VERSION=0 -DCMAKE_ENABLE_EMULATOR=1 -G "Unix Makefiles" ../sick_scan_xd
   make -j4
   ls -al libsick_scan_xd_shared_lib.so sick_scan_xd_api_test sick_generic_caller sick_scan_emulator # list size and date of the binaries
   popd
```

   Building sick_scan_xd with option `-DCMAKE_ENABLE_EMULATOR=1` requires jsoncpp. Install libjsoncpp by running "sudo apt-get install libjsoncpp-dev" on Linux resp. "vcpkg install jsoncpp:x64-windows" on Windows (vcpkg required). Run the following steps to install Visual Studios package manager vcpkg on Windows:

* Download vcpkg-master.zip from <https://github.com/microsoft/vcpkg/archive/master.zip> and unzip to `c:\vcpkg`. Alternatively, run `git clone https://github.com/microsoft/vcpkg"`

* Install vcpkg by running the following commands:

```sh
     cd c:/vcpkg
     bootstrap-vcpkg.bat
     vcpkg integrate install
```

* Include vcpkg in your path:

```sh
     set PATH=c:\vcpkg;%PATH%
```

1. Create a workspace folder, e.g. `sick_scan_ws` (or any other name):

2. Build sick_scan_xd on Linux, see [Build on Linux ROS 2](installation.md#ros-2-on-linux)

3. Start the LMS5xx simulator:

    ```sh
      cp -f ./src/sick_scan_xd/test/emulator/scandata/sopas_et_field_test_1_2_both_010.pcapng.json /tmp/lmd_scandata.pcapng.json
      ./src/build/sick_scan_emulator ./src/sick_scan_xd/test/emulator/launch/emulator_01_default.launch &
      sleep 1
    ```

4. Run sick_scan_xd_api_test.py against the LMS5xx simulator on localhost:

    ```sh
      export PYTHONPATH=.:./src/sick_scan_xd/python/api:$PYTHONPATH
      python3 ./src/sick_scan_xd/test/python/sick_scan_xd_api/sick_scan_xd_api_test.py ./src/sick_scan_xd/launch/sick_lms_5xx.launch hostname:=127.0.0.1 port:=2111 sw_pll_only_publish:=False
    ```

5. Start rviz and visualize the point cloud on topic "/sick_scan_xd_api_test/api_cloud".

> [!NOTE]
> The shared library ("sick_scan_xd_shared_lib.dll" on Windows resp. "libsick_scan_xd_shared_lib.so" on Linux) works standalone and does not have any ROS dependencies. The usage example [sick_scan_xd_api_test.py](../test/python/sick_scan_xd_api/sick_scan_xd_api_test.py) uses ROS for visualization.

### Emulation

sick_scan_emulator implements a simple test server for cola commands. It receives Cola-commands and sends scan data from a json-file. Run

```sh
ros2 launch sick_scan_xd emulator_lms5xx.launch.py
```

to emulate a local LMS5xx device. Then start and connect the sick_scan_xd driver by

```sh
ros2 launch sick_scan_xd sick_lms_5xx.launch.py hostname:=127.0.0.1
```

Note that sick_scan_emulator just implements a simple server for offline tests. It does not emulate a lidar device completely and should only be used for development and testing.

### Unit tests

Folder `test/emulator/scandata` contains scan data examples for unit tests. To run an offline unit test for LMS511 enter the following commands:

```sh
cd test/scripts
./run_simu_lms5xx.bash
```

or start emulator, driver and rviz by running

```sh
source ./install/setup.bash
# Start sick_scan_xd emulator
ros2 launch sick_scan_xd emulator_lms5xx.launch.py &
sleep 1
# Start rviz2
ros2 run rviz2 rviz2 -d ./src/sick_scan_xd/test/emulator/config/rviz_emulator_cfg_ros2.rviz &
sleep 1
# Start sick_scan_xd driver for LMS5xx
ros2 launch sick_scan_xd sick_lms_5xx.launch.py hostname:=127.0.0.1
```

### Pcapng converter tool

The pcapng converter tool [pcap_json_converter.py](../test/pcap_json_converter/pcap_json_converter.py) converts pcapng-files to json-files. Run the following steps to create a json-file with scan data for the emulator:

1. Start wireshark and filter the TCP traffic on port 2112 with the filter expression `tcp and tcp.port==2112`.
2. Start the lidar and run the sick_scan_xd driver.
3. Capture the network traffic for some time.
4. Stop capturing and save the network traffic in a pcapng-file.
5. Convert the pcapng-file to json by `python pcap_json_converter.py --pcap_filename=<filepath>.pcapng`. Result is a jsonfile `<filepath>.pcapng.json`
6. Set the resulting json-file in the emulator configuration [emulator.launch](../test/emulator/launch/emulator_01_default.launch) by `<arg name="scandatafiles" default="<filepath>.pcapng.json"/>`
