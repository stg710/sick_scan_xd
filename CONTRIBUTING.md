# Contributing to sick_scan_xd

Use a separate branch and describe any device, protocol, API or packaging change in the pull request. Read the [platform and migration notes](doc/migration.md) first.

## Adding a new device to the driver

This driver is designed to support several sensor families from SICK. This documentation describes how to add additional devices to the driver.

### Naming convention

For each device type a name pattern is assigned as follows:

```text
sick_<device family>_<identifier>
```

The name type is used in the code to decide which lidar-specific parameters are set.
The name type is passed as a parameter as follows:

```xml
<param name="scanner_type" type="string" value="sick_lms_5xx" />
```

### Launch files

A launch file is created for each device type, which usually has the same naming convention as the lidar type. To create a new device, it is recommended to copy, rename and edit an existing launch file.

### Code modification

1. The parser is constructed with the scanner name:

   ```cpp
   sick_scan_xd::SickGenericParser *parser = new sick_scan_xd::SickGenericParser(scannerName);
   ```

2. Add a string constant like `SICK_SCANNER_RMS_XXXX_NAME`.

3. Append this constant to `allowedScannerNames` in `sick_generic_parser.cpp`:

   ```cpp
   allowedScannerNames.push_back(SICK_SCANNER_RMS_XXXX_NAME);
   ```

4. Add a new parameter block in `sick_generic_parser.cpp`:

   ```cpp
   if (basicParams[i].getScannerName().compare(SICK_SCANNER_MRS_1XXX_NAME) == 0)
   {
     // ...
   }
   ```

5. Reuse an existing protocol handler whenever possible. Document the launch arguments and add a replay test or a recorded hardware check.

## Verification

Run the [native checks](doc/migration.md#verification) from a clean build directory. For ROS 2, build in a fresh colcon workspace with the matching distribution sourced.

```sh
colcon build --packages-select sick_scan_xd --cmake-args -DROS_VERSION=2
source install/setup.bash
colcon test --packages-select sick_scan_xd
colcon test-result --verbose
```

Check the scanner startup, point cloud coordinates, timestamps, services, disconnection and shutdown. Record the model and firmware revision. For offline checks see the [emulator instructions](test/scripts/readme.txt) and [Docker tests](test/docker/docker.md).

The pull request also checks formatting, spelling, links, workflows and static analysis. To run these checks locally:

```sh
npx markdownlint-cli2@0.25.0
pipx run codespell==2.4.1
python3 tools/check_links.py
git ls-files -z '*.yml' '*.yaml' | xargs -0 pipx run yamllint==1.38.0 --strict
```

After a change of the files in `urdf` or `meshes`, test the models in Gazebo Sim. This requires `xacro` and `gz-sim`, no display and no GPU:

```sh
python3 test/python/gazebo_test.py
```

For static analysis, configure a build folder with clang and run clang-tidy:

```sh
cmake -S . -B build-clang -DROS_VERSION=0 -DBUILD_DEBUG_TARGET=OFF \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
git ls-files -z 'driver/src/*.cpp' ':!driver/src/tinyxml' ':!*msgpack11*' ':!*lifecycle_node*' \
  | xargs -0 -P 4 -n 1 clang-tidy -p build-clang --quiet
```

cppcheck uses the same build folder:

```sh
cppcheck --project=build-clang/compile_commands.json --file-filter='*driver/src/*' -j 4 --quiet \
  --enable=warning,portability --max-configs=1 --inline-suppr --suppressions-list=.cppcheck-suppressions
```

If a check reports something that is correct, add an exception with its reason to the configuration file of the tool.

## Documentation

`README.md` is a short overview. The details are in the pages in `doc`, with one page for each product family in `doc/products`. The file `doc/manual.md` contains all pages for the full-text search and is created by a script. Do not edit it, change the pages and run

```sh
python3 tools/build_manual.py
```

## Releases

Maintain the [changelog](CHANGELOG.rst). Changes to exported symbols or ROS interfaces require migration notes and a compatibility review before tagging. See the [release process](doc/ros2_release_process.md) and [local Bloom pretest](doc/ros2_release_bloom_pretest_locally.md) for upstream packaging.

## Launch templates and profiling

Copy [the launch template](doc/sick_lidar.launch.py.in) to `launch/<scanner>.launch.py` alongside the matching `<scanner>.launch` XML. The wrapper resolves its configuration by filename.

For native profiling, build with debug symbols and use a local replay server to keep the workload reproducible. Install Valgrind, KCachegrind and Graphviz. Run the following from the source directory after starting the LMS1xx server on port 2112.

```sh
cmake -S . -B build-profile -DROS_VERSION=0 -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build-profile --parallel 4
valgrind --tool=callgrind build-profile/sick_generic_caller launch/sick_lms_1xx.launch hostname:=127.0.0.1
kcachegrind callgrind.out.*
```
