@echo off
setlocal
rem Run from a Visual Studio developer prompt with one ROS 2 environment activated.
if not "%ROS_VERSION%"=="2" (
  echo Activate a supported ROS 2 environment before running this script.
  exit /b 1
)
pushd "%~dp0..\..\..\.." || exit /b 1
colcon build --packages-select sick_scan_xd --cmake-args -DROS_VERSION=2 -DCMAKE_BUILD_TYPE=Release -DCMAKE_ENABLE_EMULATOR=1 --event-handlers console_direct+
set "status=%ERRORLEVEL%"
popd
exit /b %status%
