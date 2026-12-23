# LMS5xx

| | |
| --- | --- |
| **Type** | 2D LiDAR |
| **Launch file** | [sick_lms_5xx.launch](../../launch/sick_lms_5xx.launch) |
| **Fields** | [Field evaluation](#field-evaluation-information) |
| **Encoder** | [Encoder support](../usage.md#encoder-support) |
| **3D model** | [sick_lms5xx.urdf.xacro](../../urdf/sick_lms5xx.urdf.xacro), macro `sick_lms_5xx` |

## Start

ROS 2 on Linux and Windows:

```sh
ros2 launch sick_scan_xd sick_lms_5xx.launch.py hostname:=192.168.0.1
```

Without ROS on Linux and Windows:

```sh
sick_generic_caller sick_lms_5xx.launch hostname:=192.168.0.1
```

`hostname` is the IP address of the device. See [Running the driver](../usage.md#running-the-driver) for the general usage and [Parameters](../usage.md#parameters) for the settings in the launch file.

## Field evaluation information

LMS5xx supports field monitoring. Fields can be configured by SOPAS ET. Once they are configured, sick_scan_xd publishes ROS messages containing the monitoring information from the lidar.

By default, field monitoring is enabled in the launch file [sick_lms_5xx.launch](../../launch/sick_lms_5xx.launch) by following settings:

```xml
<param name="activate_lferec" type="bool" value="True"/> <!-- activate field monitoring by lferec messages -->
<param name="activate_lidoutputstate" type="bool" value="True"/> <!-- activate field monitoring by lidoutputstate messages -->
<param name="activate_lidinputstate" type="bool" value="True"/> <!-- activate field monitoring by lidinputstate messages -->
```

The driver queries the field configuration from the lidar and activates field monitoring by sending cola commands `"sEN LFErec 1"` and `"sEN LIDoutputstate 1"` at startup. Field monitoring is deactivated when driver exits. During runtime, it's possible to query, activate or deactivate monitoring using ROS service ColaMsg with the following command (see section [Cola commands](../usage.md#cola-commands)):

```sh
ros2 service call /sick_lms_5xx/ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sEN LFErec 1'}" # activate LFErec messages
ros2 service call /sick_lms_5xx/ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sEN LFErec 0'}" # deactivate LFErec messages
ros2 service call /sick_lms_5xx/ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sRN LFErec'}"   # query activation status of LFErec messages
ros2 service call /sick_lms_5xx/ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sEN LIDoutputstate 1'}" # activate LIDoutputstate messages
ros2 service call /sick_lms_5xx/ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sEN LIDoutputstate 0'}" # deactivate LIDoutputstate messages
ros2 service call /sick_lms_5xx/ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sRN LIDoutputstate'}"   # query activation status of LIDoutputstate messages
ros2 service call /sick_lms_5xx/ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sEN LIDinputstate 1'}"  # activate LIDinputstate messages
ros2 service call /sick_lms_5xx/ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sEN LIDinputstate 0'}"  # deactivate LIDinputstate messages
ros2 service call /sick_lms_5xx/ColaMsg sick_scan_xd/srv/ColaMsgSrv "{request: 'sRN LIDinputstate'}"    # query activation status of LIDinputstate messages
```

LFErec and LIDoutputstate messages are defined in [LFErecMsg.msg](../../msg/LFErecMsg.msg) and [LFErecFieldMsg.msg](../../msg/LFErecFieldMsg.msg) resp. [LIDoutputstateMsg.msg](../../msg/LIDoutputstateMsg.msg) and published on the following topics: `"/sick_lms_5xx/lferec"` resp. `"/sick_lms_5xx/lidoutputstate"`.

| **Lidar** | **lferec topic** | **lidoutputstate topic** |
| --- | --- | --- |
| lms_5xx | /sick_lms_5xx/lferec | /sick_lms_5xx/lidoutputstate |

To view the field monitoring messages, run

```sh
ros2 topic echo "/sick_lms_5xx/lferec"
ros2 topic echo "/sick_lms_5xx/lidoutputstate"
```

or use rviz to visualize monitored fields and their status (see section [Visualization with rviz](#visualization-with-rviz))

The most important values of the field monitoring messages are

* `field_index` (uint8) and `field_result_mrs` (uint8) for each field of a LFErec message with result status
  * 0: invalid / incorrect,
  * 1: free / clear, or
  * 2: infringed.

* `output_state` (uint8) for each LIDoutputstate message with status 0 (not active), 1 (active) or 2 (not used).

> [!NOTE]
> Field monitoring currently supports binary cola messages only, which is the default. If cola ascii is activated, please switch back to cola binary for field monitoring.

### Visualization with rviz

The point cloud, the monitored fields and their status can be visualized using rviz. Use the [rviz configuration file](../../test/emulator/config/rviz_emulator_cfg_ros2.rviz) and run

```sh
rviz2 -d ./src/sick_scan_xd/test/emulator/config/rviz_emulator_cfg_ros2.rviz
```

Otherwise you can just add visualizations of type `/cloud/PointCloud2` and `/sick_lms_5xx/marker`:

![lms511_screenshot01.png](../lms511_screenshot01.png)

> [!NOTE]
> Some combinations of rviz, OpenGL 3, VMware and graphic card drivers may cause visualization issues. In case of missing markers, try rviz with Open GL 2 using the command

```sh
rviz2 -d ./src/sick_scan_xd/test/emulator/config/rviz_emulator_cfg_ros2.rviz --opengl 210
```
