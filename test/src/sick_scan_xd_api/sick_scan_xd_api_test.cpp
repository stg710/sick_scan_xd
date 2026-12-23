/**
 * @file    sick_scan_xd_api_test.cpp
 * @brief   Minimal test app for the SICK sick_scan_xd shared library (API).
 *
 * @details
 *   This program loads the sick_scan_xd shared library at runtime, initializes a
 *   lidar, and demonstrates two usage modes:
 *     - Callback mode: registers callbacks for various message types
 *     - Polling mode:  actively waits for the next message type (WaitNext*)
 *
 *
 *   Keyboard controls (non-ROS loop):
 *     - 'q' or 'Q' : Exit immediately (useful to observe whether UDP continues
 *                    after driver termination)
 *     - 's' or 'S' : Send SOPAS command "sRN SCdevicestate"
 *     - 'r' or 'R' : (If enabled by surrounding logic) reinitialize the test app
 *
 * @dependencies
 *   - sick_scan_xd shared library at runtime
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <string>
#include <thread>
#include <chrono>
#include <vector>
#include <cstdint>
#include <cctype>
#include <algorithm> // std::clamp
#include <cmath>     // std::fabs
#ifdef _MSC_VER
#include <conio.h>
#else
// #include <ncurses.h>
#endif

#include "sick_scan_api.h"
#include "sick_scan_api_dump.h"

#include <stdio.h>
#include <algorithm>
#include <cassert>
#include <cstring>

const float IMAGE_SCALE = 250.0f;
const float IMAGE_OFFSET = 2.0f;
const int IMAGE_WIDTH = 1000;
const int IMAGE_HEIGHT = 1000;

#include "toojpeg.h"
static FILE* foutJpg = 0;

// jpeg callback, just writes one byte
void jpegOutputCallback(unsigned char oneByte)
{
  assert(foutJpg != 0);
  fwrite(&oneByte, 1, 1, foutJpg);
}

/**
 * @brief Clamps a value between a minimum and a maximum limit.
 *
 * Returns the input value if it is within the [min_val, max_val] range.
 * Otherwise, returns the nearest boundary value.
 *
 * @tparam T  Type of the input value (must support comparison operators).
 * @param val       The value to be clamped.
 * @param min_val   The minimum permissible value.
 * @param max_val   The maximum permissible value.
 * @return          The clamped value within [min_val, max_val].
 *
 * @note If min_val > max_val, behavior is undefined.
 */
template <typename T>
T clamp(T val, T min_val, T max_val) {
  return std::max(min_val, std::min(val, max_val));
}

/**
 * @brief Converts an intensity value into a pseudo-color RGB value using a jet colormap approximation.
 *
 * This function maps a given intensity value (typically in the range [0, 65535]) to an RGB color using
 * a color ramp similar to the MATLAB/Jet colormap. The output color starts from blue for low intensities
 * and transitions through green to red for high intensities.
 *
 * @param[in] intensity  The intensity value to be mapped to a color (expected range: 0.0 to 65535.0).
 * @param[out] r         Reference to the red channel (0-255) to be set by the function.
 * @param[out] g         Reference to the green channel (0-255) to be set by the function.
 * @param[out] b         Reference to the blue channel (0-255) to be set by the function.
 *
 * @note This function clamps the normalized intensity to [0.0, 1.0] before processing.
 *       The resulting color is a visualization aid, not physically meaningful.
 */
static void intensity_to_rgb(float intensity, uint8_t& r, uint8_t& g, uint8_t& b)
{
  // Normalize intensity 0..65535 -> 0..1
  float t = clamp(intensity / 65535.0f, 0.0f, 1.0f);

  // Triangular ramps centered at 0.75 (red), 0.50 (green), 0.25 (blue)
  const float v = 4.0f * t;
  float r_f = clamp(1.5f - std::fabs(v - 3.0f), 0.0f, 1.0f);
  float g_f = clamp(1.5f - std::fabs(v - 2.0f), 0.0f, 1.0f);
  float b_f = clamp(1.5f - std::fabs(v - 1.0f), 0.0f, 1.0f);

  r = static_cast<uint8_t>(255.0f * r_f);
  g = static_cast<uint8_t>(255.0f * g_f);
  b = static_cast<uint8_t>(255.0f * b_f);
}


// Simple plot function for pointcloud data, just demonstrates how to use a SickScanPointCloudMsg
static void plotPointcloudToJpeg(const std::string& jpegfilepath, const SickScanPointCloudMsg& msg)
{
  constexpr int img_width = IMAGE_WIDTH, img_height = IMAGE_HEIGHT;
  // Get offsets for x, y, z, intensity values
  SickScanPointFieldMsg* msg_fields_buffer = (SickScanPointFieldMsg*)msg.fields.buffer;
  int field_offset_x = -1, field_offset_y = -1, field_offset_z = -1, field_offset_intensity = -1;
  for (int n = 0; n < msg.fields.size; n++)
  {
    if (strcmp(msg_fields_buffer[n].name, "x") == 0 && msg_fields_buffer[n].datatype == SICK_SCAN_POINTFIELD_DATATYPE_FLOAT32)
      field_offset_x = msg_fields_buffer[n].offset;
    else if (strcmp(msg_fields_buffer[n].name, "y") == 0 && msg_fields_buffer[n].datatype == SICK_SCAN_POINTFIELD_DATATYPE_FLOAT32)
      field_offset_y = msg_fields_buffer[n].offset;
    else if (strcmp(msg_fields_buffer[n].name, "z") == 0 && msg_fields_buffer[n].datatype == SICK_SCAN_POINTFIELD_DATATYPE_FLOAT32)
      field_offset_z = msg_fields_buffer[n].offset;
    else if ((strcmp(msg_fields_buffer[n].name, "intensity") == 0 ||
      strcmp(msg_fields_buffer[n].name, "i") == 0) &&
      msg_fields_buffer[n].datatype == SICK_SCAN_POINTFIELD_DATATYPE_FLOAT32)
    {
      field_offset_intensity = msg_fields_buffer[n].offset;
    }
  }
  assert(field_offset_x >= 0 && field_offset_y >= 0 && field_offset_z >= 0);
  // Create an image with 250 pixel/meter, max. +/-2 meter

  uint8_t* img_pixel = (uint8_t*)calloc(3 * img_width * img_height, sizeof(uint8_t)); // allocate 3 byte RGB array
  // Plot all points in pointcloud
  for (uint32_t row_idx = 0; row_idx < msg.height; ++row_idx)
  {
    const uint8_t* row_ptr = msg.data.buffer + row_idx * msg.row_step;
    for (uint32_t col_idx = 0; col_idx < msg.width; ++col_idx)
    {
      const uint8_t* point_ptr = row_ptr + col_idx * msg.point_step;

      const float point_x = *reinterpret_cast<const float*>(point_ptr + field_offset_x);
      const float point_y = *reinterpret_cast<const float*>(point_ptr + field_offset_y);
      // const float point_z = *reinterpret_cast<const float*>(point_ptr + field_offset_z); // unused

      float point_intensity = 0.0f;
      if (field_offset_intensity >= 0)
      {
        point_intensity = *reinterpret_cast<const float*>(point_ptr + field_offset_intensity);
      }

      const int img_x = static_cast<int>(IMAGE_SCALE * (-point_y + 2.0f));
      const int img_y = static_cast<int>(IMAGE_SCALE * (-point_x + 2.0f));

      if (img_x >= 0 && img_x < img_width && img_y >= 0 && img_y < img_height)
      {
        uint8_t r, g, b;
        intensity_to_rgb(point_intensity, r, g, b);

        const int img_index = 3 * (img_y * img_width + img_x);
        img_pixel[img_index + 0] = r;
        img_pixel[img_index + 1] = g;
        img_pixel[img_index + 2] = b;
      }
    }
  }
  // Write image to jpeg-file
  std::string jpeg_filename = jpegfilepath;
#ifdef _MSC_VER
  std::replace(jpeg_filename.begin(), jpeg_filename.end(), '/', '\\');
#else
  std::replace(jpeg_filename.begin(), jpeg_filename.end(), '\\', '/');
#endif
  std::string jpeg_filename_tmp = jpeg_filename + "_tmp";
  foutJpg = fopen(jpeg_filename_tmp.c_str(), "wb");
  if (foutJpg)
  {
    TooJpeg::writeJpeg(jpegOutputCallback, img_pixel, img_width, img_height, true, 99);
    fclose(foutJpg);
#ifdef _MSC_VER
    _unlink(jpegfilepath.c_str());
    rename(jpeg_filename_tmp.c_str(), jpegfilepath.c_str());
#else
    rename(jpeg_filename_tmp.c_str(), jpegfilepath.c_str());
#endif
  }
  free(img_pixel);
}

// Exit with error message
static void exitOnError(const char* msg, int32_t error_code)
{
  printf("## ERROR sick_scan_xd_api_test: %s, error code %d\n", msg, error_code);
  exit(EXIT_FAILURE);
}

// Example callback for cartesian pointcloud messages
static void apiTestCartesianPointCloudMsgCallback(SickScanApiHandle apiHandle, const SickScanPointCloudMsg* msg)
{
  printf("[Info]: apiTestCartesianPointCloudMsgCallback(apiHandle:%p): %dx%d pointcloud callback...\n", apiHandle, msg->width, msg->height);
  plotPointcloudToJpeg("/tmp/sick_scan_api_demo.jpg", *msg);
}

// Example callback for polar pointcloud messages
static void apiTestPolarPointCloudMsgCallback(SickScanApiHandle apiHandle, const SickScanPointCloudMsg* msg)
{
  printf("[Info]: apiTestPolarPointCloudMsgCallback(apiHandle:%p): %dx%d pointcloud callback...\n", apiHandle, msg->width, msg->height);
}

// Example callback for imu messages
static void apiTestImuMsgCallback(SickScanApiHandle apiHandle, const SickScanImuMsg* msg)
{
  printf("[Info]: apiTestImuMsgCallback(apiHandle:%p): Imu message, orientation=(%.6f,%.6f,%.6f,%.6f), angular_velocity=(%.6f,%.6f,%.6f), linear_acceleration=(%.6f,%.6f,%.6f)\n",
    apiHandle, msg->orientation.x, msg->orientation.y, msg->orientation.z, msg->orientation.w,
    msg->angular_velocity.x, msg->angular_velocity.y, msg->angular_velocity.z,
    msg->linear_acceleration.x, msg->linear_acceleration.y, msg->linear_acceleration.z);
}

// Example callback for lferec messages
static void apiTestLFErecMsgCallback(SickScanApiHandle apiHandle, const SickScanLFErecMsg* msg)
{
  printf("[Info]: apiTestLFErecMsgCallback(apiHandle:%p): LFErec message, %d fields\n", apiHandle, (int)msg->fields_number);
}

// Example callback for LIDoutputstate messages
static void apiTestLIDoutputstateMsgCallback(SickScanApiHandle apiHandle, const SickScanLIDoutputstateMsg* msg)
{
  printf("[Info]: apiTestLIDoutputstateMsgCallback(apiHandle:%p): LIDoutputstate message, state=(%d,%d,%d,%d,%d,%d,%d,%d), count=(%d,%d,%d,%d,%d,%d,%d,%d)\n", apiHandle,
    (int)msg->output_state[0], (int)msg->output_state[1], (int)msg->output_state[2], (int)msg->output_state[3], (int)msg->output_state[4], (int)msg->output_state[5], (int)msg->output_state[6], (int)msg->output_state[7],
    (int)msg->output_count[0], (int)msg->output_count[1], (int)msg->output_count[2], (int)msg->output_count[3], (int)msg->output_count[4], (int)msg->output_count[5], (int)msg->output_count[6], (int)msg->output_count[7]);
}

// Example callback for RadarScan messages
static void apiTestRadarScanMsgCallback(SickScanApiHandle apiHandle, const SickScanRadarScan* msg)
{
  printf("[Info]: apiTestRadarScanMsgCallback(apiHandle:%p): RadarScan message, %d targets, %d objects\n", apiHandle, (int)(msg->targets.width * msg->targets.height), (int)msg->objects.size);
}

// Example callback for VisualizationMarker messages
static void apiTestVisualizationMarkerMsgCallback(SickScanApiHandle apiHandle, const SickScanVisualizationMarkerMsg* msg)
{
  printf("[Info]: apiTestVisualizationMarkerMsgCallback(apiHandle:%p): VisualizationMarker message, %d objects\n", apiHandle, (int)msg->markers.size);
}

// Example callback for diagnostic messages
static void apiTestDiagnosticMsgCallback(SickScanApiHandle apiHandle, const SickScanDiagnosticMsg* msg)
{
  if (msg->status_code == 1) // status_code defined in SICK_DIAGNOSTIC_STATUS: WARN=1
    printf("[WARN]: apiTestDiagnosticMsgCallback(apiHandle:%p): status_code = %d (WARNING), status_message = \"%s\"\n", apiHandle, msg->status_code, msg->status_message);
  else if (msg->status_code == 2) // status_code defined in SICK_DIAGNOSTIC_STATUS: ERROR=2
    printf("[ERROR]: apiTestDiagnosticMsgCallback(apiHandle:%p): status_code = %d (ERROR), status_message = \"%s\"\n", apiHandle, msg->status_code, msg->status_message);
  else
    printf("[Info]: apiTestDiagnosticMsgCallback(apiHandle:%p): status_code = %d, status_message = \"%s\"\n", apiHandle, msg->status_code, msg->status_message);
  int32_t status_code = -1;
  char message_buffer[1024] = "";
  if (SickScanApiGetStatus(apiHandle, &status_code, message_buffer, (int32_t)sizeof(message_buffer)) == SICK_SCAN_API_SUCCESS)
  {
    printf("[Info]: SickScanApiGetStatus(apiHandle:%p): status_code = %d, message = \"%s\"\n", apiHandle, status_code, message_buffer);
  }
  else
  {
    printf("[ERROR]: SickScanApiGetStatus(apiHandle:%p) failed\n", apiHandle);
  }
}

// Example callback for diagnostic messages
static void apiTestLogMsgCallback(SickScanApiHandle apiHandle, const SickScanLogMsg* msg)
{
  if (msg->log_level == 2) // log_level defined in ros::console::levels: Warn=2
    printf("[WARN]: apiTestLogMsgCallback(apiHandle:%p): log_level = %d (WARNING), log_message = %s\n", apiHandle, msg->log_level, msg->log_message);
  else if (msg->log_level >= 3) // log_level defined in ros::console::levels: Error=3, Fatal=4
    printf("[ERROR]: apiTestLogMsgCallback(apiHandle:%p): log_level = %d (ERROR), log_message = %s\n", apiHandle, msg->log_level, msg->log_message);
  else if (false) // debugging
    printf("[Info]: apiTestLogMsgCallback(apiHandle:%p): log_level = %d, log_message = %s\n", apiHandle, msg->log_level, msg->log_message);
}

// Receive lidar message by SickScanApiWaitNext-functions ("message polling")
static void runSickScanApiTestWaitNext(SickScanApiHandle* apiHandle, bool* run_flag)
{
  double wait_next_message_timeout = 0.1; // wait max. 0.1 seconds for the next message (otherwise SickScanApiWaitNext-function return with timeout)
  SickScanPointCloudMsg pointcloud_msg;
  SickScanImuMsg imu_msg;
  SickScanLFErecMsg lferec_msg;
  SickScanLIDoutputstateMsg lidoutputstate_msg;
  SickScanRadarScan radarscan_msg;
  SickScanVisualizationMarkerMsg visualizationmarker_msg;
  while (run_flag && *run_flag)
  {
    // Get/poll the next cartesian PointCloud message
    int32_t ret = SickScanApiWaitNextCartesianPointCloudMsg(*apiHandle, &pointcloud_msg, wait_next_message_timeout);
    if (ret == SICK_SCAN_API_SUCCESS)
      apiTestCartesianPointCloudMsgCallback(*apiHandle, &pointcloud_msg);
    else if (ret != SICK_SCAN_API_SUCCESS && ret != SICK_SCAN_API_TIMEOUT)
      printf("## ERROR sick_scan_xd_api_test: SickScanApiWaitNextCartesianPointCloudMsg failed\n");
    SickScanApiFreePointCloudMsg(*apiHandle, &pointcloud_msg);

    // Get/poll the next polar PointCloud message
    ret = SickScanApiWaitNextPolarPointCloudMsg(*apiHandle, &pointcloud_msg, wait_next_message_timeout);
    if (ret == SICK_SCAN_API_SUCCESS)
      apiTestPolarPointCloudMsgCallback(*apiHandle, &pointcloud_msg);
    else if (ret != SICK_SCAN_API_SUCCESS && ret != SICK_SCAN_API_TIMEOUT)
      printf("## ERROR sick_scan_xd_api_test: SickScanApiWaitNextPolarPointCloudMsg failed\n");
    SickScanApiFreePointCloudMsg(*apiHandle, &pointcloud_msg);

    // Get/poll the next Imu message
    ret = SickScanApiWaitNextImuMsg(*apiHandle, &imu_msg, wait_next_message_timeout);
    if (ret == SICK_SCAN_API_SUCCESS)
      apiTestImuMsgCallback(*apiHandle, &imu_msg);
    else if (ret != SICK_SCAN_API_SUCCESS && ret != SICK_SCAN_API_TIMEOUT)
      printf("## ERROR sick_scan_xd_api_test: SickScanApiWaitNextImuMsg failed\n");
    SickScanApiFreeImuMsg(*apiHandle, &imu_msg);

    // Get/poll the next LFErec message
    ret = SickScanApiWaitNextLFErecMsg(*apiHandle, &lferec_msg, wait_next_message_timeout);
    if (ret == SICK_SCAN_API_SUCCESS)
      apiTestLFErecMsgCallback(*apiHandle, &lferec_msg);
    else if (ret != SICK_SCAN_API_SUCCESS && ret != SICK_SCAN_API_TIMEOUT)
      printf("## ERROR sick_scan_xd_api_test: SickScanApiWaitNextLFErecMsg failed\n");
    SickScanApiFreeLFErecMsg(*apiHandle, &lferec_msg);

    // Get/poll the next LIDoutputstate message
    ret = SickScanApiWaitNextLIDoutputstateMsg(*apiHandle, &lidoutputstate_msg, wait_next_message_timeout);
    if (ret == SICK_SCAN_API_SUCCESS)
      apiTestLIDoutputstateMsgCallback(*apiHandle, &lidoutputstate_msg);
    else if (ret != SICK_SCAN_API_SUCCESS && ret != SICK_SCAN_API_TIMEOUT)
      printf("## ERROR sick_scan_xd_api_test: SickScanApiWaitNextLIDoutputstateMsg failed\n");
    SickScanApiFreeLIDoutputstateMsg(*apiHandle, &lidoutputstate_msg);

    // Get/poll the next RadarScan message
    ret = SickScanApiWaitNextRadarScanMsg(*apiHandle, &radarscan_msg, wait_next_message_timeout);
    if (ret == SICK_SCAN_API_SUCCESS)
      apiTestRadarScanMsgCallback(*apiHandle, &radarscan_msg);
    else if (ret != SICK_SCAN_API_SUCCESS && ret != SICK_SCAN_API_TIMEOUT)
      printf("## ERROR sick_scan_xd_api_test: SickScanApiWaitNextRadarScanMsg failed\n");
    SickScanApiFreeRadarScanMsg(*apiHandle, &radarscan_msg);

    // Get/poll the next VisualizationMarker message
    ret = SickScanApiWaitNextVisualizationMarkerMsg(*apiHandle, &visualizationmarker_msg, wait_next_message_timeout);
    if (ret == SICK_SCAN_API_SUCCESS)
      apiTestVisualizationMarkerMsgCallback(*apiHandle, &visualizationmarker_msg);
    else if (ret != SICK_SCAN_API_SUCCESS && ret != SICK_SCAN_API_TIMEOUT)
      printf("## ERROR sick_scan_xd_api_test: SickScanApiWaitNextVisualizationMarkerMsg failed\n");
    SickScanApiFreeVisualizationMarkerMsg(*apiHandle, &visualizationmarker_msg);

  }
}

// sick_scan_api_test main: Initialize, receive and process lidar messages via sick_scan_xd API.
int sick_scan_api_test_main(int argc, char** argv, const std::string& sick_scan_args, bool polling)
{
  int32_t ret = SICK_SCAN_API_SUCCESS;
  SickScanApiHandle apiHandle = 0;

  if ((apiHandle = SickScanApiCreate(argc, argv)) == 0)
    exitOnError("SickScanApiCreate failed", -1);

  // Initialize a lidar and starts message receiving and processing
  if ((ret = SickScanApiInitByCli(apiHandle, argc, argv)) != SICK_SCAN_API_SUCCESS)
    exitOnError("SickScanApiInitByCli failed", ret);

  bool run_polling = polling;
  std::thread* run_polling_thread = 0;
  if (polling) // Receive lidar message by SickScanApiWaitNext-functions running in a background thread ("message polling")
  {
    run_polling_thread = new std::thread(runSickScanApiTestWaitNext, &apiHandle, &run_polling);
  }
  else
  {
    // Register a callback for PointCloud messages
    if ((ret = SickScanApiRegisterCartesianPointCloudMsg(apiHandle, apiTestCartesianPointCloudMsgCallback)) != SICK_SCAN_API_SUCCESS)
      exitOnError("SickScanApiRegisterCartesianPointCloudMsg failed", ret);
    if ((ret = SickScanApiRegisterPolarPointCloudMsg(apiHandle, apiTestPolarPointCloudMsgCallback)) != SICK_SCAN_API_SUCCESS)
      exitOnError("SickScanApiRegisterPolarPointCloudMsg failed", ret);

    // Register a callback for Imu messages
    if ((ret = SickScanApiRegisterImuMsg(apiHandle, apiTestImuMsgCallback)) != SICK_SCAN_API_SUCCESS)
      exitOnError("SickScanApiRegisterImuMsg failed", ret);

    // Register a callback for LFErec messages
    if ((ret = SickScanApiRegisterLFErecMsg(apiHandle, apiTestLFErecMsgCallback)) != SICK_SCAN_API_SUCCESS)
      exitOnError("SickScanApiRegisterLFErecMsg failed", ret);

    // Register a callback for LIDoutputstate messages
    if ((ret = SickScanApiRegisterLIDoutputstateMsg(apiHandle, apiTestLIDoutputstateMsgCallback)) != SICK_SCAN_API_SUCCESS)
      exitOnError("SickScanApiRegisterLIDoutputstateMsg failed", ret);

    // Register a callback for RadarScan messages
    if ((ret = SickScanApiRegisterRadarScanMsg(apiHandle, apiTestRadarScanMsgCallback)) != SICK_SCAN_API_SUCCESS)
      exitOnError("SickScanApiRegisterRadarScanMsg failed", ret);

    // Register a callback for VisualizationMarker messages
    if ((ret = SickScanApiRegisterVisualizationMarkerMsg(apiHandle, apiTestVisualizationMarkerMsgCallback)) != SICK_SCAN_API_SUCCESS)
      exitOnError("SickScanApiRegisterVisualizationMarkerMsg failed", ret);


    // Register a callback for diagnostic messages (notification in case of changed status, e.g. after errors)
    if ((ret = SickScanApiRegisterDiagnosticMsg(apiHandle, apiTestDiagnosticMsgCallback)) != SICK_SCAN_API_SUCCESS)
      exitOnError("SickScanApiRegisterDiagnosticMsg failed", ret);

    // Register a callback for log messages (all informational and error messages)
    if ((ret = SickScanApiRegisterLogMsg(apiHandle, apiTestLogMsgCallback)) != SICK_SCAN_API_SUCCESS)
      exitOnError("SickScanApiRegisterLogMsg failed", ret);

  }

  // Run main loop
  int user_key = 0;
  char sopas_response_buffer[1024] = { 0 };
  while (true)
  {
#if __ROS_VERSION == 0 && defined _MSC_VER
    while (_kbhit() == 0)
    {
      std::this_thread::sleep_for(std::chrono::seconds(1));
      printf("sick_scan_xd_api_test running. Press ENTER to exit or r for re-initialization\n");
    }
    user_key = _getch();
#else
    user_key = getchar();
    getchar();
#endif
    printf("sick_scan_xd_api_test: user_key = '%c' (%d)\n", (char)user_key, user_key);
    const char* sopas_request = 0;
    switch (tolower(user_key))
    {
    case 'q':
      // Quit immediately to test whether UDP transfer continues after driver termination
      printf("Exiting immediately to test whether UDP transfer continues after driver termination.\n");
      exit(0);
      break;

    case 's':
      // Send SOPAS command "sRN SCdevicestate"
      // Expected SOPAS response: "sRA SCdevicestate \x01"
      sopas_request = "sRN SCdevicestate";
      break;

    default:
      // Optional: handle other keys here
      break;
    }
    // else if (user_key == 'c' || user_key == 'C') // Send sopas command "sRN ContaminationResult" supported by MRS-1000, LMS-1000, multiScan, sopas response: "sRA ContaminationResult \x00\x00"
    //   sopas_request = "sRN ContaminationResult";
    if (sopas_request) // Send sopas command and continue
    {
      if (SickScanApiSendSOPAS(apiHandle, sopas_request, &sopas_response_buffer[0], (int32_t)sizeof(sopas_response_buffer)) != SICK_SCAN_API_SUCCESS)
        printf("## WARNING sick_scan_xd_api_test: SickScanApiSendSOPAS(\"%s\") failed\n", sopas_request);
      else
        printf("sick_scan_xd_api_test: SickScanApiSendSOPAS(\"%s\") succeeded: response = \"%s\"\n\n", sopas_request, sopas_response_buffer);
    }
    else
    {
      break;
    }
  }

  // Cleanup and exit
  printf("sick_scan_xd_api_test finishing...\n");
  if (polling)
  {
    run_polling = false;
    if ((ret = SickScanApiClose(apiHandle)) != SICK_SCAN_API_SUCCESS)
      exitOnError("SickScanApiClose failed", ret);
    if (run_polling_thread->joinable())
      run_polling_thread->join();
    delete run_polling_thread;
    run_polling_thread = 0;
  }
  else
  {
    SickScanApiDeregisterCartesianPointCloudMsg(apiHandle, apiTestCartesianPointCloudMsgCallback);
    SickScanApiDeregisterPolarPointCloudMsg(apiHandle, apiTestPolarPointCloudMsgCallback);
    SickScanApiDeregisterImuMsg(apiHandle, apiTestImuMsgCallback);
    SickScanApiDeregisterLFErecMsg(apiHandle, apiTestLFErecMsgCallback);
    SickScanApiDeregisterLIDoutputstateMsg(apiHandle, apiTestLIDoutputstateMsgCallback);
    SickScanApiDeregisterRadarScanMsg(apiHandle, apiTestRadarScanMsgCallback);
    SickScanApiDeregisterVisualizationMarkerMsg(apiHandle, apiTestVisualizationMarkerMsgCallback);
    if ((ret = SickScanApiClose(apiHandle)) != SICK_SCAN_API_SUCCESS)
      exitOnError("SickScanApiClose failed", ret);
  }
  if ((ret = SickScanApiRelease(apiHandle)) != SICK_SCAN_API_SUCCESS)
    exitOnError("SickScanApiRelease failed", ret);
  if (!polling)
  {
    SickScanApiDeregisterDiagnosticMsg(apiHandle, apiTestDiagnosticMsgCallback);
    SickScanApiDeregisterLogMsg(apiHandle, apiTestLogMsgCallback);
  }

  return user_key;
}

// sick_scan_api_test main: Initialize, receive and process lidar messages via sick_scan_xd API.
int main(int argc, char** argv)
{
  int32_t ret = SICK_SCAN_API_SUCCESS;
  std::string sick_scan_args;
  bool polling = false;

  printf("\nsick_scan_xd_api_test started\n");

#ifdef _MSC_VER
  std::string sick_scan_api_lib = "sick_scan_xd_shared_lib.dll";
  std::vector<std::string> search_library_path = { "", "build/Debug/", "build_win64/Debug/", "src/build/Debug/", "src/build_win64/Debug/", "src/sick_scan_xd/build/Debug/", "src/sick_scan_xd/build_win64/Debug/", "./", "../" };
#else
  std::string sick_scan_api_lib = "libsick_scan_xd_shared_lib.so";
  std::vector<std::string> search_library_path = { "", "build/", "build_linux/", "src/build/", "src/build_linux/", "src/sick_scan_xd/build/", "src/sick_scan_xd/build_linux/", "./", "../" };
#endif
  ret = SICK_SCAN_API_NOT_LOADED;
  for (int search_library_cnt = 0; search_library_cnt < search_library_path.size(); search_library_cnt++)
  {
    std::string libfilepath = search_library_path[search_library_cnt] + sick_scan_api_lib;
    if ((ret = SickScanApiLoadLibrary(libfilepath.c_str())) == SICK_SCAN_API_SUCCESS)
    {
      printf("sick_scan_xd library \"%s\" loaded successfully\n", libfilepath.c_str());
      sick_scan_api_lib = libfilepath;
      break;
    }
  }
  if (ret != SICK_SCAN_API_SUCCESS)
    exitOnError("SickScanApiLoadLibrary failed", ret);

  // (Re-)Initialize and run sick_scan_xd_api_test
  int user_key = 0;
  do
  {
    user_key = sick_scan_api_test_main(argc, argv, sick_scan_args, polling);
    std::this_thread::sleep_for(std::chrono::seconds(1));
    printf("sick_scan_xd_api_test finished with user key '%c' (%d), re-initialize and repeat sick_scan_xd_api_test ...\n", (char)user_key, user_key);
  } while (user_key == 'R' || user_key == 'r');

  // Unload and exit
  printf("sick_scan_xd_api_test finishing...\n");
  if ((ret = SickScanApiUnloadLibrary()) != SICK_SCAN_API_SUCCESS)
    exitOnError("SickScanApiUnloadLibrary failed", ret);
  printf("sick_scan_xd_api_test finished successfully\n");

  if (false) // Optional test: reload, initialize and run sick_scan_xd_api_test
  {
    printf("\nsick_scan_xd_api_test: reload %s\n", sick_scan_api_lib.c_str());
    if ((ret = SickScanApiLoadLibrary(sick_scan_api_lib.c_str())) != SICK_SCAN_API_SUCCESS)
      exitOnError("SickScanApiLoadLibrary failed", ret);
    printf("\nsick_scan_xd_api_test: restart\n");
    int user_key = 0;
    do
    {
      user_key = sick_scan_api_test_main(argc, argv, sick_scan_args, polling);
      std::this_thread::sleep_for(std::chrono::seconds(1));
      printf("sick_scan_xd_api_test finished with user key '%c' (%d), re-initialize and repeat sick_scan_xd_api_test ...\n", (char)user_key, user_key);
    } while (user_key == 'R' || user_key == 'r');
    printf("sick_scan_xd_api_test finishing...\n");
    if ((ret = SickScanApiUnloadLibrary()) != SICK_SCAN_API_SUCCESS)
      exitOnError("SickScanApiUnloadLibrary failed", ret);
    printf("sick_scan_xd_api_test finished successfully\n");
  }

  exit(EXIT_SUCCESS);
}
