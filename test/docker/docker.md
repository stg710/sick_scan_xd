# Build and run sick_scan_xd in a docker container

This file describes how to build and run sick_scan_xd in a docker container on Linux.

## Table of Contents

- [Install docker on Linux](#install-docker-on-linux)
- [Build and run all sick_scan_xd dockertests on Linux](#build-and-run-all-sick_scan_xd-dockertests-on-linux)
- [Testing](#testing)
- [Install docker on Windows](#install-docker-on-windows)
- [Build and run sick_scan_xd dockertests on Windows](#build-and-run-sick_scan_xd-dockertests-on-windows)

## Install docker on Linux

Run the following steps to install and run docker on Linux:

1. Install Docker: 
   * Follow the instructions on https://docs.docker.com/desktop/install/ubuntu/,
   * or (more recommended) install Docker without Docker Desktop by running
      ```
      pushd /tmp
      curl -fsSL https://get.docker.com -o get-docker.sh
      sudo sh get-docker.sh
      sudo usermod -aG docker $USER
      popd
      ```

2. Reboot
    
3. Quicktest: Run 
    ```
    docker --version
    docker info
    docker run hello-world
    ```

4. Optionally install pandoc to generate html reports:
    ```
   sudo apt-get install pandoc
    ```

5. Optionally start "Docker Desktop" if installed (not required). Note:
   * "Docker Desktop" is not required to build and run sick_scan_xd in docker container, and
   * depending on your system, it runs qemu-system-x86 with high cpu and memory load.


## Build and run all sick_scan_xd dockertests on Linux 

Script `run_all_dockertests_linux.bash` in folder `sick_scan_xd/test/docker` builds docker images for x64, ROS 2 on Linux und runs all dockertests:

```
# Create a workspace folder (e.g. sick_scan_ws or any other name) and clone the sick_scan_xd repository:
mkdir -p ./sick_scan_ws/src
cd ./sick_scan_ws/src
git clone -b remove-retired-lidar-drivers https://github.com/stg710/sick_scan_xd.git
# Build and run all sick_scan_xd docker images and tests:
cd sick_scan_xd/test/docker
sudo chmod a+x ./*.bash
./run_all_dockertests_linux.bash
echo -e "docker test status = $?"
```

After successful build and run, the message **SUCCESS: sick_scan_xd docker test passed** will be displayed. 
Otherwise an error message **ERROR: sick_scan_xd docker test FAILED** is printed.

Dockerfiles to create linux docker images are provided in folder sick_scan_xd/test/docker/dockerfiles:

|Dockerfile|System|
|----------|------|
| dockerfile_linux_x64_develop | ubuntu 22.04 + cmake + python modules |
| dockerfile_linux_ros2_humble_develop | ubuntu 22.04 + ROS2 humble + python modules |
| dockerfile_sick_scan_xd/linux_x64 | linux_x64_develop + sick_scan_xd |
| dockerfile_sick_scan_xd/ros2_humble | linux_ros2_humble_develop + sick_scan_xd |

## Testing

The docker container currently supports sick_scan_xd testing with ROS 2 Humble on Linux with a multiScan, picoScan and MRS-1xxx emulators. Python script [sick_scan_xd_simu.py](python/sick_scan_xd_simu.py) runs the following steps to verify sick_scan_xd:
It
* starts a tiny sopas test server to emulate sopas responses of a multiScan, picoScan or MRS-1xxx,
* launches sick_scan_xd,
* starts rviz to display pointclouds and laserscan messages,
* replays UDP packets with scan data, which previously have been recorded and converted to json-file,
* receives the pointcloud-, laserscan- and IMU-messages published by sick_scan_xd,
* compares the received messages to predefined reference messages,
* checks against errors and verifies complete and correct messages, and
* returns status 0 for success or an error code in case of any failures.


#### Test configuration

Test cases are configured by jsonfile. Currently sick_scan_xd provides configuration files for docker tests for the following lidars:
* multiScan docker test: [multiscan_compact_test01_cfg.json](data/multiscan_compact_test01_cfg.json)
* picoScan docker test: [picoscan_compact_test01_cfg.json](data/picoscan_compact_test01_cfg.json)
* LMS-1xx docker test: [lms1xx_test01_cfg.json](data/lms1xx_test01_cfg.json)
* LMS-1xxx docker test: [lms1xxx_test01_cfg.json](data/lms1xxx_test01_cfg.json)
* LMS-4xxx docker test: [lms4xxx_test01_cfg.json](data/lms4xxx_test01_cfg.json)
* LMS-5xx docker test: [lms5xx_test01_cfg.json](data/lms5xx_test01_cfg.json)
* LRS-4xxx docker test: [lrs4xxx_test01_cfg.json](data/lrs4xxx_test01_cfg.json)
* MRS-1xxx docker test: [mrs1xxx_test01_cfg.json](data/mrs1xxx_test01_cfg.json)
* RMS-xxxx docker test: [rmsxxxx_test01_cfg.json](data/rmsxxxx_test01_cfg.json)
* TiM-240 docker test: [tim240_test01_cfg.json](data/tim240_test01_cfg.json)
* TiM-4xx docker test: [tim4xx_test01_cfg.json](data/tim4xx_test01_cfg.json)
* TiM-5xx docker test: [tim5xx_test01_cfg.json](data/tim5xx_test01_cfg.json)
* TiM-7xx docker test: [tim7xx_test01_cfg.json](data/tim7xx_test01_cfg.json)
* TiM-7xxS docker test: [tim7xxs_test01_cfg.json](data/tim7xxs_test01_cfg.json)

To execute these test cases in a linux humble docker container, run the following example commands:
```
# Test sick_scan_xd against multiScan emulator
docker run -it --name sick_scan_xd_container_multiscan_compact_test01 -v /tmp/.X11-unix:/tmp/.X11-unix --env=DISPLAY -w /workspace sick_scan_xd/ros2_humble python3 ./src/sick_scan_xd/test/docker/python/sick_scan_xd_simu.py --ros=humble --cfg=./src/sick_scan_xd/test/docker/data/multiscan_compact_test01_cfg.json
# Test sick_scan_xd against multiScan emulator
docker run -it --name sick_scan_xd_container_picoscan_compact_test01 -v /tmp/.X11-unix:/tmp/.X11-unix --env=DISPLAY -w /workspace sick_scan_xd/ros2_humble python3 ./src/sick_scan_xd/test/docker/python/sick_scan_xd_simu.py --ros=humble --cfg=./src/sick_scan_xd/test/docker/data/picoscan_compact_test01_cfg.json
# Test sick_scan_xd against MRS-1xxx emulator
docker run -it --name sick_scan_xd_container_mrs1xxx_test01 -v /tmp/.X11-unix:/tmp/.X11-unix --env=DISPLAY -w /workspace sick_scan_xd/ros2_humble python3 ./src/sick_scan_xd/test/docker/python/sick_scan_xd_simu.py --ros=humble --cfg=./src/sick_scan_xd/test/docker/data/mrs1xxx_test01_cfg.json
```

Use the configuration files as a template for new test cases resp. different lidars if required.

Visualization with rviz is deactivated by default. Use sick_scan_xd_simu.py option `--run_rviz=1` to activate rviz visualization for development or debugging.

#### Configuration of error testcases

In addition to the test cases above, some exemplary error test cases are provided for docker tests:
* multiScan error test: [multiscan_compact_errortest01_cfg.json](data/multiscan_compact_errortest01_cfg.json) - this test case simulates a multiScan error (lidar does not send scan data)
* picoScan error test: [picoscan_compact_errortest01_cfg.json](data/picoscan_compact_errortest01_cfg.json) - this test case simulates a network error (picoScan not reachable, no tcp connection and lidar does not respond to sopas requests)

Note that these configurations causes the docker test to fail and result in the status **TEST FAILED**.

#### Data export from docker container

Use command `docker cp <container_id>:<src_path> <local_dst_path>` to export all sick_scan_xd logfiles from the docker container:
```
# Export sick_scan_xd output folder from docker container to local folder ./log/sick_scan_xd_simu
docker ps -a # list all container
mkdir -p ./log
docker cp $(docker ps -aqf "name=sick_scan_xd_container_multiscan_compact_test01"):/workspace/log/sick_scan_xd_simu ./log
docker cp $(docker ps -aqf "name=sick_scan_xd_container_picoscan_compact_test01"):/workspace/log/sick_scan_xd_simu ./log
docker cp $(docker ps -aqf "name=sick_scan_xd_container_mrs1xxx_test01"):/workspace/log/sick_scan_xd_simu ./log
```

After successfull test and data export, the sick_scan_xd container can be deleted by
```
docker rm $(docker ps -aqf "name=sick_scan_xd_container_multiscan_compact_test01")
docker rm $(docker ps -aqf "name=sick_scan_xd_container_picoscan_compact_test01")
docker rm $(docker ps -aqf "name=sick_scan_xd_container_mrs1xxx_test01")
```

Alternatively, use command `docker rm $(docker ps -aq)` to delete all docker container.

#### Test reports

Each docker test saves logfiles and jsonfiles and generates a test report in logfolder `/workspace/log/sick_scan_xd_simu/<date_time>` with `<date_time>` in format `<YYYYMMDD_hhmmss>`. Script `run_dockerfile_linux_ros2_humble_sick_scan_xd.bash` runs all docker tests and converts the test reports to html with pandoc. Use the commands above to copy the logfolder from the docker container to your local host and open file `log/sick_scan_xd_simu/sick_scan_xd_testreport.md.html` in a browser. The following screenshot shows a test summary and a test report of a successful multiscan docker test:

![docker_test_summary_example01.png](screenshots/docker_test_summary_example01.png)
![docker_test_report_example01.png](screenshots/docker_test_report_example01.png)

#### Data preparation

Both scan data and reference messages must be prepared and provided for testing sick_scan_xd. 

Scan data are normally recorded by wireshark and converted to json. They are replayed by [multiscan_pcap_player.py](../python/multiscan_pcap_player.py) resp.[sopas_json_test_server.py](../python/sopas_json_test_server.py) during testing to emulate a lidar.

Reference messages are used to verify the pointcloud-, laserscan- and optional IMU-messages published by sick_scan_xd. They can be generated by saving the messages of a successful test. In this case the messages must be manually checked e.g. by using rviz. Make sure that the messages saved as a reference are correct, i.e. rviz displays the pointclouds and laserscans correctly and consistent with the real scene observed by the lidar.

This section describes how to record and convert these data.

##### Scan data preparation

Run the following steps to prepare scan data for sick_scan_xd testing:

1. Record scan data using wireshark:
   * Install sick_scan_xd
   * Connect the lidar, e.g. multiscan
   * Start wireshark
   * Run sick_scan_xd, e.g. on Linux with ROS 2 by `ros2 launch sick_scan_xd sick_multiscan.launch.py hostname:="192.168.0.1" udp_receiver_ip:="192.168.0.100"`
   * Check pointclouds and laserscans with `rviz`
   * Save the network traffic in a pcapng-file by wireshark

2. For multiScan and picoScan: Play the pcapng-file for a short time (e.g. 1 second) using [multiscan_pcap_player.py](../python/multiscan_pcap_player.py) and save udp packets in a json file. 
   
   Example to convert the recorded pcapng-file `20231009-multiscan-compact-imu-01.pcapng` to json-file `multiscan_compact_test01_udp_scandata.json`:
   ```
   python3 ./src/sick_scan_xd/test/python/multiscan_pcap_player.py --pcap_filename=./src/sick_scan_xd/test/emulator/scandata/20231009-multiscan-compact-imu-01.pcapng --udp_port=-1 --repeat=1 --verbose=0 --filter=pcap_filter_multiscan_hildesheim --max_seconds=1 --save_udp_jsonfile=./src/sick_scan_xd/test/docker/data/multiscan_compact_test01_udp_scandata.json
   ```

   Example to convert the recorded pcapng-file `20230911-picoscan-compact.pcapng` to json-file `picoscan_compact_test01_udp_scandata.json`:
   ```
   python3 ./src/sick_scan_xd/test/python/multiscan_pcap_player.py --pcap_filename=./src/sick_scan_xd/test/emulator/scandata/20230911-picoscan-compact.pcapng --udp_port=-1 --repeat=1 --verbose=0 --filter=pcap_filter_multiscan_hildesheim --max_seconds=1 --save_udp_jsonfile=./src/sick_scan_xd/test/docker/data/picoscan_compact_test01_udp_scandata.json
   ```

3. For lidars using SOPAS LMDscandata over TCP (e.g. MRS-1xxx): Convert the the pcapng-file to json file with [pcap_json_converter.py](../pcap_json_converter/pcap_json_converter.py).
   Example for MRS-1xxx:
   ```
   python3 ./src/sick_scan_xd/test/pcap_json_converter/pcap_json_converter.py --pcap_filename=./src/sick_scan_xd/test/emulator/scandata/20211201_MRS_1xxx_IMU_with_movement.pcapng
   mv ./src/sick_scan_xd/test/emulator/scandata/20211201_MRS_1xxx_IMU_with_movement.pcapng.json ./src/sick_scan_xd/test/docker/data/mrs1xxx_test01_tcp_data.json
   ``` 

##### Generation of reference messages

Run the following steps to generate reference messages for sick_scan_xd testing:

   ```
   source /opt/ros/humble/setup.bash
   source ./install/setup.bash
   rviz2 &
   ```

2. Run [sick_scan_xd_simu.py](./python/sick_scan_xd_simu.py) and save messages in a json-file.

   Example for a multiScan testcase:
   ```
   python3 ./src/sick_scan_xd/test/docker/python/sick_scan_xd_simu.py --ros=humble --save_messages_jsonfile=received_messages.json --cfg=./src/sick_scan_xd/test/docker/data/multiscan_compact_test01_cfg.json
   ```
   Example for a picoScan testcase:
   ```
   python3 ./src/sick_scan_xd/test/docker/python/sick_scan_xd_simu.py --ros=humble --save_messages_jsonfile=received_messages.json --cfg=./src/sick_scan_xd/test/docker/data/picoscan_compact_test01_cfg.json
   ```
   Example for a MRS-1xxx testcase:
   ```
   python3 ./src/sick_scan_xd/test/docker/python/sick_scan_xd_simu.py --ros=humble --save_messages_jsonfile=received_messages.json --cfg=./src/sick_scan_xd/test/docker/data/mrs1xxx_test01_cfg.json --run_seconds=5
   ```

3. Make sure that the messages saved as a reference are correct, i.e. rviz displays the pointclouds and laserscans correctly and consistent with the real scene observed by the lidar. For lidars with IMU data support, use `rostopic echo <imu topic>` to verify plausible IMU data. Use parameter `--run_seconds=<sec>` to run the simulation as long as needed for the manual verification. For multiScan and picoScan, increase parameter `./src/sick_scan_xd/test/python/multiscan_pcap_player.py --repeat=<number of repetitions> ...` in the configuration file to run longer simulations.

4. After manual verification, rename the generated json-file `received_messages.json` and use it as reference messages in your test configuration, e.g. [multiscan_compact_test01_ref_messages.json](data/multiscan_compact_test01_ref_messages.json) for the multiScan testcase.

## Install docker on Windows

Download and install the Docker Desktop https://desktop.docker.com/win/main/amd64/Docker%20Desktop%20Installer.exe and run "Docker Desktop" as admin.

Note:
* The windows version of the docker container must match the windows version on the docker host.
* Hyper-V must be enabled, see https://learn.microsoft.com/en-us/virtualization/hyper-v-on-windows/quick-start/enable-hyper-v
* Docker must be set to use Windows containers, not the default Linux containers:
   * Open Settings in Docker Desktop and disable WSL ("Use the WSL 2 based engine": OFF)
   * Run `"%ProgramFiles%\Docker\Docker\DockerCli.exe" -SwitchDaemon .`
* If you encounter errors during windows or package installation, check or disable anti-virus software and try again.
* Docker commands `docker system prune -a` and `docker volume prune -f` remove all container and might help in case of problems.
* Building a Windows docker image incl. Visual Studio Compiler may take several hours. Take care of your newly created docker image, do not delete it if you do not have to!
* Use `docker image save -o images.tar image1 [image2 ...]` to save any images you want to keep to a local tar file.
* Use `use docker image load -i images.tar` to restore previously saved images.
* Docker uploads a complete copy of the working directory to the docker daemon when running `docker build`. Exclude large folders using a `.dockerignore` file. The `.dockerignore` file must be in the current working directory when running `docker build`. Copy `sick_scan_xd\.dockerignore` if you are executing `docker build` in another folder.

Dockerfiles to create a windows docker image are provided in folder sick_scan_xd/test/docker/dockerfiles:

|Dockerfile|System|
|----------|------|
| dockerfile_windows_x64_buildtools | Windows core (mcr.microsoft.com/windows) + build tools incl. Visual Studio compiler (vs_buildtools) |
| dockerfile_windows_x64_develop | windows_x64_buildtools + vcpkg + jsoncpp + cmake + python |
| dockerfile_windows_x64_sick_scan_xd | windows_x64_develop + sick_scan_xd |
| dockerfile_windows_dotnet48_buildtools | Windows core with .NET 4.8 (required by chocolatey and ROS2) + build tools incl. Visual Studio compiler (vs_buildtools) |
| dockerfile_windows_dotnet48_develop | windows_dotnet48_buildtools + chocolatey + cmake + python |
| dockerfile_windows_dotnet48_ros2_humble | windows_dotnet48_develop + ROS2 humble |
| dockerfile_windows_dotnet48_ros2_sick_scan_xd | windows_dotnet48_ros2_humble + sick_scan_xd |

## Build and run sick_scan_xd dockertests on Windows

Start docker desktop and load docker images windows_x64_develop.tar and windows_dotnet48_ros2_humble.tar:
```
docker image load -i windows_x64_develop.tar
docker image load -i windows_dotnet48_ros2_humble.tar
```
If you do not have these docker images, run `build_dockerimage_windows_x64_sick_scan_xd.cmd` in folder `sick_scan_xd/test/docker` to build them. Note that the Windows docker build process is very timeconsuming; using existing docker images is therefore recommended.

Script `run_all_dockertests_windows.cmd` in folder `sick_scan_xd/test/docker` builds the docker image for Windows und runs all dockertests:

```
REM Create a workspace folder (e.g. sick_scan_ws or any other name) and clone the sick_scan_xd repository:
mkdir sick_scan_ws\src
cd sick_scan_ws\src
git clone -b remove-retired-lidar-drivers https://github.com/stg710/sick_scan_xd.git
REM Build and run all sick_scan_xd docker images and tests:
cd sick_scan_xd\test\docker
run_all_dockertests_windows.cmd
```

After successful build and run, the message **SUCCESS: sick_scan_xd docker test passed** will be displayed. 
Otherwise an error message **ERROR: sick_scan_xd docker test FAILED** is printed.
