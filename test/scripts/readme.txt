Offline tests

From the repository root, build the native driver and run the replay suite.

    cmake -S . -B build -DROS_VERSION=0
    cmake --build build --parallel 4
    python3 test/python/native_regression.py build

The Python SOPAS server uses recorded data from test/docker/data.zip.
It exercises the host software. It cannot verify physical sensor behavior.

For ROS 2, install libjsoncpp-dev on Ubuntu and build in a sourced workspace.

    colcon build --packages-select sick_scan_xd --cmake-args -DROS_VERSION=2 -DCMAKE_ENABLE_EMULATOR=1
    source install/setup.bash

Run the emulator and the caller in separate sourced terminals from the workspace root.

    ros2 run sick_scan_xd sick_scan_emulator ./src/sick_scan_xd/test/emulator/launch/emulator_01_default.launch scanner_type:=sick_tim_7xx
    ros2 run sick_scan_xd sick_generic_caller ./src/sick_scan_xd/launch/sick_tim_7xx.launch hostname:=127.0.0.1 port:=2111

The C++ emulator requires matching capture files in test/emulator/scandata.
See the simulation section in README.md for data preparation.
