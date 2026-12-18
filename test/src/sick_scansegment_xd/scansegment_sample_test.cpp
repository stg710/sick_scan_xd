/*
 * scansegment_sample_test parses the sample segments published by SICK AG in the
 * ScanSegmentAPI (test/data/sick_scansegmentapi) with the driver's compact and
 * msgpack parsers and checks the values documented for these samples.
 *
 * Usage: scansegment_sample_test <directory containing the sample files>
 * Returns 0 if all checks pass, 1 otherwise.
 */
#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES // M_PI on Windows
#endif
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "sick_scan/sick_cloud_transform.h"
#include "sick_scansegment_xd/compact_parser.h"
#include "sick_scansegment_xd/msgpack_parser.h"
#include "sick_scansegment_xd/msgpack_validator.h"

namespace
{
  int s_num_checks = 0;
  int s_num_failures = 0;

  void check(bool condition, const std::string& description)
  {
    s_num_checks++;
    if (!condition)
    {
      s_num_failures++;
      std::cerr << "FAILED: " << description << std::endl;
    }
  }

  bool approxEqual(double value, double expected, double tolerance)
  {
    return std::fabs(value - expected) <= tolerance;
  }

  std::vector<uint8_t> readFile(const std::string& path)
  {
    std::ifstream file(path, std::ios::binary);
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  }

  const double DEG = M_PI / 180.0;

  /* Expected content of a sample scan: beams, echos and the documented values for all beams. */
  struct ExpectedScan
  {
    double theta_start_deg;
    double theta_stop_deg;
    double distance_m;
  };

  /*
   * Checks the points of a parsed scan group: num_echos scanlines with num_beams points each,
   * evenly spaced from theta_start to theta_stop. Distances are compared with the given tolerance.
   */
  void checkScangroup(const sick_scansegment_xd::ScanSegmentParserOutput::Scangroup& group, const std::string& name,
    int num_beams, int num_echos, const ExpectedScan* expected, double distance_tolerance_m, double azimuth_tolerance_rad)
  {
    check((int)group.scanlines.size() == num_echos, name + ": " + std::to_string(num_echos) + " echos, got " + std::to_string(group.scanlines.size()));
    for (size_t echo = 0; echo < group.scanlines.size(); echo++)
    {
      const std::vector<sick_scansegment_xd::ScanSegmentParserOutput::LidarPoint>& points = group.scanlines[echo].points;
      std::string scanline = name + " echo " + std::to_string(echo);
      check((int)points.size() == num_beams, scanline + ": " + std::to_string(num_beams) + " points, got " + std::to_string(points.size()));
      for (size_t n = 0; n < points.size(); n++)
      {
        const sick_scansegment_xd::ScanSegmentParserOutput::LidarPoint& point = points[n];
        std::string where = scanline + " point " + std::to_string(n);
        check(std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z), where + ": finite coordinates");
        if (expected)
        {
          double azimuth = (expected->theta_start_deg + (expected->theta_stop_deg - expected->theta_start_deg) * n / (std::max)(1, num_beams - 1)) * DEG;
          double azimuth_diff = std::remainder(point.azimuth - azimuth, 2 * M_PI);
          check(approxEqual(point.range, expected->distance_m, distance_tolerance_m), where + ": range " + std::to_string(point.range) + ", expected " + std::to_string(expected->distance_m));
          check(std::fabs(azimuth_diff) <= azimuth_tolerance_rad, where + ": azimuth " + std::to_string(point.azimuth / DEG) + " deg, expected " + std::to_string(azimuth / DEG) + " deg");
          double radius = std::sqrt(point.x * point.x + point.y * point.y + point.z * point.z);
          check(approxEqual(radius, point.range, 1e-3 + 1e-5 * point.range), where + ": |(x,y,z)| " + std::to_string(radius) + " matches range " + std::to_string(point.range));
        }
      }
    }
  }

  /* The reflector bit is set for every beam. The driver flags one echo per beam, see CompactDataParser::ParseModuleMeasurementData. */
  void checkReflectorBits(const sick_scansegment_xd::ScanSegmentParserOutput::Scangroup& group, const std::string& name)
  {
    for (size_t beam = 0; !group.scanlines.empty() && beam < group.scanlines[0].points.size(); beam++)
    {
      int num_flagged = 0;
      for (size_t echo = 0; echo < group.scanlines.size(); echo++)
        if (beam < group.scanlines[echo].points.size() && group.scanlines[echo].points[beam].reflectorbit == 1)
          num_flagged++;
      check(num_flagged == 1, name + " beam " + std::to_string(beam) + ": reflector bit set on one echo, got " + std::to_string(num_flagged));
    }
  }

  /* Parses sample.compact: header and module metadata, then the measurement data of both modules. */
  void testSampleCompact(const std::string& folder)
  {
    std::vector<uint8_t> data = readFile(folder + "/sample.compact");
    check(data.size() == 380, "sample.compact: 380 bytes");
    sick_scansegment_xd::CompactSegmentData segment;
    uint32_t payload_length = 0, num_bytes_required = 0;
    bool success = sick_scansegment_xd::CompactDataParser::ParseSegment(data.data(), data.size(), &segment, payload_length, num_bytes_required);
    check(success, "sample.compact: ParseSegment succeeds");
    check(payload_length + 4 == data.size(), "sample.compact: payload length " + std::to_string(payload_length) + " + 4 byte CRC equals the file size");
    check(segment.segmentHeader.commandId == 1, "sample.compact: telegram type 1");
    check(segment.segmentHeader.telegramCounter == 333, "sample.compact: telegram counter 333");
    check(segment.segmentHeader.timeStampTransmit == 444, "sample.compact: transmit timestamp 444");
    check(segment.segmentModules.size() == 2, "sample.compact: 2 modules, got " + std::to_string(segment.segmentModules.size()));
    const ExpectedScan expected[2] = { { 0, 9, 0.123456 }, { 90, 99, 0.456123 } };
    for (size_t m = 0; m < segment.segmentModules.size() && m < 2; m++)
    {
      const sick_scansegment_xd::CompactModuleMetaData& meta = segment.segmentModules[m].moduleMetadata;
      const sick_scansegment_xd::CompactModuleMeasurementData& measurement = segment.segmentModules[m].moduleMeasurement;
      std::string name = "sample.compact module " + std::to_string(m);
      check(meta.valid && measurement.valid, name + ": valid");
      check(meta.SegmentCounter == 666, name + ": segment counter 666");
      check(meta.FrameNumber == 999, name + ": frame number 999");
      check(meta.SenderId == 555, name + ": sender id 555");
      check(meta.Availability == 1, name + ": availability 1");
      check(meta.NumberOfLinesInModule == 1, name + ": 1 line");
      check(meta.NumberOfBeamsPerScan == 10, name + ": 10 beams");
      check(meta.NumberOfEchosPerBeam == 2, name + ": 2 echos");
      check(meta.ThetaStart.size() == 1 && approxEqual(meta.ThetaStart[0], expected[m].theta_start_deg * DEG, 1e-4), name + ": theta start");
      check(meta.ThetaStop.size() == 1 && approxEqual(meta.ThetaStop[0], expected[m].theta_stop_deg * DEG, 1e-4), name + ": theta stop");
      check(measurement.scandata.size() == 1, name + ": 1 scan group");
      if (measurement.scandata.size() == 1)
        checkScangroup(measurement.scandata[0], name, 10, 2, &expected[m], 1.0e-3, 0.1 * DEG); // compact stores distances as uint16 and azimuth angles scaled to uint16
    }
  }

  /* Parses sample_30deg.compact: 16 modules (scans) with 30 beams and 3 echos each. */
  void testSample30degCompact(const std::string& folder)
  {
    std::vector<uint8_t> data = readFile(folder + "/sample_30deg.compact");
    sick_scansegment_xd::CompactSegmentData segment;
    uint32_t payload_length = 0, num_bytes_required = 0;
    bool success = sick_scansegment_xd::CompactDataParser::ParseSegment(data.data(), data.size(), &segment, payload_length, num_bytes_required);
    check(success, "sample_30deg.compact: ParseSegment succeeds");
    check(payload_length + 4 == data.size(), "sample_30deg.compact: payload length + 4 byte CRC equals the file size");
    size_t num_lines = 0;
    for (size_t m = 0; m < segment.segmentModules.size(); m++)
    {
      const sick_scansegment_xd::CompactModuleMetaData& meta = segment.segmentModules[m].moduleMetadata;
      const sick_scansegment_xd::CompactModuleMeasurementData& measurement = segment.segmentModules[m].moduleMeasurement;
      std::string name = "sample_30deg.compact module " + std::to_string(m);
      check(meta.valid && measurement.valid, name + ": valid");
      check(meta.NumberOfBeamsPerScan == 30, name + ": 30 beams");
      check(meta.NumberOfEchosPerBeam == 3, name + ": 3 echos");
      num_lines += meta.NumberOfLinesInModule;
      for (size_t g = 0; g < measurement.scandata.size(); g++)
      {
        checkScangroup(measurement.scandata[g], name + " group " + std::to_string(g), 30, 3, 0, 0, 0);
        checkReflectorBits(measurement.scandata[g], name + " group " + std::to_string(g));
      }
    }
    check(num_lines == 16, "sample_30deg.compact: 16 scans, got " + std::to_string(num_lines));
  }

  /* Parses a msgpack sample and returns the parser output. */
  bool parseMsgpack(const std::string& path, sick_scansegment_xd::ScanSegmentParserOutput& result)
  {
    std::vector<uint8_t> data = readFile(path);
    sick_scan_xd::SickCloudTransform no_transform;
    sick_scansegment_xd::MsgPackValidatorData validator_data;
    return sick_scansegment_xd::MsgPackParser::Parse(data, fifo_clock::now(), no_transform, result, validator_data,
      sick_scansegment_xd::MsgPackValidator(), false, false, false, false);
  }

  /* Parses sample.msgpack: one segment with two scans of 10 beams and 2 echos. */
  void testSampleMsgpack(const std::string& folder)
  {
    sick_scansegment_xd::ScanSegmentParserOutput result;
    bool success = parseMsgpack(folder + "/sample.msgpack", result);
    check(success, "sample.msgpack: Parse succeeds");
    check(result.segmentIndex == 666, "sample.msgpack: segment counter 666, got " + std::to_string(result.segmentIndex));
    check(result.telegramCnt == 333, "sample.msgpack: telegram counter 333, got " + std::to_string(result.telegramCnt));
    check(result.scandata.size() == 2, "sample.msgpack: 2 scan groups, got " + std::to_string(result.scandata.size()));
    const ExpectedScan expected[2] = { { 0, 9, 0.123456 }, { 90, 99, 0.456123 } };
    for (size_t g = 0; g < result.scandata.size() && g < 2; g++)
      checkScangroup(result.scandata[g], "sample.msgpack group " + std::to_string(g), 10, 2, &expected[g], 1.0e-5, 1.0e-4);
  }

  /* Parses sample_30deg.msgpack: 16 scans with 30 beams and 3 echos each, reflector bit set. */
  void testSample30degMsgpack(const std::string& folder)
  {
    sick_scansegment_xd::ScanSegmentParserOutput result;
    bool success = parseMsgpack(folder + "/sample_30deg.msgpack", result);
    check(success, "sample_30deg.msgpack: Parse succeeds");
    check(result.scandata.size() == 16, "sample_30deg.msgpack: 16 scan groups, got " + std::to_string(result.scandata.size()));
    for (size_t g = 0; g < result.scandata.size(); g++)
    {
      std::string name = "sample_30deg.msgpack group " + std::to_string(g);
      checkScangroup(result.scandata[g], name, 30, 3, 0, 0, 0);
      checkReflectorBits(result.scandata[g], name);
    }
  }

  /* A segment cut short at any length must be rejected or need more bytes, never parse beyond its end. */
  void testTruncatedCompact(const std::string& folder)
  {
    std::vector<uint8_t> data = readFile(folder + "/sample.compact");
    for (size_t len = 0; len + 4 < data.size(); len++)
    {
      std::vector<uint8_t> truncated(data.begin(), data.begin() + len);
      sick_scansegment_xd::CompactSegmentData segment;
      uint32_t payload_length = 0, num_bytes_required = 0;
      bool success = sick_scansegment_xd::CompactDataParser::ParseSegment(truncated.data(), truncated.size(), &segment, payload_length, num_bytes_required);
      check(!success || num_bytes_required > len, "sample.compact truncated to " + std::to_string(len) + " bytes is not reported as complete");
    }
  }
}

int main(int argc, char** argv)
{
  if (argc < 2)
  {
    std::cerr << "Usage: " << argv[0] << " <directory with the SICK ScanSegmentAPI sample files>" << std::endl;
    return 1;
  }
  std::string folder = argv[1];
  testSampleCompact(folder);
  testSample30degCompact(folder);
  testSampleMsgpack(folder);
  testSample30degMsgpack(folder);
  testTruncatedCompact(folder);
  std::cout << "scansegment_sample_test: " << (s_num_checks - s_num_failures) << " of " << s_num_checks << " checks passed" << std::endl;
  return s_num_failures == 0 ? 0 : 1;
}
