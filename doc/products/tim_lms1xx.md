# TiM and LMS1xx

The driver contains these devices, but they are not maintained after version 3.9. Maintenance and support from SICK have been stopped.

| Device | Launch file | 3D model |
| --- | --- | --- |
| TiM240 | [sick_tim_240.launch](../../launch/sick_tim_240.launch) | [sick_tim240.urdf.xacro](../../urdf/sick_tim240.urdf.xacro), macro `sick_tim_240` |
| TiM4xx | [sick_tim_4xx.launch](../../launch/sick_tim_4xx.launch) | [sick_scan.urdf.xacro](../../urdf/sick_scan.urdf.xacro), macro `sick_tim_4xx` |
| TiM5xx | [sick_tim_5xx.launch](../../launch/sick_tim_5xx.launch) | [sick_scan.urdf.xacro](../../urdf/sick_scan.urdf.xacro), macro `sick_tim_5xx` |
| TiM7xx | [sick_tim_7xx.launch](../../launch/sick_tim_7xx.launch) | [sick_scan.urdf.xacro](../../urdf/sick_scan.urdf.xacro), macro `sick_tim_7xx` |
| TiM7xxS | [sick_tim_7xxS.launch](../../launch/sick_tim_7xxS.launch) | [sick_scan.urdf.xacro](../../urdf/sick_scan.urdf.xacro), macro `sick_tim_7xxS` |
| LMS1xx | [sick_lms_1xx.launch](../../launch/sick_lms_1xx.launch) | [sick_lms1xx.urdf.xacro](../../urdf/sick_lms1xx.urdf.xacro), macro `sick_lms_1xx` |

## Start

ROS 2 on Linux and Windows:

```sh
ros2 launch sick_scan_xd sick_tim_7xx.launch.py hostname:=192.168.0.1  # TiM7xx
```

Without ROS on Linux and Windows:

```sh
sick_generic_caller sick_tim_7xx.launch hostname:=192.168.0.1  # TiM7xx
```

`hostname` is the IP address of the device. See [Running the driver](../usage.md#running-the-driver) for the general usage and [Parameters](../usage.md#parameters) for the settings in the launch file.
