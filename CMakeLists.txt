####################################################
# CMakeLists.txt for project sick_scan_xd
####################################################
cmake_minimum_required(VERSION 3.13)

project(sick_scan_xd)

# Emulator build options
option(ENABLE_EMULATOR "Build emulator for offline and unittests (ON) or without emulator (OFF)" OFF)
if(CMAKE_ENABLE_EMULATOR EQUAL 1)
    set(ENABLE_EMULATOR ON CACHE BOOL "Build emulator for offline and unittests (ON) or without emulator (OFF)" FORCE) # OFF (release) or ON (development)
    message(STATUS "Option CMAKE_ENABLE_EMULATOR = ${CMAKE_ENABLE_EMULATOR}, building ${PROJECT_NAME} with emulator support, ENABLE_EMULATOR=${ENABLE_EMULATOR}")
else()
    set(ENABLE_EMULATOR OFF CACHE BOOL "Build emulator for offline and unittests (ON) or without emulator (OFF)" FORCE) # OFF (release) or ON (development)
    message(STATUS "Option CMAKE_ENABLE_EMULATOR = ${CMAKE_ENABLE_EMULATOR}, building ${PROJECT_NAME} without emulator support, ENABLE_EMULATOR=${ENABLE_EMULATOR}")
endif()

# SCANSEGMENT_XD/MULTISCAN136 build options
option(BUILD_WITH_SCANSEGMENT_XD_SUPPORT "Build ${PROJECT_NAME} with SCANSEGMENT_XD support (ON) or without SCANSEGMENT_XD support (OFF)" ON)
if(SCANSEGMENT_XD EQUAL 0)
    set(BUILD_WITH_SCANSEGMENT_XD_SUPPORT OFF CACHE BOOL "Build ${PROJECT_NAME} with SCANSEGMENT_XD support (ON) or without SCANSEGMENT_XD support (OFF)" FORCE)
else()
    set(BUILD_WITH_SCANSEGMENT_XD_SUPPORT ON CACHE BOOL "Build ${PROJECT_NAME} with SCANSEGMENT_XD support (ON) or without SCANSEGMENT_XD support (OFF)" FORCE)
endif()

# Linker option visibility
option(BUILD_LIB_HIDE_FUNCTIONS "Build ${PROJECT_NAME} library with function hiding except for SickScanApi-functions (ON) or without function hiding (OFF)" ON)
if(VISIBILITY EQUAL 0)
    set(BUILD_LIB_HIDE_FUNCTIONS ON CACHE BOOL "Build ${PROJECT_NAME} library with function hiding except for SickScanApi-functions (ON) or without function hiding (OFF)" FORCE)
else()
    set(BUILD_LIB_HIDE_FUNCTIONS OFF CACHE BOOL "Build ${PROJECT_NAME} library with function hiding except for SickScanApi-functions (ON) or without function hiding (OFF)" FORCE)
endif()

# Debug or Release build options
option(BUILD_DEBUG_TARGET "Build debug target (ON) or release (OFF)" ON) # OFF (release) or ON (development)

# set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall")
# set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wpedantic")
# if(NOT WIN32) # Note: compiler option -Wshadow generates lots of warnings in ros header files. Therefore it's deactivated by default, but can be useful for development and testing.
#     add_compile_options(-Wall -Wshadow -Wno-reorder -Wno-sign-compare -Wno-unused-local-typedefs -Wno-unused-parameter -Wno-unused-function -Wno-unused-result -Wno-unused-variable -Wno-unused-but-set-variable)
# endif()

if(NOT WIN32)
    if(O EQUAL 0)
        add_compile_options(-g -O0)
        message(STATUS "Building sick_scan_xd with -g -O0")
    elseif(O EQUAL 1)
        add_compile_options(-g -O1)
        message(STATUS "Building sick_scan_xd with -O1")
    elseif(O EQUAL 2)
        add_compile_options(-g -O2)
        message(STATUS "Building sick_scan_xd with -O2")
    else()
        add_compile_options(-O3)
        message(STATUS "Building sick_scan_xd with -O3")
    endif()
endif()
# Added CMP0022 and CMP0048 to avoid cmake warnings
if (POLICY CMP0022)
    cmake_policy(SET CMP0022 NEW)
endif ()
if (POLICY CMP0048)
    cmake_policy(SET CMP0048 NEW)
endif()

# Default to C++14
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 14)
endif()

if(${BUILD_DEBUG_TARGET} OR BUILD_DEBUG_TARGET EQUAL ON)
        set(CMAKE_BUILD_TYPE Debug) #uncomment to activate debug mode for lib_sick as well
        set(CMAKE_ENABLE_EXPORTS 1) #uncomment to activate debug mode for lib_sick as well
endif()

# Build sick_scan_xd library hiding all functions except for SickScanApi-functions, see https://gcc.gnu.org/wiki/Visibility for details
if(BUILD_LIB_HIDE_FUNCTIONS AND NOT WIN32)
    add_compile_options(-fvisibility=hidden)
    add_link_options(-fvisibility=hidden)
endif()

# Switch on, if you use c11-specific commands
if(NOT WIN32 AND NOT APPLE)
    set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-format-overflow -fno-var-tracking-assignments")
endif()

# Option SICK_TARGET_ENDIANNESS sets the endianness of the target platform
# for which sick_scan_xd is built (default: little-endian).
# The target endianness can be set to little-endian using the CMake option
# "-DSICK_TARGET_ENDIANNESS=1" or to big-endian using "-DSICK_TARGET_ENDIANNESS=2".
# Since LITTLE_ENDIAN and BIG_ENDIAN might already be defined differently
# on a system or in a third-party header file, SICK_TARGET_ENDIANNESS,
# SICK_LITTLE_ENDIAN, and SICK_BIG_ENDIAN are used to avoid conflicts.
if(DEFINED ENV{SICK_TARGET_ENDIANNESS})
    add_compile_options(-DSICK_TARGET_ENDIANNESS=$ENV{SICK_TARGET_ENDIANNESS})
elseif(DEFINED SICK_TARGET_ENDIANNESS)
    add_compile_options(-DSICK_TARGET_ENDIANNESS=${SICK_TARGET_ENDIANNESS})
endif()

# Optional calling convention of sick_scan_xd API (using default is recommended, but can be overwritten by cmake flag if required)
if(DEFINED SICK_SCAN_XD_API_CALLING_CONVENTION)
    add_compile_options(-DSICK_SCAN_XD_API_CALLING_CONVENTION=${SICK_SCAN_XD_API_CALLING_CONVENTION})
endif()

# ROS Version
message(STATUS "ROS_VERSION precheck: ENV{ROS_VERSION}=$ENV{ROS_VERSION} ENV{ROS_DISTRO}=$ENV{ROS_DISTRO} ROS_VERSION=${ROS_VERSION} CMAKE_PREFIX_PATH=${CMAKE_PREFIX_PATH}")
#
# Ensure, that for ROS2 the ROS_VERSION is set to 2.
#
set(ROS2_DISTROS humble jazzy lyrical)

# Check if CMAKE_PREFIX_PATH matches any known ROS2 path
if(NOT DEFINED ROS_VERSION AND DEFINED CMAKE_PREFIX_PATH)
    foreach(distro IN LISTS ROS2_DISTROS)
        if("${CMAKE_PREFIX_PATH}" STREQUAL "/opt/ros/${distro}")
            set(ROS_VERSION 2)  # ROS 2 detected via CMAKE_PREFIX_PATH
            break()
        endif()
    endforeach()
endif()

# A sourced environment takes precedence over other installed distributions.
if(NOT DEFINED ROS_VERSION AND DEFINED ENV{ROS_VERSION})
    set(ROS_VERSION $ENV{ROS_VERSION})
endif()
# If ROS_VERSION is not yet set, check for existing setup.sh files
if(NOT DEFINED ROS_VERSION)
    foreach(distro IN LISTS ROS2_DISTROS)
        if(EXISTS "/opt/ros/${distro}/setup.sh")
            set(ROS_VERSION 2)  # ROS 2 detected via existing setup.sh
            break()
        endif()
    endforeach()
endif()

if(NOT DEFINED ROS_VERSION)
    set(ROS_VERSION 0)
endif()
if(NOT "${ROS_VERSION}" MATCHES "^(0|2)$")
    message(FATAL_ERROR "Use ROS_VERSION=0 (native) or 2 (ROS 2).")
endif()
if(ROS_VERSION EQUAL 2 AND DEFINED ENV{ROS_DISTRO} AND NOT "$ENV{ROS_DISTRO}" IN_LIST ROS2_DISTROS)
    message(FATAL_ERROR "Unsupported ROS distribution: $ENV{ROS_DISTRO}. Expected ${ROS2_DISTROS}")
endif()
message(STATUS "ROS_VERSION=${ROS_VERSION}")
add_compile_options(-D__ROS_VERSION=${ROS_VERSION})
if(ROS_VERSION EQUAL 0)
    add_compile_options(-DROSSIMU)
endif()

if(WIN32 AND EXISTS "c:/vcpkg/installed/x64-windows")
    include_directories(c:/vcpkg/installed/x64-windows/include)
    link_directories(c:/vcpkg/installed/x64-windows/lib)
endif()

if(WIN32)
    add_compile_options(-D_WINSOCK_DEPRECATED_NO_WARNINGS -D_CRT_SECURE_NO_WARNINGS -D_WIN32_WINNT=0x0A00)
    link_libraries(ws2_32)    
endif()

if(RASPBERRY EQUAL 1)
    add_compile_options(-DRASPBERRY=1)
    message(STATUS "Building sick_scan_xd for target RASPBERRY")
else()
    add_compile_options(-DRASPBERRY=0)
endif()

# Get sick_scan_xd git version, see http://xit0.org/2013/04/cmake-use-git-branch-and-commit-details-in-project/
option(QUERY_GIT_INFO "Get sick_scan_xd git version" ON)
if(${QUERY_GIT_INFO} OR QUERY_GIT_INFO EQUAL ON)
    if (NOT DEFINED ENV{GITHASH})
        execute_process(
            COMMAND git rev-parse HEAD
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            OUTPUT_VARIABLE GITHASH
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
        )
    endif()
    if (NOT DEFINED ENV{GITINFO})
        execute_process(
            COMMAND git log -1 --pretty=format:%ad%x09%an%x09%s --date=iso
            COMMAND iconv -f utf8 -t ascii//TRANSLIT
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            OUTPUT_VARIABLE GITINFO
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
        )
    endif()
    # GITINFO ends up in a compile definition: drop characters that would break the compiler command line
    string(REGEX REPLACE "[;\"\\\\`$]" " " GITINFO "${GITINFO}")
    message(STATUS "GITHASH: ${GITHASH}")
    message(STATUS "GITINFO: ${GITINFO}")
    add_compile_options(-DGITHASH="\\"${GITHASH}\\"")
    add_compile_options(-DGITINFO="\\"${GITINFO}\\"")
endif()

# Extract sick_scan_xd version from package.xml and update sick_scan_xd_version.h if required
option(EXTRACT_PACKAGE_VERSION "Extract sick_scan_xd version from package.xml" ON)
if(${EXTRACT_PACKAGE_VERSION} OR EXTRACT_PACKAGE_VERSION EQUAL ON)
    if(WIN32)
        set(PYTHON_PKG_VERSION_TOOL_CMD python python/tools/package_version_tool.py)
    else()
        set(PYTHON_PKG_VERSION_TOOL_CMD python3 python/tools/package_version_tool.py)
    endif()
    execute_process(
        COMMAND ${PYTHON_PKG_VERSION_TOOL_CMD}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        ERROR_QUIET
    )
endif()

# Checks and prints a message, if a header file does not exist
function(check_header_exists headerfilepath headerfilename packagename)
    if(NOT EXISTS ${headerfilepath})
        message(STATUS "${packagename} check: file ${headerfilepath} not found.")
        message(STATUS "If you encounter problems with missing ${headerfilename}, please checkout the following repositories:")
        message(STATUS "git clone https://github.com/SICKAG/msgpack11.git")
        message(STATUS "git clone -b master https://github.com/SICKAG/sick_scan_xd.git")
        message(STATUS "See README.md for build instructions.")
    endif()
endfunction()

# By uncommenting the following lines you can list all variable names ...
# --- CUT ---
# get_cmake_property(_variableNames VARIABLES)
# list (SORT _variableNames)
# foreach (_variableName ${_variableNames})
#   message(STATUS "${_variableName}=${${_variableName}}")
# endforeach()
# --- CUT ---

# jsoncpp required for emulator and dockertests
if(${ENABLE_EMULATOR} OR ENABLE_EMULATOR EQUAL ON)
    # emulator requires jsoncpp for pcapng and other files
    find_package(jsoncpp REQUIRED) # install libjsoncpp by running "sudo apt-get install libjsoncpp-dev" (Linux) resp. "vcpkg install jsoncpp:x64-windows" (Windows) 
    set(LIB_JSONCPP jsoncpp_lib)
else()
    find_package(jsoncpp QUIET) # jsoncpp optional (only required for dockertests of C++ API)
    if (${jsoncpp_FOUND})
        set(LIB_JSONCPP jsoncpp_lib)
    endif()
endif()

if(ROS_VERSION EQUAL 2)
    #uncomment this lines and change path accordingly
    set(FastRTPS_INCLUDE_DIR /opt/ros/$ENV{ROS_DISTRO}/include)
    set(FastRTPS_LIBRARY_RELEASE /opt/ros/$ENV{ROS_DISTRO}/lib/libfastrtps.so)

    find_package(ament_cmake REQUIRED)
    find_package(rclcpp REQUIRED)
    find_package(rclcpp_lifecycle REQUIRED)
    add_definitions(-DSICK_LIFECYCLE_NODE_AVAILABLE=1)
    
    set(diagnostic_updater_pkg diagnostic_updater)
    find_package(diagnostic_updater QUIET)
    find_package(diagnostic_msgs QUIET)
    if (${diagnostic_updater_FOUND} AND ${diagnostic_msgs_FOUND})    
        add_compile_options(-DROS_DIAGNOSTICS_UPDATER_AVAILABLE)
    endif()

    find_package(geometry_msgs REQUIRED)
    find_package(nav_msgs REQUIRED)
    find_package(rclcpp REQUIRED)
    find_package(rosidl_default_generators REQUIRED)
    find_package(sensor_msgs REQUIRED)
    find_package(std_msgs REQUIRED)
    find_package(tf2 REQUIRED)
    find_package(tf2_ros REQUIRED)
    find_package(visualization_msgs REQUIRED)
    if(${ENABLE_EMULATOR} OR ENABLE_EMULATOR EQUAL ON)
        set(diagnostic_updater_pkg diagnostic_updater)
        add_compile_options(-DROS_DIAGNOSTICS_UPDATER_AVAILABLE)
        find_package(diagnostic_updater REQUIRED)
        find_package(diagnostic_msgs REQUIRED)
        set(ROSIDL_EMULATOR_FILES
            # emulator messages
            "test/emulator/msg/SickLocColaTelegramMsg.msg"
            "test/emulator/msg/SickLocDiagnosticMsg.msg"
            "test/emulator/msg/SickLocResultPortCrcMsg.msg"
            "test/emulator/msg/SickLocResultPortHeaderMsg.msg"
            "test/emulator/msg/SickLocResultPortPayloadMsg.msg"
            "test/emulator/msg/SickLocResultPortTelegramMsg.msg"
            "test/emulator/msg/SickLocResultPortTestcaseMsg.msg"
            # emulator services
            "test/emulator/srv/SickLocColaTelegramSrv.srv"
            "test/emulator/srv/SickLocRequestTimestampSrv.srv"
            "test/emulator/srv/SickLocSetResultModeSrv.srv"
            "test/emulator/srv/SickLocSetResultPoseIntervalSrv.srv"
            "test/emulator/srv/SickLocIsSystemReadySrv.srv"
            "test/emulator/srv/SickLocSetPoseSrv.srv"
            "test/emulator/srv/SickLocSetResultPortSrv.srv"
            "test/emulator/srv/SickLocStartLocalizingSrv.srv"
            "test/emulator/srv/SickLocStopSrv.srv"
            "test/emulator/srv/SickLocRequestResultDataSrv.srv"
            "test/emulator/srv/SickLocSetResultEndiannessSrv.srv"
            "test/emulator/srv/SickLocSetResultPoseEnabledSrv.srv"
            "test/emulator/srv/SickLocStateSrv.srv"
            "test/emulator/srv/SickLocTimeSyncSrv.srv"
            "test/emulator/srv/SickDevGetLidarConfigSrv.srv"
            "test/emulator/srv/SickDevGetLidarIdentSrv.srv"
            "test/emulator/srv/SickDevGetLidarStateSrv.srv"
            "test/emulator/srv/SickDevSetLidarConfigSrv.srv"
            "test/emulator/srv/SickGetSoftwareVersionSrv.srv"
            "test/emulator/srv/SickLocAutoStartActiveSrv.srv"
            "test/emulator/srv/SickLocAutoStartSavePoseIntervalSrv.srv"
            "test/emulator/srv/SickLocAutoStartSavePoseSrv.srv"
            "test/emulator/srv/SickLocForceUpdateSrv.srv"
            "test/emulator/srv/SickLocInitializePoseSrv.srv"
            "test/emulator/srv/SickLocInitialPoseSrv.srv"
            "test/emulator/srv/SickLocMapSrv.srv"
            "test/emulator/srv/SickLocMapStateSrv.srv"
            "test/emulator/srv/SickLocOdometryActiveSrv.srv"
            "test/emulator/srv/SickLocOdometryPortSrv.srv"
            "test/emulator/srv/SickLocOdometryRestrictYMotionSrv.srv"
            "test/emulator/srv/SickLocReflectorsForSupportActiveSrv.srv"
            "test/emulator/srv/SickLocResultEndiannessSrv.srv"
            "test/emulator/srv/SickLocResultModeSrv.srv"
            "test/emulator/srv/SickLocResultPortSrv.srv"
            "test/emulator/srv/SickLocResultPoseIntervalSrv.srv"
            "test/emulator/srv/SickLocResultStateSrv.srv"
            "test/emulator/srv/SickLocRingBufferRecordingActiveSrv.srv"
            "test/emulator/srv/SickLocSaveRingBufferRecordingSrv.srv"
            "test/emulator/srv/SickLocSetAutoStartActiveSrv.srv"
            "test/emulator/srv/SickLocSetAutoStartSavePoseIntervalSrv.srv"
            "test/emulator/srv/SickLocSetMapSrv.srv"
            "test/emulator/srv/SickLocSetOdometryActiveSrv.srv"
            "test/emulator/srv/SickLocSetOdometryPortSrv.srv"
            "test/emulator/srv/SickLocSetOdometryRestrictYMotionSrv.srv"
            "test/emulator/srv/SickLocSetReflectorsForSupportActiveSrv.srv"
            "test/emulator/srv/SickLocSetRingBufferRecordingActiveSrv.srv"
            "test/emulator/srv/SickLocStartDemoMappingSrv.srv"
            "test/emulator/srv/SickReportUserMessageSrv.srv"
            "test/emulator/srv/SickSavePermanentSrv.srv"
            "test/emulator/srv/SickDevSetIMUActiveSrv.srv"
            "test/emulator/srv/SickDevIMUActiveSrv.srv"
        )
    endif()
    rosidl_generate_interfaces(${PROJECT_NAME}
        # message files
        "msg/Encoder.msg"
        "msg/ImuExtended.msg"
        "msg/LFErecFieldMsg.msg"
        "msg/LFErecMsg.msg"
        "msg/LIDinputstateMsg.msg"
        "msg/LIDoutputstateMsg.msg"
        "msg/RadarObject.msg"
        "msg/RadarPreHeader.msg"
        "msg/RadarPreHeaderDeviceBlock.msg"
        "msg/RadarPreHeaderEncoderBlock.msg"
        "msg/RadarPreHeaderMeasurementParam1Block.msg"
        "msg/RadarPreHeaderStatusBlock.msg"
        "msg/RadarScan.msg"
        "msg/SickImu.msg"
        # service files
        "srv/ColaMsgSrv.srv"
        "srv/ECRChangeArrSrv.srv"
        "srv/FieldSetReadSrv.srv"
        "srv/FieldSetWriteSrv.srv"        
        "srv/GetContaminationDataSrv.srv"
        "srv/GetContaminationResultSrv.srv"
        "srv/LIDoutputstateSrv.srv"
        "srv/SCdevicestateSrv.srv"
        "srv/SCrebootSrv.srv"
        "srv/SCsoftresetSrv.srv"
        "srv/SickScanExitSrv.srv"
        ${ROSIDL_EMULATOR_FILES}
        DEPENDENCIES builtin_interfaces geometry_msgs nav_msgs sensor_msgs std_msgs
    )
endif()

# Support for SCANSEGMENT_XD/MULTISCAN136
if(${BUILD_WITH_SCANSEGMENT_XD_SUPPORT} OR BUILD_WITH_SCANSEGMENT_XD_SUPPORT EQUAL ON)
    message(STATUS "Building ${PROJECT_NAME} with SCANSEGMENT_XD support")
    add_compile_options(-DSCANSEGMENT_XD_SUPPORT=1)
    # msgpack11 sources and header required for SCANSEGMENT_XD support
    include_directories(include/sick_scansegment_xd/msgpack11)
    file(GLOB SCANSEGMENT_XD_SOURCES driver/src/sick_scansegment_xd/*.cpp driver/src/sick_scansegment_xd/msgpack11/*.cpp)
else()
    message(STATUS "Building ${PROJECT_NAME} without SCANSEGMENT_XD support")
endif()

include_directories(include include/sick_scan_xd_api include/tinyxml include/sick_scan tools/test_server/include roswrap/src/include/launchparser)
if(ROS_VERSION EQUAL 0)
    include_directories(roswrap/src/msg_header)
endif()

    include_directories(roswrap/src/include)
    if(WIN32)
        include_directories(roswrap/helper_win)
        file(GLOB SRC_WIN_FILES roswrap/helper_win/usleep/usleep.c)
    endif()
    if(ROS_VERSION EQUAL 0)
        include_directories(roswrap/src/include roswrap/src/rossimu/melodic/include roswrap/src/rossimu/kinetic/include roswrap/src/cfgsimu roswrap/src/toojpeg roswrap/src/tools)
        file(GLOB SRC_ROSSIMU_FILES 
            roswrap/src/cfgsimu/sick_scan/time_modi.cpp
            roswrap/src/rossimu/kinetic/src/rossimu.cpp
            roswrap/src/rossimu/kinetic/src/duration.cpp
            roswrap/src/rossimu/kinetic/src/rate.cpp
            roswrap/src/tools/sick_scan/pointcloud_utils.cpp
        )
    endif()

    set(SICK_SCAN_LIB_SRC
        driver/src/abstract_parser.cpp
        driver/src/binPrintf.cpp
        driver/src/binScanf.cpp
        driver/src/dataDumper.cpp
        driver/src/sick_cloud_transform.cpp
        driver/src/sick_generic_callback.cpp
        driver/src/sick_generic_field_mon.cpp
        driver/src/sick_generic_imu.cpp
        driver/src/sick_generic_laser.cpp
        driver/src/sick_generic_monitoring.cpp
        driver/src/sick_generic_parser.cpp
        driver/src/sick_generic_radar.cpp
        driver/src/sick_lmd_scandata_parser.cpp
        driver/src/sick_scan_common.cpp
        driver/src/sick_scan_common_nw.cpp
        driver/src/sick_scan_common_tcp.cpp
        driver/src/sick_scan_marker.cpp
        driver/src/sick_scan_messages.cpp
        driver/src/sick_scan_parse_util.cpp
        driver/src/sick_scan_services.cpp
        driver/src/sick_tf_publisher.cpp
        driver/src/sick_scan_xd_api/api_impl.cpp
        driver/src/softwarePLL.cpp
        driver/src/tcp/Mutex.cpp
        driver/src/tcp/SickThread.cpp
        driver/src/tcp/Time.cpp
        driver/src/tcp/colaa.cpp
        driver/src/tcp/colab.cpp
        driver/src/tcp/errorhandler.cpp
        driver/src/tcp/tcp.cpp
        driver/src/tcp/toolbox.cpp
        driver/src/tcp/wsa_init.cpp
        driver/src/tinyxml/tinystr.cpp
        driver/src/tinyxml/tinyxml.cpp
        driver/src/tinyxml/tinyxmlerror.cpp
        driver/src/tinyxml/tinyxmlparser.cpp
        roswrap/src/getopt/getopt.c
        roswrap/src/launchparser/launchparser.cpp
        roswrap/src/toojpeg/toojpeg.cpp
        ${SCANSEGMENT_XD_SOURCES}
        ${SRC_ROSSIMU_FILES}
        ${SRC_WIN_FILES}
    )
    add_library(${PROJECT_NAME}_lib STATIC ${SICK_SCAN_LIB_SRC})
    # target_compile_options(sick_scan_lib PUBLIC "-fPIC")
    add_library(${PROJECT_NAME}_shared_lib SHARED ${SICK_SCAN_LIB_SRC})
    add_executable(sick_generic_caller
        driver/src/sick_generic_caller.cpp
    )
    # Add lifecycle node files only for ROS2
    if(ROS_VERSION EQUAL 2)
        target_sources(sick_generic_caller PRIVATE
            driver/src/sick_scan_lifecycle_node.cpp
            driver/src/sick_scansegment_xd/scansegment_threads.cpp
            driver/src/sick_scansegment_xd/ros_msgpack_publisher.cpp
        )
    endif()
    if(ROS_VERSION EQUAL 0 AND NOT WIN32)
        target_link_libraries(sick_generic_caller PUBLIC ${PROJECT_NAME}_lib "pthread") # pthread required for std::thread
        target_link_options(sick_generic_caller PUBLIC "LINKER:--no-as-needed") # fixes exception "Enable multithreading to use std::thread: Operation not permitted" 
    else()       
          target_link_libraries(sick_generic_caller PUBLIC ${PROJECT_NAME}_lib)
    endif()


if(ROS_VERSION EQUAL 2)

      target_link_libraries(${PROJECT_NAME}_lib PUBLIC
      ${diagnostic_updater_TARGETS}
      ${diagnostic_msgs_TARGETS}
      ${geometry_msgs_TARGETS}
      ${nav_msgs_TARGETS}
      ${sensor_msgs_TARGETS}
      ${std_msgs_TARGETS}
      ${visualization_msgs_TARGETS}
      rclcpp::rclcpp
      rclcpp_lifecycle::rclcpp_lifecycle
      tf2_ros::tf2_ros
    )

   target_link_libraries(${PROJECT_NAME}_shared_lib PUBLIC
      ${diagnostic_updater_TARGETS}
      ${diagnostic_msgs_TARGETS}
      ${geometry_msgs_TARGETS}
      ${nav_msgs_TARGETS}
      ${sensor_msgs_TARGETS}
      ${std_msgs_TARGETS}
      ${visualization_msgs_TARGETS}
      rclcpp::rclcpp
      rclcpp_lifecycle::rclcpp_lifecycle
      tf2_ros::tf2_ros
    )

    target_link_libraries(sick_generic_caller PUBLIC
      ${PROJECT_NAME}_lib
      ${diagnostic_updater_TARGETS}
      ${diagnostic_msgs_TARGETS}
      ${geometry_msgs_TARGETS}
      ${nav_msgs_TARGETS}
      ${sensor_msgs_TARGETS}
      ${std_msgs_TARGETS}
      ${visualization_msgs_TARGETS}
      rclcpp::rclcpp
      rclcpp_lifecycle::rclcpp_lifecycle
      tf2_ros::tf2_ros
    )
        rosidl_get_typesupport_target(c_typesupport_target ${PROJECT_NAME} "rosidl_typesupport_c")
        rosidl_get_typesupport_target(cpp_typesupport_target ${PROJECT_NAME} "rosidl_typesupport_cpp")
        target_link_libraries(${PROJECT_NAME}_lib PUBLIC "${c_typesupport_target}")
        target_link_libraries(${PROJECT_NAME}_lib PUBLIC "${cpp_typesupport_target}")
        target_link_libraries(${PROJECT_NAME}_shared_lib PUBLIC "${c_typesupport_target}")
        target_link_libraries(${PROJECT_NAME}_shared_lib PUBLIC "${cpp_typesupport_target}")
        target_link_libraries(sick_generic_caller PUBLIC "${c_typesupport_target}")
        target_link_libraries(sick_generic_caller PUBLIC "${cpp_typesupport_target}")
endif()

if(MSVC)
  target_compile_options(sick_scan_xd_lib PRIVATE /bigobj)
endif()

# Build test and usage example for sick_scan_xd_api
# For ROS 2:
# - sick_scan_xd_api_test with is deactivated by default
#   to avoid pthread dependencies for bloom releases
# - sick_scan_xd_api_test for development and test only
# Native Windows and Linux (ROS_VERSION==0): 
# - build sick_scan_xd_api_test (development, test and usage example)
if(ROS_VERSION EQUAL 0) # build API test on native Windows or Linux
    set(BUILD_SICK_SCAN_XD_API_TEST 1)
elseif(${ENABLE_EMULATOR} OR ENABLE_EMULATOR EQUAL ON) # i.e. development
    set(BUILD_SICK_SCAN_XD_API_TEST 1)
else()
    set(BUILD_SICK_SCAN_XD_API_TEST 0)
endif()
if(ROS_VERSION EQUAL 0) # parser test with the SICK ScanSegmentAPI sample files, see test/data/sick_scansegmentapi
    add_executable(scansegment_sample_test test/src/sick_scansegment_xd/scansegment_sample_test.cpp)
    if(NOT WIN32)
        target_link_libraries(scansegment_sample_test PUBLIC ${PROJECT_NAME}_lib "pthread")
        target_link_options(scansegment_sample_test PUBLIC "LINKER:--no-as-needed")
    else()
        target_link_libraries(scansegment_sample_test PUBLIC ${PROJECT_NAME}_lib)
    endif()
endif()
if(BUILD_SICK_SCAN_XD_API_TEST EQUAL 1)
    add_executable(sick_scan_xd_api_test
        test/src/sick_scan_xd_api/sick_scan_xd_api_test.cpp
        test/src/sick_scan_xd_api/sick_scan_xd_api_wrapper.c
        test/src/sick_scan_xd_api/toojpeg/toojpeg.cpp)
    target_include_directories(sick_scan_xd_api_test PUBLIC test/src/sick_scan_xd_api/toojpeg)
    if(NOT WIN32)
        target_link_libraries(sick_scan_xd_api_test "dl") # link with dl for dynamic library loading
        if(ROS_VERSION EQUAL 0)
            target_link_libraries(sick_scan_xd_api_test "pthread") # pthread required for std::thread
            target_link_options(sick_scan_xd_api_test PUBLIC "LINKER:--no-as-needed") # fixes exception "Enable multithreading to use std::thread: Operation not permitted" 
        elseif(ROS_VERSION EQUAL 2)
            target_link_libraries(sick_scan_xd_api_test "pthread") # pthread required for std::thread
        endif()
    endif()    
    if(${ENABLE_EMULATOR} OR ENABLE_EMULATOR EQUAL ON OR CMAKE_ENABLE_DOCKERTESTS EQUAL 1) # i.e. development or dockertests
        if (${jsoncpp_FOUND})
        else()
            set(LIB_JSONCPP_INCLUDES 
                test/docker/jsoncpp/include 
                test/docker/jsoncpp/src/lib_json
            )
            set(LIB_JSONCPP_SRC 
                test/docker/jsoncpp/src/lib_json/json_reader.cpp
                test/docker/jsoncpp/src/lib_json/json_value.cpp
                test/docker/jsoncpp/src/lib_json/json_writer.cpp
            )
        endif()
        add_executable(sick_scan_xd_api_dockertest
            test/src/sick_scan_xd_api/sick_scan_xd_api_dockertest.cpp
            test/src/sick_scan_xd_api/sick_scan_xd_api_wrapper.c
            ${LIB_JSONCPP_SRC}
        )
        target_link_libraries(sick_scan_xd_api_dockertest ${LIB_JSONCPP})
        target_include_directories(sick_scan_xd_api_dockertest PUBLIC ${LIB_JSONCPP_INCLUDES})
        if(NOT WIN32)
            target_link_libraries(sick_scan_xd_api_dockertest "dl") # link with dl for dynamic library loading
            if(ROS_VERSION EQUAL 0)
                target_link_libraries(sick_scan_xd_api_dockertest "pthread") # pthread required for std::thread
                target_link_options(sick_scan_xd_api_dockertest PUBLIC "LINKER:--no-as-needed") # fixes exception "Enable multithreading to use std::thread: Operation not permitted" 
            elseif(ROS_VERSION EQUAL 2)
                target_link_libraries(sick_scan_xd_api_dockertest "pthread") # pthread required for std::thread
            endif()
        endif()
    endif()
endif()

# install sick_scan_xd_shared_lib incl. API headerfiles
if(ROS_VERSION EQUAL 0)
    include(GNUInstallDirs)
    set_target_properties(${PROJECT_NAME}_shared_lib PROPERTIES PUBLIC_HEADER "include/sick_scan_xd_api/sick_scan_api.h;python/api/sick_scan_api.py")
    install(TARGETS ${PROJECT_NAME}_shared_lib
        EXPORT sick_scan_xd_Export
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        PUBLIC_HEADER DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/sick_scan_xd"
        INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    # Export sick_scan_xd_shared_lib target to be used by other projects
    install(EXPORT sick_scan_xd_Export
        FILE sick_scan_xd-config.cmake
        NAMESPACE sick_scan_xd::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/sick_scan_xd
    )
endif()

if(ROS_VERSION EQUAL 2)

    if(BUILD_SICK_SCAN_XD_API_TEST EQUAL 1)
        install(TARGETS sick_scan_xd_api_test sick_scan_xd_api_dockertest DESTINATION lib/${PROJECT_NAME})
    endif()
    install(TARGETS sick_generic_caller DESTINATION lib/${PROJECT_NAME})
    install(TARGETS ${PROJECT_NAME}_lib ${PROJECT_NAME}_shared_lib DESTINATION lib)
    install(DIRECTORY launch urdf meshes DESTINATION share/${PROJECT_NAME})

    ament_package()        
endif()


#
# ros2 buildfarm test for colcon test 
#
if(ROS_VERSION EQUAL 2 AND BUILD_TESTING)
    find_package(ament_cmake_gtest REQUIRED)

    # Minimal test (always enabled)
    ament_add_gtest(sick_scan_minimal_gtest
        test/src/sick_scan_minimal_gtest.cpp
    )

    if(TARGET sick_scan_minimal_gtest)
        target_compile_features(sick_scan_minimal_gtest PUBLIC cxx_std_14)
    endif()

    # Start test (Linux only, required for buildfarm stability)
    if(NOT WIN32)
        ament_add_gtest(sick_scan_start_test
            test/src/sick_scan_start_test.cpp
        )

        if(TARGET sick_scan_start_test)
            target_compile_features(sick_scan_start_test PUBLIC cxx_std_14)
        endif()
    endif()

endif()

#
# build and install emulator
#
if((${ENABLE_EMULATOR} OR ENABLE_EMULATOR EQUAL ON) AND (NOT WIN32 OR ROS_VERSION EQUAL 2)) # sick_scan_emulator not supported on native Windows
    add_executable(sick_scan_emulator
        test/emulator/src/test_server.cpp
        test/emulator/src/test_server_thread.cpp
        test/emulator/src/client_socket.cpp
        test/emulator/src/cola_converter.cpp
        test/emulator/src/cola_encoder.cpp
        test/emulator/src/cola_parser.cpp
        test/emulator/src/cola_transmitter.cpp
        test/emulator/src/crc/crc16ccitt_false.cpp
        test/emulator/src/pcapng_json_parser.cpp
        test/emulator/src/random_generator.cpp
        test/emulator/src/result_port_parser.cpp
        test/emulator/src/ros_wrapper.cpp
        test/emulator/src/server_socket.cpp
        test/emulator/src/test_server.cpp
        test/emulator/src/test_server_thread.cpp
        test/emulator/src/testcase_generator.cpp
        test/emulator/src/utils.cpp
        ${SRC_ROSSIMU_FILES}
        ${SRC_WIN_FILES}
        )
    target_link_libraries(sick_scan_emulator
        ${PROJECT_NAME}_lib 
        ${LIB_JSONCPP})
    target_include_directories(sick_scan_emulator PUBLIC test test/emulator/include)
    if(NOT WIN32)
        target_link_libraries(sick_scan_emulator "pthread") # pthread required for std::thread
    endif()    
        install(TARGETS sick_scan_emulator
            RUNTIME DESTINATION lib/${PROJECT_NAME})
        install(DIRECTORY test/emulator/launch/
            DESTINATION share/${PROJECT_NAME})
        install(DIRECTORY test/emulator/yaml/
            DESTINATION share/${PROJECT_NAME})
        # install(DIRECTORY test/emulator/scandata/
        #     DESTINATION share/${PROJECT_NAME})
endif()

#
# build and install test_server
#
if(${ENABLE_EMULATOR} OR ENABLE_EMULATOR EQUAL ON)
    add_executable(test_server 
        test/emulator/src/server_socket.cpp
        tools/test_server/src/test_server.cpp
        tools/test_server/src/test_server_cola_msg.cpp
        tools/test_server/src/test_server_thread.cpp)        
	   target_link_libraries(test_server PUBLIC ${PROJECT_NAME}_lib ${LIB_JSONCPP})
    target_include_directories(test_server PUBLIC test test/emulator/include)
    if(NOT WIN32)
     target_link_libraries(test_server PUBLIC "pthread") # pthread required for std::thread
    endif()    
    if(ROS_VERSION EQUAL 2)    
        target_link_libraries(test_server PUBLIC rclcpp::rclcpp)
    endif()
    install(TARGETS 
        test_server
        DESTINATION lib/${PROJECT_NAME})
    install(DIRECTORY 
        tools/test_server/config
        DESTINATION share/${PROJECT_NAME})
endif()
