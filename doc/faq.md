# FAQ

Also see closed issues [https://github.com/SICKAG/sick_scan_xd/issues](https://github.com/SICKAG/sick_scan_xd/issues).

## How to fix "Failed to open TCP connection"?

A TCP connection is needed to receive scan data from a lidar, which requires an appropriate network setup.
Common errors when establishing the TCP connection and possible solutions are described below.
If you encounter network errors like

```bash
"ERROR: Tcp::open: Failed to open TCP connection to 192.168.0.1, aborting."
```

follow these recommendations.

Most lidars have the default IP address 192.168.0.1. It is highly recommended to use a static IPv4 network with IP addresses 192.168.x.y. PC and lidar should use the same subnet.

* Example IP address of the lidar: 192.168.0.1 (default)
* Example IP address of the PC running sick_scan_xd: 192.168.0.100
* Avoid using DHCP

The IP address of the PC running sick_scan_xd and the lidar must not be identical!

Use `ifconfig -a` on Linux resp. `ipconfig /all` on Windows to view network settings and local IP addresses.

1. Try to ping your device:

    ```bash
      ping 192.168.0.1
    ```

2. Disconnect your device and retry ping

    ```bash
      ping 192.168.0.1
    ```

   The result of ping contains a pattern like

    ```bash
        ... Destination Host Unreachable
    ```

3. Reconnect your device and try to ping:

    ```bash
      ping 192.168.0.1
    ```

If the IP addresses are unknown try to find the IP addresses of your PC and your lidar in your subnet:

1. Install fping: `apt-get install fping`
2. Scan your network (for example, subnet 192.168.10.0/24): `fping -a 192.168.0.1\24` to search for all IP addresses from 192.168.0.0 to 192.168.0.255.

The result is similar to:

```bash
192.168.0.4 is alive
192.168.0.22 is alive
```

and a lot of unreachable entries. In the example the IP address 192.168.0.4 is the MRS1000 and the IP address 192.168.0.22 is the computer running linux. Check this with `ifconfig|grep 192.168.0.22`.

We recommend to use wired Ethernet. On Ubuntu, use the "Wired Settings" menu to check the network profile. Network profiles sometimes change automatically when multiple profiles are in use or the lidar has been switched off and on.

![network_setup_02.png](screenshots/network_setup_02.png)

The [SOPAS Engineering Tool](https://www.sick.com/de/en/catalog/digital-services-and-solutions/software/sopas-engineering-tool/p/p367244) (SOPAS ET) allows a detailed lidar configuration incl. network settings.

![network_setup_01.png](screenshots/network_setup_01.png)

We recommend to use SOPAS ET in case of network problems or to change the lidars network configuration. The operation manual contains further details.

Network tools can help in case of connection errors. Examples are:

* `ping <lidar-ip-address>` to check if the lidar is reachable
* `fping -a 192.168.0.1\24` to see IP addresses available in the subnet
* `netcat <lidar-ip-address> <lidar-tcp-port>` to read or write network data
* `wireshark` to monitor and record the network traffic between PC and lidar.
* `sudo ufw status` to see if a firewall is active. If active, disable firewalls with `sudo ufw disable`.

## How to run multiple sensors concurrently?

To support multiple sensors, sick_scan_xd has to be started multiple times, with one sick_scan_xd-node for each sensor. See [Start multiple devices / nodes](usage.md#start-multiple-devices--nodes) for details.

## What to do if the driver restarts again and again after "sFA" message?

The behavior is intentional. The error message "sFA" can be caused by faulty configuration or errors in the lidar. Correct operation after this error message is not guaranteed. In this case, the driver restarts itself. It is recommended to identify and correct the error using its error number ("`sFA<hexcode>`"). The SOPAS error codes are listed in the manual.

## What to do if the driver restarts after a timeout error?

The sick_scan_xd driver changes the communication protocol and restarts after a timeout error.
The use of binary communication (Cola-B) is highly recommended due to better compatibility, lower network traffic and general support.
Recommendation:

1. Set parameter "use_binary_protocol" to "true" in the launch file, and
2. Set the lidar communication mode with the SOPAS ET software to binary and save this setting in the scanner's EEPROM.

## How can I create a ROS 2 node in python to run sick_generic_caller from a launch.py file?

Example to launch a LMS5xx node in ROS 2:

```python
    sick_scan_pkg_prefix = get_package_share_directory('sick_scan_xd')
    lms5xx_launch_file_path = os.path.join(sick_scan_pkg_prefix, 'launch/sick_lms_5xx.launch')
    lms5xx_node = Node(
        package='sick_scan_xd',
        executable='sick_generic_caller',
        output='screen',
        arguments=[
            lms5xx_launch_file_path,
            'nodename:=/lidars/lms5xx_top',
            'hostname:=192.168.0.110',
            'cloud_topic:=/lidars/lms5xx_top/cloud',
            'frame_id:=lms5xx_top'
        ]
    )
```

Thanks to user JWhitleyWork.

## What timestamp is provided in the point cloud and laserscan messages?

Details about timestamps are given in [Timestamps and synchronization (Software PLL)](usage.md#timestamps-and-synchronization-software-pll).

In a nutshell:
The lidars do not work with absolute time stamps but with "ticks". There are two types of tick timestamps:

* Tick timestamps for the generation
* Tick timestamps for sending the message

To match the tick timestamps against the system time, a straight line equation is estimated via the so-called software PLL, which can be used to calculate from the system time to the ticks in the lidar (and vice versa). The assumption is that the tick timestamp for sending the message corresponds to the system time when receiving the message. In reality there will be a tiny delay here. This delay can be ignored.
With the help of this straight line equation, one can now calculate the system time at which the data is generated in the lidar.

Summary:

1. lidar: stamp with ticks the generation (first shot in the scan) (TICK_GEN)
2. lidar: stamp with ticks the sending of the scan message (TICK_TRANSMIT)
3. PC: Stamp with system time the receiving of the message
4. PC: Calculate back to system time of generation:
System time of generation = System time of receiving - (TICK_TRANSMIT - TICK_GEN)/TICK_FREQUENCY

## Why does sick_scan_xd publish laserscan messages with multiple frame ids?

By default, an echo filter is activated in the multiScan100 and picoScan100 launch file. This echo filter suppresses multiple echos, e.g. echos from an object and a protective glass pane. The default configuration is "last echo only". In this case (i.e. one echo only), the fullframe laserscan messages on topic scan_fullframe all have identical frame ids for each layer, i.e. "world_\<layer\>". For the multiScan100 lidars with 16 layers, sick_scan_xd publishes laserscan messages with frame ids "world_1", "world_2" up to "world_16". For picoScan100 lidars with 1 layer, there is just one frame id "world_1".
In case of multiple echos (i.e. echo filter is deactivated), each echo is published by a laserscan message with different frame ids "world_\<layer\>_\<echo_idx\>". For picoScan100 lidars with 3 echos, there are 3 frame ids "world_1_0", "world_1_1", "world_1_2" published. For multiScan100 lidars with 16 layers and 3 echos, there are 48 different frame ids published "world_1_0", "world_1_1", "world_1_2", "world_2_0", "world_2_1", "world_2_2", ... , "world_16_0", "world_16_1", "world_16_2".
This behaviour is intended, since a laserscan message can not contain multiple ranges for a single scan point at one azimuth angle. Therefore, there have to be different laserscan messages for each layer and each echo. Layer and echo of a laserscan message are identified by the frame id.

## The compiler reports errors in file `/opt/ros/<distro>/include/sick_scan_xd`. What can I do?

If sick_scan_xd was previously installed using `apt-get install ros-<distro>-sick-scan`, you have to remove previous versions using `apt-get purge ros-<distro>-sick-scan`. Run the following steps for a complete rebuild:

1. Run `sudo apt-get purge ros-<distro>-sick-scan` (e.g. `sudo apt-get purge ros-humble-sick-scan`) to remove previously installed sick_scan-packages
2. Remove the folders sick_scan_xd/build, sick_scan_xd/build_isolated, sick_scan_xd/devel, sick_scan_xd/devel_isolated, sick_scan_xd/install and sick_scan_xd/install_isolated
3. Rebuild

## cmake cannot find diagnostic_updater. What can I do?

On ROS 2 humble the package diagnostic_updater needs to be installed by

```sh
sudo apt-get update
sudo apt-get install ros-$ROS_DISTRO-diagnostic-updater # install diagnostic_updater
# E.g. to install diagnostic_updater on humble, run
# sudo apt-get install ros-humble-diagnostic-updater
```

## rviz only shows a grey point cloud. What can I do?

Check in the launch file that the intensity flag is set to True.

## rviz shows a grey point cloud and the size of points can not be adjusted. What can I do?

This typically happens if Linux runs in a virtual machine and OpenGL is not fully supported there. rviz then uses a fallback and deactivates the colors.
Also, changing the "Size" and "Style" display in rviz has no effect on the display of the point cloud data.
The problem can be avoided by starting rviz with the following sequence:

```sh
export LIBGL_ALWAYS_SOFTWARE=1
rviz2
```

## rviz2 on Ubuntu 24 with ROS 2 jazzy crashes immediately after start. How to fix this?

This can be a "wayland vs. X11 problem". Try `export QT_QPA_PLATFORM=xcb` before starting rviz2. See <https://github.com/ros-visualization/rviz/issues/1442#issuecomment-553900795> and <https://blog.martin-graesslin.com/blog/2015/07/porting-qt-applications-to-wayland/> for further information.

## The angular resolution or the scanning frequency is lower than expected. Any ideas?

Possibly mean or median filters are activated. Use SOPAS ET to deactivate them and store this settings permanent on the device, see picture.

![Sopas_filter](tim5xxx_filter.PNG)

Mean or median filters decrease the lidar frequency. Check and configure filter settings with SOPAS ET or deactivate them in the launch file (MRS1000, LMS1000, LMS4000, LRS4000 only):

```xml
<param name="lfp_meanfilter" type="int" value="-1" /> <!-- MRS1xxx, LMS1xxx, LMS4xxx, LRS4xxx: lfp_meanfilter<0: do not apply, lfp_meanfilter==0: deactivate LFPmeanfilter, lfp_meanfilter>0: activate LFPmeanfilter with lfp_meanfilter = number of scans -->
<param name="lfp_medianfilter" type="int" value="-1" /> <!-- MRS1xxx, LMS1xxx, LMS4xxx, LRS4xxx: lfp_medianfilter<0: do not apply, lfp_medianfilter==0: deactivate LFPmedianfilter, lfp_medianfilter==1: activate LFPmedianfilter -->
```

By default, filter settings are not overwritten, i.e. the filter settings stored in the lidars EEPROM apply (factory defaults resp. SOPAS ET filter settings).

## Independent of the configuration, the LMS1000 point cloud always displays 0.75 [deg] angular resolution?

Using higher resolutions the LMS1000 sends scan data interlaced. See [LMS1000 / MRS1000](products/lms1000_mrs1000.md#angular-resolution-and-interlaced-scans) for details.

## My device does not use the default IP address. What shall I do?

There are two options doing this:

Permanently: Replace the following entry with your IP address.

```bash
  <param name="hostname" type="string" value="192.168.0.1" />
```

Temporarily: Use a command line argument in addition to the launch file argument:

```bash
   hostname:=192.168.0.2
```

## During start the error "no answer received after 5000 ms" appears. What can I do?

Full error:

```bash
no answer received after 5000 ms. Maybe SOPAS mode is wrong.
```

In this case the driver tries to start the device in binary mode. If this is not possible, warnings and error messages are generated.
The driver switches the device from ASCII mode to binary mode and then restarts communication. The messages can therefore be ignored.
For a long-term solution, we recommend switching from ASCII to binary communication with SOPAS ET under Windows.

## How to process data with my own methods?

Search for keyword "PUBLISH_DATA:" in the code and replace the code for writing jpeg-files and CSV-files with your own source code.

## Occasionally, no scan data appear, but the lidar is still reachable (ping). What can I do?

This is likely to be a data capture issue. In any case it's recommend (if not already set) to use SOPAS-Binary instead of SOPAS-ASCII, because here the data rate is lower. In addition, the following measures can help to determine the source of the problems:

* Exchange the cables to the lidar(s) incl. the network cables
* Exchange the power supply to the lidar(s)
* Avoidance of interconnection of other components (like switch etc.)
* Upgrade hardware and firmware of devices (if new versions available)

If it is not a hardware problem (e.g. cable), check if there are other software components using the network interface. If there are still problems, use Wireshark to see if there are any communication problems reported. Wireshark can export the recorded network traffic as text (see screenshot). Search for entries like "LMDscandata" in the generated text file. This marks the beginning of a new scan message.
You can then compare the order of the timestamps of these packets to see if there were any failures.

![Wireshark screenshot](https://user-images.githubusercontent.com/33296049/124088216-01aa2280-da53-11eb-91ae-2b88b37e08eb.png)

## On Windows with ROS, cmake complains "python_d.exe not found" when running rosidl generator. How to fix this?

Copy python.exe to python_d.exe in the python folder.

## I see curved lines on a straight wall. Why?

This effect occurs when the lidar has multiple planes that are tilted up or down. In this case, the laser beams of this plane do not lie on a flat plane. Rather, the beams lie on a cone. If the laser beams then hit a wall, the result is a curved course of the lidar points. If the lidar is horizontal and the wall is vertical, this is a hyperbola (see following figure):

![cone_section](cone_section.png)

This image is generated using the website <https://www.intmath.com/plane-analytic-geometry/conic-sections-summary-interactive.php>.

## How should I interpret the scan rate and lidar resolution from the manual?

The angular resolution and scan frequency is configurable in many lidars such as the LRS4000 or MRS1000. Depending on the lidar type, angular resolution and scan frequency can be set in the launch file either via the parameter "scan_cfg_list_entry" or the parameters "ang_res" and "scan_freq". Angular resolution and scan frequency are not independent of each other. If no default settings are used, the values must be selected according to the manual for the respective lidar and set in launch file.
An increase in resolution is achieved by interlacing by a factor of N. This means that N consecutive scans are rotated by a constant angular offset. Each scan in itself still has the physically given angular resolution and frequency. By concatenating N interlaced scans, the angular resolution is increased by the factor N.
Example: The default setting of an MRS1000 is 0.25 degrees horizontal angular resolution at 50 Hz scan frequency without interlacing and an angular range of 275 degrees in total. I.e. each scan measures the distance at the hor. angles `..., 0.000, 0.250, 0.500, 0.750, ...`.
If 0.125 degrees horizontal angular resolution is configured at 25 Hz scan frequency, the scans are performed with 2 times interlacing (N=2). Every 2nd scan is horizontally shifted by 0.125 degrees. I.e. each scan measures alternately at the hor. angles ` ..., 0.000, 0.250, 0.500, 0.750, ... ` and ` ... , 0.125, 0.375, 0.625, 0.875 ... `. 50 single scans per second resp. 25 interlaced scans per second are sent.
If 0.0625 degrees horizontal angular resolution at 12.5 Hz scan frequency is configured, the scans are performed with 4 times interlacing (N=4). Successive scans are shifted horizontally by 0.0625 degrees each. That is, each scan measures alternately at the hor. angles ` ..., 0.000, 0.250, 0.500, 0.750, ... `, `... , 0.0625, 0.3125, 0.5625, 0.8125 ...`, `... , 0.125, 0.375, 0.625, 0.875 ...` and `... , 0.1875, 0.4375, 0.6875, 0.9375 ...`. 50 single scans per second resp. 12.5 interlaced scans per second are sent.
In interlacing mode, laser scan and point cloud messages are published interlaced, too. In rviz, the higher angular resolution is clearly visible when the decay time is increased.
With a scan frequency of 50 Hz and 4 active layers, the lidar will send a new scan line each 0.02 seconds. Each layer is scanned after 0.08 seconds resp. with 12.5 Hz (4 layers multiplied by 12.5 Hz = 50 Hz scan frequency). The point cloud accumulates all active layers and is therefore published with 12.5 Hz (i.e. scan frequency divided by number of layers).
If you check the publishing rate of the point cloud messages of a MRS1000, you will measure 12.4 Hz, since the scans of 4 layers are accumulated in 1 point cloud message (50 hz scan frequency divided by 4 layers = 12.5 Hz point cloud publishing frequency). The resolution of each single point cloud message is 0.125 degree. Only by interleaving 4 consecutive messages you get the high resolution of 0.0625 `deg`.

See [LMS1000 / MRS1000](products/lms1000_mrs1000.md#angular-resolution-and-interlaced-scans) for further information.

## In Windows debug version the compiler does not stop at breakpoints. What to do?

* Use the Debug Version
* Add `/Zi` to compiler settings
* Disable optimization

See `https://stackoverflow.com/questions/865546/generating-symbols-in-release-binaries-with-visual-studio` for details.

## sick_scan_xd seems to drop packages, when sending msgpacks. What to do?

There can be a number of reasons for dropped messages (udp or msgpacks). Besides slow network connection, there can be other pitfalls depending on the system:
If Linux or Windows is running in a virtual machine, make sure UDP port 2115 is forwarded. See [Firewall configuration](products/multiscan_picoscan.md#firewall-configuration).
Depending on ROS 2 system settings, log messages might be buffered. To see all log messages of sick_generic_caller, terminate sick_scan_xd/sick_generic_caller (Ctrl-C or kill) and view the ROS log file by `cat ~/.ros/log/sick_scan_*.log`

## How can I convert a pcapng-file with scan data to a msgpack- or json-file?

Run the following steps:

* Install python MSGPACK package with `pip install msgpack`
* Play the pcapng-file using multiscan_pcap_player.py
* Receive and convert to MSGPACK using multiscan_receiver.py
* Convert to json using a messagepack-to-json online-converter

Linux example:

```sh
pushd sick_scan_xd/test/python
python3 multiscan_receiver.py &
python3 multiscan_pcap_player.py --pcap_filename=../emulator/scandata/20210929_multiscan_token_udp.pcapng
mv ./multiscan_dump_12472.msgpack     20210929_multiscan_token_udp.msgpack
mv ./multiscan_dump_12472.msgpack.hex 20210929_multiscan_token_udp.msgpack.hex
popd
```

Then paste the content of file `20210929_multiscan_token_udp.msgpack.hex` in a messagepack-to-json online-converter and save the json-output.

Windows example:

```bat
pushd sick_scan_xd\test\python
python --version
REM Convert 20220915_multiscan_msgpack_output.pcapng (16-bit RSSI record) to msgpack resp. json
del /f/q multiscan_dump*.msgpack
del /f/q multiscan_dump*.msgpack.hex
start python multiscan_receiver.py
python multiscan_pcap_player.py --pcap_filename=../emulator/scandata/20220915_multiscan_msgpack_output.pcapng --udp_port=2115
move /y .\multiscan_dump_23644.msgpack     20220915_multiscan_msgpack_output.msgpack
move /y .\multiscan_dump_23644.msgpack.hex 20220915_multiscan_msgpack_output.msgpack.hex
REM Convert 20210929_multiscan_token_udp.pcapng (8-bit RSSI record) to msgpack resp. json
del /f/q multiscan_dump*.msgpack
del /f/q multiscan_dump*.msgpack.hex
start python multiscan_receiver.py
python multiscan_pcap_player.py --pcap_filename=../emulator/scandata/20210929_multiscan_token_udp.pcapng --verbose=0
move /y .\multiscan_dump_12472.msgpack     20210929_multiscan_token_udp.msgpack
move /y .\multiscan_dump_12472.msgpack.hex 20210929_multiscan_token_udp.msgpack.hex
del /f/q multiscan_dump*.msgpack
del /f/q multiscan_dump*.msgpack.hex
popd
```

Then paste the content of files `20220915_multiscan_msgpack_output.msgpack.hex` resp. `20210929_multiscan_token_udp.msgpack.hex` in a messagepack-to-json online-converter and save the json-output.

## Windows ROS2: AMENT_PREFIX_PATH problem

**Message:**  `The path 'C:\dev\ros2_humble' in AMENT_PREFIX_PATH doesn't exist`
**Cause:** Environment still references an old Humble installation.  
**Fix:**

```bat
set AMENT_PREFIX_PATH=
set CMAKE_PREFIX_PATH=
call C:\pixi_ws\ros2-windows\setup.bat
```

## Windows ROS2: CMAKE_PREFIX_PATH incomplete

**Message:** `Could not find package ...` or `rclcpp not found`

**Cause:** Visual Studio and ROS 2 setup scripts not sourced.  

**Fix:**

```bat
call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=amd64
call C:\pixi_ws\ros2-windows\setup.bat
echo %CMAKE_PREFIX_PATH%
```

Ensure the output includes `C:\pixi_ws\ros2-windows`.

## Windows ROS2: Mixed ROS 2 installations

**Message:** Build fails or wrong include paths when mixing Humble and Jazzy.

**Cause:** Mixing multiple ROS 2 versions in one session.  

**Fix:**  Only use **one** ROS 2 distribution per terminal.  
If switching, clear variables:

```bat
set AMENT_PREFIX_PATH=
set CMAKE_PREFIX_PATH=
```

Then source only Lyrical:

```bat
call C:\pixi_ws\ros2-windows\setup.bat
```

## Windows ROS2: Header not found

**Message:** `fatal error: rclcpp/rclcpp.hpp: No such file or directory`  

**Cause:** ROS 2 environment not sourced before building.

**Fix:**

```bat
call C:\pixi_ws\ros2-windows\setup.bat
```

Then rebuild your workspace.

## Windows ROS2: colcon or ros2 command not found

**Message:** `'colcon' is not recognized as an internal or external command`  

**Cause:** The Pixi environment is not active.  

**Fix:**

```bat
pixi shell pixi_ros2_lyrical
```

## Windows ROS2: Clean build issues

**Message:** CMake or colcon cache errors.  

**Cause:** Old build artifacts conflicting with new settings.

**Fix:**

```bat
rmdir /s /q build install log  2>nul
colcon build --event-handlers console_direct+
```

## Windows ROS2: Software PLL shows a lot of error messages

**Message:** For picoScan or multiScan the Software PLL throws a lot of error message.

**Cause:** Timestamp mechanism differs between Windows and Linux.

**Fix:** Modify the needed launch file by modification of the following entry:

```bat
        <param name="tick_to_timestamp_mode" type="int" value="2"/>
```

## Windows ROS2: Build fails with "C1060: compiler is out of heap space"

**Message:** Build of sick_scan_xd fails on Windows with errors like "fatal error C1060: compiler is out of heap space".

**Cause:** The MSVC compiler runs out of memory due to large translation units and parallel compilation.

**Fix:** Reduce build parallelism to limit memory usage:

```bat
set CMAKE_BUILD_PARALLEL_LEVEL=1
colcon build --executor sequential
```

## Windows ROS2: Pixi Cache

**Cause:** The default ROS environment was modified. These changes persist even if you reinstall your environment.  
**Fix:** Pixi stores installation packages in  
`C:\Users\<username>\AppData\Local\rattler`.  
Delete (or rename) this directory to force Pixi to download fresh packages from the internet.

## Windows ROS2: ConnectionResetError: [WinError 10054]

**Cause:** If you see the following error:

```txt
ConnectionResetError: [WinError 10054] An existing connection was forcibly closed by the remote host
```

it indicates that the ROS daemon is not accepting the request.  
**Fix:**
In this case, run commands such as `ros2 topic list` with the `--no-daemon` option.  
Example: `ros2 topic list --no-daemon`

## Troubleshooting and technical support

Check the following steps for general troubleshooting:

1. Check device IP in the launch file.
2. Check Ethernet connection to device with netcat e.g. `nc -z -v -w5 $SCANNERIPADDRESS 2112`. For further details about setting up the correct IP settings see [Test connection (Linux)](usage.md#test-connection-linux).
3. View node startup output whether the IP connection could be established.
4. Check the device status using the LEDs on the device. The LED codes are described in the operating instructions of the device.
5. Further testing and troubleshooting information can found in [CONTRIBUTING](../CONTRIBUTING.md) section testing.
6. If you stop the device in your debugging IDE or by other hard interruption (like Ctrl-C), you must wait until 60 sec. before the device is up and running again. During this time the device may reconnect before becoming available again. If you do not wait this waiting time you could see one of the following messages: TCP connection error or Error-Message 0x0d
7. Amplitude values in rviz: If you see only one color in rviz try the following: Set the min/max-Range of intensity display in the range `0...200` and switch on the intensity flag in the launch file.
8. In case of network problems check your own IP address and the IP address of your device (by using SOPAS ET).
   * List of own IP-addresses: ifconfig|grep "inet addr"
   * Try to ping device IP address (used in launch file)
9. If the driver stops during init phase please stop the driver with ctrl-c and restart (could be caused due to protocol ASCII/Binary cola-dialect)

In case of technical support please open a new [issue](https://github.com/SICKAG/sick_scan_xd/issues). For optimal support, add the following information to your request:

 1. Device model name,
 2. Ros node startup log,
 3. Device configuration (.sopas or .json file)

In case of application support please use [https://support.sick.com](https://support.sick.com).
