# multiScan100 and picoScan100

The multiScan100 and the picoScan100 families are supported by sick_scan_xd. In contrast to the most other supported devices the scan data is transmitted in MSGPACK or compact format over UDP.
The variants of the multiScan family have different layers, see [Layer structure](#layer-structure-multiscan136-vs-multiscan165).

| | |
| --- | --- |
| **Type** | multiScan100: 3D LiDAR, picoScan100: 2D LiDAR |
| **Launch files** | multiScan100: [sick_multiscan.launch](../../launch/sick_multiscan.launch)<br>picoScan150: [sick_picoscan.launch](../../launch/sick_picoscan.launch)<br>picoScan120: [sick_picoscan_120.launch](../../launch/sick_picoscan_120.launch) |
| **Data** | Compact or MSGPACK over UDP |
| **IMU** | [IMU support](#imu-support) |
| **3D models** | [sick_multiscan.urdf.xacro](../../urdf/sick_multiscan.urdf.xacro), macro `sick_multiscan`<br>[sick_picoscan_1xx.urdf.xacro](../../urdf/sick_picoscan_1xx.urdf.xacro), macro `sick_picoscan_1xx` |
| **Without ROS** | [sick_perception_sdk](https://github.com/SICKAG/sick_perception_sdk) recommended |

## Start

ROS 2 on Linux and Windows:

```sh
ros2 launch sick_scan_xd sick_multiscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100  # multiScan100
ros2 launch sick_scan_xd sick_picoscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100  # picoScan150
ros2 launch sick_scan_xd sick_picoscan_120.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100  # picoScan120
```

Without ROS on Linux and Windows:

```sh
sick_generic_caller sick_multiscan.launch hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100  # multiScan100
sick_generic_caller sick_picoscan.launch hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100  # picoScan150
sick_generic_caller sick_picoscan_120.launch hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100  # picoScan120
```

`hostname` is the IP address of the device. `udp_receiver_ip` is the IP address of the computer running sick_scan_xd. See [Running the driver](../usage.md#running-the-driver) for the general usage and [Parameters](../usage.md#parameters) for the settings in the launch file.

## Configuration

multiScan100 is configured by launch file [sick_multiscan.launch](../../launch/sick_multiscan.launch). picoScan100 is configured by launch file [sick_picoscan.launch](../../launch/sick_picoscan.launch).

Modify file [sick_multiscan.launch](../../launch/sick_multiscan.launch) resp. [sick_picoscan.launch](../../launch/sick_picoscan.launch) to change configuration. Note that the IP address of the UDP receiver **must** be configured on each system. This is the IP address of the computer running sick_scan_xd.

The IP address of the lidar and the UDP receiver can be configured in the launch file by e.g.

```xml
<arg name="hostname" default="192.168.0.1"/>
<arg name="udp_receiver_ip" default="192.168.0.100"/>
```

or by command line by e.g.

```sh
# Run sick_scansegment_xd generic without ROS:
sick_generic_caller ./launch/sick_multiscan.launch hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100
# Run sick_scansegment_xd on ROS 2:
ros2 launch sick_scan_xd sick_multiscan.launch.py hostname:=192.168.0.1 udp_receiver_ip:=192.168.0.100
```

## SOPAS support for sick_scan_segment_xd

sick_scan_segment_xd provides ROS service `ColaMsg` to send CoLa commands to the lidar. Using this service, filters can be applied to multiScan100 and picoScan100 lidars during runtime.See the manual for further information of filter settings and parameter.

> [!NOTE]
> LFPlayerFilter is not supported by picoscan100.

```sh
ros2 service list
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sMN IsSystemReady'}"                             # response: "sAN IsSystemReady 1"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sMN SetAccessMode 3 F4724744'}"                  # response: "sAN SetAccessMode 1"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sWN ScanDataEthSettings 1 +127 +0 +0 +1 +2115'}" # response: "sWA ScanDataEthSettings"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sWN ScanDataFormat 1'}"                          # response: "sWA ScanDataFormat"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sWN ScanDataPreformatting 1'}"                   # response: "sWA ScanDataPreformatting"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sWN ScanDataEnable 1'}"                          # response: "sWA ScanDataEnable"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sMN LMCstartmeas'}"                              # response: "sAN LMCstartmeas"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sMN Run'}"                                       # response: "sAN Run 1"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sRN FREchoFilter'}"                                                # response: "sRA FREchoFilter 1"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sRN LFPangleRangeFilter'}"                                         # response: "sRA LFPangleRangeFilter 0 C0490FF9 40490FF9 BFC90FF9 3FC90FF9 1"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sRN LFPlayerFilter'}"                                              # response: "sRA LFPlayerFilter 0 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sMN SetAccessMode 3 F4724744'}"                                    # response: "sAN SetAccessMode 1"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sWN FREchoFilter 1'}"                                              # response: "sWA FREchoFilter"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sWN LFPangleRangeFilter 0 C0490FF9 40490FF9 BFC90FF9 3FC90FF9 1'}" # response: "sWA LFPangleRangeFilter"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sWN LFPlayerFilter 0 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1'}"            # response: "sWA LFPlayerFilter"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sMN Run'}"                                                         # response: "sAN Run 1"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sRN FREchoFilter'}"                                                # response: "sRA FREchoFilter 1"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sRN LFPangleRangeFilter'}"                                         # response: "sRA LFPangleRangeFilter 0 C0490FF9 40490FF9 BFC90FF9 3FC90FF9 1"
ros2 service call /ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sRN LFPlayerFilter'}"                                              # response: "sRA LFPlayerFilter 0 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1"
```

> [!NOTE]
> LFPlayerFilter is not supported by picoScan100 family.

## Start and stop sequence

The driver sends the following SOPAS start and stop sequence at program start resp. exit (example with default IP address 192.168.0.1):

```c++
// Prerequisite: measurement is active, but no UDP data is sent
// Start sending scan data output
sMN SetAccessMode 3 F4724744  // set authorization level for writing settings
sWN ScanDataEthSettings 1 +192 +168 +0 +1 +2115  // configure destination scan data output destination to 192.168.0.52 port 2115
sWN ScanDataFormat 1   // set scan data output format to MSGPACK
sWN ScanDataPreformatting 1 // for multiScan100 only
sWN ScanDataEnable 1   // enable scan data output
sMN LMCstartmeas       // start measurement
sMN Run                // apply the settings and logout
// ...
// UDP data is sent
// ...
// Stop sending scan data output
sMN SetAccessMode   3 F4724744   // set authorization level for writing settings
sWN ScanDataEnable 0   // disable scan data output
sMN Run   // apply the settings and logout
// No UDP data is sent anymore
```

## IMU support

IMU support for multiScan100 and picoScan100 is enabled by default and can be configured in the launch file:

```xml
<param name="imu_enable" type="bool" value="True"/>  <!-- Enable inertial measurement unit IMU, compact format only -->
<param name="imu_udp_port" type="int" value="7503"/> <!-- udp port for IMU data (if imu_enable is true) -->
<param name="imu_topic" type="string" value="imu"/>  <!-- topic of ros IMU messages -->
```

sick_scan_xd receives IMU data by UDP and publishes [sensor_msgs/msg/Imu](https://docs.ros2.org/latest/api/sensor_msgs/msg/Imu.html) messages.

> [!NOTE]
>
> * IMU support requires compact format, which is the default. If MSGPACK communication is configured, IMU support is automatically disabled.
> * IMU support for picoScan100 requires firmware version 1.1 or newer, see <https://www.sick.com/de/en/downloads/media/swp680096> for firmware downloads.

## Point cloud memory layout

The multiScan100 scans with 12 segments and 16 layer. For test, development and debugging, knowledge the internal memory layout of the  point clouds can be helpful. The point cloud on topic `/cloud_unstructured_segments` (topic `/cloud` for sick_scan_xd version 2.10 or earlier) is published for each scan segment. Each point cloud concatenates the layer of that segment. Each layer concatenates the points of that layer and segment. Each point concatenates the cartesian position (x, y, z) and the intensity i of a scan point. Each value of a point (x, y, z, i) is represented by a 4 byte float value. The point cloud on topic `/cloud_unstructured_fullframe` (topic `/cloud_fullframe` for sick_scan_xd version 2.10 or earlier) collects all segments of a complete 360 degree full scan. Therefore, a total of 13 cartesian  point clouds are published for a 360 degree full scan:

* 12 segment pointclouds. Each segment point cloud concatenates the points of each layer in this segment in a flat memory layout:

  ![sick_scan_segment_xd_01.png](../sick_scan_segment_xd_01.png)

* 1 full scan point cloud concatenating all 12 segments:

  ![sick_scan_segment_xd_02.png](../sick_scan_segment_xd_02.png)

Note that segments and layer are not sorted in ascending order. They are published in the same order as they are received from the lidar.

## Customized point clouds

Pointclouds can be customized, i.e. the fields and points can be configured by launch file [sick_multiscan.launch](../../launch/sick_multiscan.launch). Parameter "custom_pointclouds" lists all customized  point clouds to be published. Each point cloud is given by its name, e.g:

```xml
<param name="custom_pointclouds" type="string" value="cloud_unstructured_segments cloud_unstructured_fullframe cloud_polar_unstructured_segments cloud_polar_unstructured_fullframe cloud_all_fields_fullframe"/>
```

This example publishes 5 types of pointclouds:

* point cloud for each segment in cartesian coordinates (x,y,z,i), named "cloud_unstructured_segments"
* point cloud for each fullframe in cartesian coordinates (x,y,z,i), named "cloud_unstructured_fullframe"
* point cloud for each segment in polar coordinates (azimuth,elevation,range,i), named "cloud_polar_unstructured_segments"
* point cloud for each fullframe in polar coordinates (azimuth,elevation,range,i), named "cloud_polar_unstructured_fullframe"
* point cloud for each fullframe with all available fields (x,y,z,i,range,azimuth,elevation,layer,echo,reflector), named "cloud_all_fields_fullframe"

These 5  point clouds are published by default.

The properties of the pointcloud, i.e. their fields and points, are configured by the point cloud name, e.g. point cloud "cloud_unstructured_segments" (i.e. the segment point cloud in cartesian coordinates):

```xml
<!-- cloud_unstructured_segments: cartesian coordinates, segmented, all echos, all layers, max. 2700 points, mean ca. 1000 points per cloud -->
<param name="cloud_unstructured_segments" type="string" value="coordinateNotation=0 updateMethod=1 echos=0,1,2 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_unstructured_segments frameid=world publish=1"/>
```

The cloud property configuration is a list of key-value-pairs, where each key-value-pair specifies a property and its value. E.g. `topic=/cloud_unstructured_segments frameid=world` defines ROS topic "/cloud_unstructured_segments" and frame id "world" for the point cloud named "cloud_unstructured_segments".

The following key-value-pairs of a customized point cloud are currently supported:

* Parameter "coordinateNotation" is an enum to configure point cloud coordinates:
  * coordinateNotation=0: cartesian (default, point cloud has fields x,y,z,i), identical to customized with fields=x,y,z,i
  * coordinateNotation=1: polar (pointcloud has fields azimuth,elevation,r,i), identical to customized with fields=azimuth,elevation,range,i
  * coordinateNotation=2: both cartesian and polar (pointcloud has fields x,y,z,azimuth,elevation,r,i), identical to customized with fields=x,y,z,azimuth,elevation,range,i
  * coordinateNotation=3: customized point cloud fields, i.e. the point cloud has fields configured by parameter "fields"
* Parameter "updateMethod" is an enum to configure fullframe  point clouds versus segmented pointcloud:
  * updateMethod=0: fullframe point cloud (default)
  * updateMethod=1: segmented pointcloud
* Parameter "fields" defines the fields of the point cloud for coordinateNotation == 3 (customized point cloud fields), e.g.
  * fields=x,y,z,i: cartesian pointcloud
  * fields=range,azimuth,elevation: polar pointcloud
  * or any other combination of x,y,z,i,range,azimuth,elevation,t,ts,lidar_sec,lidar_nsec,ring,layer,echo,reflector
  * These fields have the following meaning:
    * field "x": cartesian x coordinate in meter in ROS coordinates (4 byte, float32)
    * field "y": cartesian y coordinate in meter in ROS coordinates (4 byte, float32)
    * field "z": cartesian z coordinate in meter in ROS coordinates (4 byte, float32)
    * field "i": intensity  (4 byte, float32)
    * field "range": polar coordinate range in meter (4 byte, float32)
    * field "azimuth": polar coordinate azimuth in radians  (4 byte, float32)
    * field "elevation": polar coordinate elevation in radians  (4 byte, float32)
    * field "t":  time offset in nano seconds relative to the header timestamp in the point cloud (4 byte, uint32), used by rtabmap for deskewing
    * field "ts": time offset in seconds relative to the header timestamp (4 byte, float32)
    * field "lidar_sec": uint32 seconds part of the lidar timestamp in microseconds (lidar time), lidar_sec = (uint32_t)(lidar_timestamp_microsec / 1000000)
    * field "lidar_nsec": uint32nano seconds part of the lidar timestamp in microseconds (lidar time), lidar_nsec = (uint32_t)(1000 * (lidar_timestamp_microsec % 1000000))
    * field "ring":  layer id (1 byte, int8), identical to field "layer"
    * field "layer": layer (group) index (4 byte, int32), 0 <= layer < 16 for multiScan100 (16 layer), 0 for picoScan100 (1 layer)
    * field "echo": echo index (4 byte, int32)
    * field "reflector": optional reflector bit (1 byte, uint8), 0 or 1, default: 0
* Parameter "echos" defines which echos are included in the pointcloud, e.g.
  * echos=0,1,2: all echos
  * echos=2: last echo
   or any other combination of 0,1,2
* Parameter "layers" defines which echos are included in the pointcloud, e.g
  * layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 for all layers
  * layers=5 for the 0 degree layer
   or any other combination of 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
* Parameter "reflectors" filters the points by the reflector bit, i.e.
  * reflectors=0,1 for points with reflector bit set or not set
  * reflectors=0 for points with reflector bit not set
  * reflectors=1 for points with reflector bit set
* Parameter "infringed" defines filters the points by infringement, i.e.
  * infringed=0,1 for points with infringement bit set or not set
  * infringed=0 for points with infringement bit not set
  * infringed=1 for points with infringement bit set
* Parameter "infringed" is currently not supported (reserved for future use)
* Parameter "topic" defines the ROS topic, e.g. topic=/cloud_fullframe for cartesian fullframe pointclouds
* Parameter "frameid" defines the ROS frame of the pointcloud, e.g. frameid=world, frameid=map or frameid=base_link
* Parameter "publish" activates or deactivates the pointcloud, e.g. publish=1 to generate and publish, or publish=0 to deactivate that pointcloud

To add a new pointcloud, define a point cloud name (e.g. "cloud_layer7_cartesian"), add "cloud_layer7_cartesian" in parameter "custom_pointclouds" and specify a new parameter "cloud_layer7_cartesian" with the new cloud properties, e.g.

```xml
<!-- cloud_layer7_cartesian: cartesian coordinates, fullframe, first echo, layer7 -->
<param name="cloud_layer7_cartesian" type="string" value="coordinateNotation=0 updateMethod=0 echos=0 layers=7 reflectors=0,1 infringed=0,1 topic=/cloud_layer7_cartesian frameid=world publish=1"/>
```

The following  point clouds are currently predefined in launch file [sick_multiscan.launch](../../launch/sick_multiscan.launch):

```xml
<!-- cloud_unstructured_segments: cartesian coordinates, segmented, all echos, all layers, max. 2700 points, mean ca. 1000 points per cloud -->
<param name="cloud_unstructured_segments" type="string" value="coordinateNotation=0 updateMethod=1 echos=0,1,2 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_unstructured_segments frameid=world publish=1"/>

<!-- cloud_unstructured_fullframe: cartesian coordinates, fullframe, all echos, all layers, max. 32400 points, mean ca. 10000 points per cloud -->
<param name="cloud_unstructured_fullframe" type="string" value="coordinateNotation=0 updateMethod=0 echos=0,1,2 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_unstructured_fullframe frameid=world publish=1"/>

<!-- cloud_polar_unstructured_segments: polar coordinates, segmented, all echos, all layers, max. 2700 points, mean ca. 1000 points per cloud -->
<param name="cloud_polar_unstructured_segments" type="string" value="coordinateNotation=1 updateMethod=1 echos=0,1,2 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_polar_unstructured_segments frameid=world publish=1"/>

<!-- cloud_polar_unstructured_fullframe: polar coordinates, fullframe, all echos, all layers -->
<param name="cloud_polar_unstructured_fullframe" type="string" value="coordinateNotation=1 updateMethod=0 echos=0,1,2 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_polar_unstructured_fullframe frameid=world publish=1"/>

<!-- cloud_unstructured_echo1: cartesian coordinates, fullframe, first echo, all layers -->
<param name="cloud_unstructured_echo1" type="string" value="coordinateNotation=0 updateMethod=0 echos=0 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_unstructured_echo1 frameid=world publish=1"/>

<!-- cloud_unstructured_echo1_segments: cartesian coordinates, segmented, first echo, all layers -->
<param name="cloud_unstructured_echo1_segments" type="string" value="coordinateNotation=0 updateMethod=1 echos=0 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_unstructured_echo1_segments frameid=world publish=1"/>

<!-- cloud_unstructured_echo2: cartesian coordinates, fullframe, first echo, all layers -->
<param name="cloud_unstructured_echo2" type="string" value="coordinateNotation=0 updateMethod=0 echos=1 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_unstructured_echo2 frameid=world publish=1"/>

<!-- cloud_unstructured_echo2_segments: cartesian coordinates, segmented, first echo, all layers -->
<param name="cloud_unstructured_echo2_segments" type="string" value="coordinateNotation=0 updateMethod=1 echos=1 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_unstructured_echo2_segments frameid=world publish=1"/>

<!-- cloud_unstructured_echo3: cartesian coordinates, fullframe, first echo, all layers -->
<param name="cloud_unstructured_echo3" type="string" value="coordinateNotation=0 updateMethod=0 echos=2 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_unstructured_echo3 frameid=world publish=1"/>

<!-- cloud_unstructured_echo3_segments: cartesian coordinates, segmented, first echo, all layers -->
<param name="cloud_unstructured_echo3_segments" type="string" value="coordinateNotation=0 updateMethod=1 echos=2 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=1 infringed=0,1 topic=/cloud_unstructured_echo3_segments frameid=world publish=1"/>

<!-- cloud_unstructured_reflector: cartesian coordinates, fullframe, first echo, all layers -->
<param name="cloud_unstructured_reflector" type="string" value="coordinateNotation=0 updateMethod=0 echos=0,1,2 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=1 infringed=0,1 topic=/cloud_unstructured_reflector frameid=world publish=1"/>

<!-- cloud_unstructured_reflector_segments: cartesian coordinates, segmented, first echo, all layers -->
<param name="cloud_unstructured_reflector_segments" type="string" value="coordinateNotation=0 updateMethod=1 echos=0,1,2 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=1 infringed=0,1 topic=/cloud_unstructured_reflector_segments frameid=world publish=1"/>

<!-- cloud_structured_hires0: cartesian and polar coordinates, fullframe, all echos, high resolution layer 5, fields=x,y,z,i,range,azimuth,elevation, 12*2880x3=103680 points per cloud -->
<param name="cloud_structured_hires0" type="string" value="coordinateNotation=3 updateMethod=0 fields=x,y,z,i,range,azimuth,elevation echos=0,1,2 layers=5 reflectors=0,1 infringed=0,1 topic=/cloud_structured_hires0 frameid=world publish=1"/>

<!-- cloud_structured_hires0_segments: cartesian and polar coordinates, segments, all echos, high resolution layer 5, fields=x,y,z,i,range,azimuth,elevation, 2880x3=8640 points per cloud -->
<param name="cloud_structured_hires0_segments" type="string" value="coordinateNotation=3 updateMethod=1 fields=x,y,z,i,range,azimuth,elevation echos=0,1,2 layers=5 reflectors=0,1 infringed=0,1 topic=/cloud_structured_hires0_segments frameid=world publish=1"/>

<!-- cloud_structured_hires1: cartesian and polar coordinates, fullframe, all echos, high resolution layer 13, fields=x,y,z,i,range,azimuth,elevation, 12*2880x3=103680 points per cloud -->
<param name="cloud_structured_hires1" type="string" value="coordinateNotation=3 updateMethod=0 fields=x,y,z,i,range,azimuth,elevation echos=0,1,2 layers=13 reflectors=0,1 infringed=0,1 topic=/cloud_structured_hires1 frameid=world publish=1"/>

<!-- cloud_structured_hires1_segments: cartesian and polar coordinates, segments, all echos, high resolution layer 13, fields=x,y,z,i,range,azimuth,elevation, 2880x3=8640 points per cloud -->
<param name="cloud_structured_hires1_segments" type="string" value="coordinateNotation=3 updateMethod=1 fields=x,y,z,i,range,azimuth,elevation echos=0,1,2 layers=13 reflectors=0,1 infringed=0,1 topic=/cloud_structured_hires1_segments frameid=world publish=1"/>

<!-- cloud_structured: cartesian and polar coordinates, fullframe, all echos, low resolution layers 0,1,2,3,4,6,7,8,9,10,11,12,14,15, fields=x,y,z,i,range,azimuth,elevation, 12*360*14*3=181440 points per cloud -->
<param name="cloud_structured" type="string" value="coordinateNotation=3 updateMethod=0 fields=x,y,z,i,range,azimuth,elevation echos=0,1,2 layers=0,1,2,3,4,6,7,8,9,10,11,12,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_structured frameid=world publish=1"/>

<!-- cloud_structured_segments: cartesian and polar coordinates, segments, all echos, low resolution layers 0,1,2,3,4,6,7,8,9,10,11,12,14,15, fields=x,y,z,i,range,azimuth,elevation, 360*14*3=15120 points per cloud -->
<param name="cloud_structured_segments" type="string" value="coordinateNotation=3 updateMethod=1 fields=x,y,z,i,range,azimuth,elevation echos=0,1,2 layers=0,1,2,3,4,6,7,8,9,10,11,12,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_structured_segments frameid=world publish=1"/>

<!-- cloud_all_fields_segments: all fields (x,y,z,i,range,azimuth,elevation,layer,echo,reflector), segments, all echos, all layers -->
<param name="cloud_all_fields_segments" type="string" value="coordinateNotation=3 updateMethod=1 fields=x,y,z,i,range,azimuth,elevation,t,ts,lidar_sec,lidar_nsec,ring,layer,echo,reflector echos=0,1,2 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_all_fields_segments frameid=world publish=1"/>

<!-- cloud_all_fields_fullframe: all fields (x,y,z,i,range,azimuth,elevation,layer,echo,reflector), fullframe, all echos, all layers -->
<param name="cloud_all_fields_fullframe" type="string" value="coordinateNotation=3 updateMethod=0 fields=x,y,z,i,range,azimuth,elevation,t,ts,lidar_sec,lidar_nsec,ring,layer,echo,reflector echos=0,1,2 layers=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 reflectors=0,1 infringed=0,1 topic=/cloud_all_fields_fullframe frameid=world publish=1"/>
```

> [!NOTE]
> The sick_scan_xd API callback functions `SickScanApiRegisterCartesianPointCloudMsg` and `SickScanApiRegisterPolarPointCloudMsg` provide cartesian and polar pointclouds, i.e.  point clouds configured with `coordinateNotation=0` (cartesian) or `coordinateNotation=1` (polar). Pointclouds with `coordinateNotation=2` (cartesian + polar) or `coordinateNotation=3` (customized fields) are currently not supported by the generic API.

## Customized point clouds on a Raspberry Pi

Performance is critical on a Raspberry. To reduce the CPU load, you may restrict the number of  point clouds to the minimum required for your application. E.g. if you just need the cartesian fullframe pointcloud, you can use

```xml
<param name="custom_pointclouds" type="string" value="cloud_unstructured_fullframe"/>
```

to decrease the CPU usage.

## MSGPACK validation

A MSGPACK validation can be activated. This validation checks

1. each incoming MSGPACK for scan data out of the expected values, and
2. missing scan data after collecting the MSGPACK data for a full scan (360 degree for multiScan100, 276 degree for picoScan100)

If a MSGPACK contains scan data out of expected values, the MSGPACK is discarded and an error message is printed. This should not happen in normal operation mode. If scan data are missing after a full 360 degree scan, an error message is printed. This might happen in case of UDP packet drops. The MSGPACK validation is configured in file [sick_multiscan.launch](../../launch/sick_multiscan.launch) resp. [sick_picoscan.launch](../../launch/sick_picoscan.launch). To activate or deactivate MSGPACK validation, set `msgpack_validator_enabled` to True (activated) resp. False (deactivated). MSGPACK validation leads to error messages in case of UDP packet drops. Increase the value `msgpack_validator_check_missing_scandata_interval` to tolerate UDP packet drops. Higher values increase the number of msgpacks collected for verification.

## Firewall configuration

By default, UDP communication is allowed on localhosts. To enable UDP communication between 2 different machines, firewalls have to be configured.

On Windows: Setup the windows firewall to allow sick_scan_xd to receive UDP packages on port 2115.
To pass UDP packages from a remote sender, the default rule for incoming UDP packages has to be configured in the windows firewall:

1. Run "wf.msc" as admin,
2. Click Inbound Rules and locate the rule(s) for lidar3d_msr100_recv (resp. python to allow python test scripts), and
3. Deactivate the UDP-rule for this process(es) or configure exceptions for remote computers.
4. Alternatively, you can create a new rule allowing UDP communication on port 2115.

On Linux: Run the following commands to allow any UDP communication on port 2115:

```sh
sudo iptables -A INPUT -p udp -m udp --dport 2115 -j ACCEPT
sudo iptables -A OUTPUT -p udp -m udp --sport 2115 -j ACCEPT
sudo iptables-save
```

Alternatively, you can also use

```sh
sudo ufw allow from any to any port 2115 proto udp
```

to allow all UDP traffic on port 2115.

> [!NOTE]
> If Linux or Windows is running in a virtual machine, make sure UDP port 2115 is forwarded. With VMware Workstation Pro, you can configure port forwarding
using the Virtual Network Editor. UDP echos, delays, drops and other unexpected errors might occur when more than one network card is configured in VMware.
Make sure you have only one network adapter activated with custom NAT:

![vmware_network_settings](../vmware_network_settings.png)

## Reflector detection

The picoScan100 has a special reflector detection function. This function uses not only the RSSI value, but also other internally available information (e.g. signal characteristics, distances, echoes or signal delays) to ensure a near error-free reflector detection. The device provides beam-wise reflector information depending on the selected topic:

For the `LaserScan` topic, the reflector information is encoded into the intensity value:

* Intensity value without reflector: `0` .. `65533.0` (`float32`)
* Intensity value with reflector: `65534.0` (`float32`)

For the `PointCloud2` topic, the reflector information is encoded into a separated properties field:

* Reflector field value without reflector: `0` (`uint8`)
* Reflector field value with reflector: `1` (`uint8`)

## TF frame IDs and layer suffixes (picoScan / multi-layer devices)

By default, sick_scan_xd appends the layer number to frame_id (e.g. world → world_1). If TF only has map → world, rviz shows no data.  This is **intended** so that downstream consumers (rviz, SLAM, fusion, etc.) can distinguish layers.

Example for checking the current frame id under ROS2:

```bash
ros2 topic echo -n 1 /scan | grep frame_id
```

## Layer structure: multiScan136 vs. multiScan165

### Summary table

| Aspect | multiScan136 | multiScan165 |
| --- | --- | --- |
| Vertical aperture (total) | **65°** | **42°** |
| Vertical angle range (DIN ISO 8855) | +22.5° (down) … −42.5° (up) | +7.5° (down) … −35° (up) |
| Typical vertical spacing | Approx. 2.5° or 5° between layers (mode-dependent) | Approx. 2.5° or 5° between layers (mode-dependent) |
| Horizontal resolutions / layers | 0.125° on **2 high-res layers**, plus 14 layers at 1°; interlaced options: 0.5°/0.125° for 14 layers | 0.125°, 0.25° or 0.5° for **all 16 layers**, interlaced options |
| Extra scan mode | — | 40 Hz scan between **layer 4 and 13** (central vertical band) |

### Interpretation of the layer structure

* **Vertical coverage / application focus**
  * **multiScan136**
    * Wider vertical FOV (65°), reaching 42.5° upwards and 22.5° downwards.  
    * Better for applications needing overhead coverage and ground detection.
  * **multiScan165**
    * Narrower vertical FOV (42°), reaching 35° upwards and 7.5° downwards.  
    * Focuses its layers on the region from the horizon upwards.

* **Horizontal sampling per layer**
  * **multiScan136**
    * Only **2 layers** support the finest resolution of 0.125° (20Hz).  
    * Remaining layers use 1° (20Hz), in interlaced mode: 0.5° (10Hz), 0.25° (5Hz)
  * **multiScan165**
    * All **16 layers** support 0.5° (20Hz); in interlaced mode: 0.25° (10Hz), 0.125° (5Hz)

* **Dynamic behavior (central layers)**
  * **multiScan165** introduces a **40 Hz** mode limited to layers 4–13 for faster reaction in the main obstacle-detection band.
  * **multiScan136** scans uniformly at 20 Hz on all layers.

### Elevation angle table of multiScan 136

| Scan layer | Measuring module allocation to scan layers | DIN ISO 8855 (data output) | Physical (see following figure for visualization) |
| --- | --- | --- | --- |
| 1 | Measuring module 0 (looks downwards) | 22.7° | -22.7° |
| 2 | Measuring module 0 | 17.5° | -17.5° |
| 3 | Measuring module 0 | 12.5° | -12.5° |
| 4 | Measuring module 0 | 7.4° | -7.4° |
| 5 | Measuring module 0 | 2.5° | -2.5° |
| 6 (high resolution) | Measuring module 0 | 0° | 0° |
| 7 | Measuring module 0 | -2.4° | 2.4° |
| 8 | Measuring module 0 | -7.3° | 7.3° |
| 9 | Measuring module 1 | -12.8° | 12.8° |
| 10 | Measuring module 1 | -17.3° | 17.3° |
| 11 | Measuring module 1 | -22° | 22° |
| 12 | Measuring module 1 | -26.8° | 26.8° |
| 13 | Measuring module 1 | -31.9° | 31.9° |
| 14 (high resolution) | Measuring module 1 | -34.4° | 34.4° |
| 15 | Measuring module 1 | -37.2° | 37.2° |
| 16 | Measuring module 1 (looks upwards) | -42.8° | 42.8° |

See p. 28/29 in [this manual](https://www.sick.com/media/docs/1/11/211/operating_instructions_multiscan136_3d_lidar_sensor_en_im0104211.pdf)

![multiscan_136_elevation_000.png](../multiscan/multiscan_136_elevation_000.png)

![multiscan_136_elevation_001.png](../multiscan/multiscan_136_elevation_001.png)

### Elevation angle table of multiScan 165

| Scan layer | Measuring module allocation to scan layers | DIN ISO 8855 (data output) | Physical (see following figure for visualization) |
| --- | --- | --- | --- |
| 1 | Measuring module 0 (looks downwards) | 7.3° | -7.3° |
| 2 | Measuring module 0 | 2.4° | -2.4° |
| 3 | Measuring module 0 | 0.0° | -0.0° |
| 4 | Measuring module 0 | -2.5° | 2.5° |
| 5 | Measuring module 1 | -5.4° | 5.4° |
| 6 | Measuring module 0 | -7.4° | 7.4° |
| 7 | Measuring module 1 | -10° | 10° |
| 8 | Measuring module 0 | -12.5° | 12.5° |
| 9 | Measuring module 1 | -14.7° | 14.7° |
| 10 | Measuring module 0 | -17.5° | 17.5° |
| 11 | Measuring module 1 | -19.6° | 19.6° |
| 12 | Measuring module 0 | -22.7° | 22.7° |
| 13 | Measuring module 1 | -24.7° | 24.7° |
| 14 | Measuring module 1 | -27.3° | 27.3° |
| 15 | Measuring module 1 | -29.9° | 29.9° |
| 16 | Measuring module 1 (looks upwards) | -35.3° | 35.3° |

See p. 27/28 in [this manual](https://www.sick.com/media/docs/3/73/273/operating_instructions_multiscan165_en_im0110273.pdf)

![multiscan_165_elevation_000.png](../multiscan/multiscan_165_elevation_000.png)

![multiscan_165_elevation_001.png](../multiscan/multiscan_165_elevation_001.png)

#### Explanation of the 40 Hz Mode (multiScan165)

Each measuring module of the multiScan165 operates at **20 Hz** and transmits **data packets containing 8 scan layers**. However, in the range of **scan layers 4 to 13**, the **vertical fields of view** of the two modules overlap.

In this overlapping elevation region:

* Of the 8 layers transmitted by each module, **5 layers overlap (“interlock”) in elevation** with the corresponding 5 layers of the other module.  
* Since both modules operate **independently at 20 Hz**, but provide measurements in the **same elevation range**, and are **rotated by 180° in azimuth** relative to each other, the system receives **two complementary data streams** for these layers.
* As a result, the overlapping layers are effectively updated at **40 Hz**, because both modules contribute **20 Hz each** for the same set of 5 layers.

**In summary:**  
Each module continues to output **20 Hz × 8 layers**, but **5 of these layers** lie within the shared elevation range. Since both modules deliver 20 Hz for these layers, the effective update rate becomes **20 Hz + 20 Hz = 40 Hz** for this specific vertical segment.

### General overview

* Advantages of **multiScan136**:
  * Maximum vertical coverage.
  * General-purpose 3D perception including overhead detection.

* Advantages of **multiScan165**:
  * Uniform fine horizontal resolution across all layers.
  * Faster update rate in the central vertical region (40 Hz mode).
