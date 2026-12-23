/*
 * parser_robustness_test passes valid, truncated and randomly modified telegrams to the parsers of the
 * driver. The parsers must reject or accept them without accessing memory out of bounds. Run it with
 * AddressSanitizer and UndefinedBehaviorSanitizer to detect such accesses, see .github/workflows/native.yml.
 *
 * Usage: parser_robustness_test <telegram file> <directory of ScanSegmentAPI samples> [seed] [number of modifications]
 * The telegram file contains recorded telegrams, each preceded by its length (4 byte, little endian).
 * Returns 0 if all telegrams have been processed, 1 if the input files can't be read.
 */
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <random>
#include <string>
#include <vector>

// The scansegment headers must precede the headers which define short macros like T
#include "sick_scansegment_xd/compact_parser.h"
#include "sick_scansegment_xd/msgpack_parser.h"
#include "sick_scansegment_xd/msgpack_validator.h"
#include "sick_scan/binScanf.hpp"
#include "sick_scan/sick_cloud_transform.h"
#include "sick_scan/sick_scan_common.h"
#include "sick_scan/sick_generic_parser.h"
#include "sick_scan/sick_generic_field_mon.h"
#include "sick_scan/sick_generic_imu.h"
#include "sick_scan/sick_generic_radar.h"
#include "sick_scan/sick_lmd_scandata_parser.h"
#include "sick_scan/sick_scan_messages.h"

namespace
{
  typedef std::vector<uint8_t> Telegram;
  typedef std::function<void(Telegram&)> Parser;

  Telegram readFile(const std::string& path)
  {
    std::ifstream file(path, std::ios::binary);
    return Telegram((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  }

  std::vector<Telegram> readTelegrams(const std::string& path)
  {
    const Telegram data = readFile(path);
    std::vector<Telegram> telegrams;
    size_t pos = 0;
    while (pos + 4 <= data.size())
    {
      const size_t length = data[pos] | (data[pos + 1] << 8) | (data[pos + 2] << 16) | ((size_t)data[pos + 3] << 24);
      pos += 4;
      if (length > data.size() - pos)
        break;
      telegrams.emplace_back(data.begin() + pos, data.begin() + pos + length);
      pos += length;
    }
    return telegrams;
  }

  Telegram colaA(const std::string& command)
  {
    Telegram telegram(1, 0x02);
    telegram.insert(telegram.end(), command.begin(), command.end());
    telegram.push_back(0x03);
    return telegram;
  }

  /* Appends payload bytes given as hex string to a CoLa-B command. */
  Telegram colaB(const std::string& command, const std::string& hex_payload)
  {
    Telegram content(command.begin(), command.end());
    for (size_t n = 0; n + 1 < hex_payload.size(); n += 2)
      content.push_back((uint8_t)std::strtoul(hex_payload.substr(n, 2).c_str(), nullptr, 16));
    const uint32_t length = (uint32_t)content.size();
    Telegram telegram = { 2, 2, 2, 2, (uint8_t)(length >> 24), (uint8_t)(length >> 16), (uint8_t)(length >> 8), (uint8_t)length };
    telegram.insert(telegram.end(), content.begin(), content.end());
    uint8_t checksum = 0;
    for (uint8_t byte : content)
      checksum ^= byte;
    telegram.push_back(checksum);
    return telegram;
  }

  bool contains(const Telegram& telegram, const std::string& text)
  {
    return std::search(telegram.begin(), telegram.end(), text.begin(), text.end()) != telegram.end();
  }

  /* Replaces, inserts or removes some bytes. Values at the limits of the integer types are preferred. */
  Telegram modify(const Telegram& telegram, std::mt19937& rng)
  {
    static const uint8_t limits[] = { 0x00, 0x01, 0x7F, 0x80, 0xFE, 0xFF, ' ', '0', '9', '-', 'F' };
    Telegram result = telegram;
    const int num_modifications = 1 + rng() % 4;
    for (int n = 0; n < num_modifications && !result.empty(); n++)
    {
      // Most of the length and count fields are at the start of a telegram
      const size_t range = (rng() % 2) ? result.size() : (std::min<size_t>)(result.size(), 128);
      const size_t pos = rng() % range;
      const uint8_t value = (rng() % 2) ? limits[rng() % sizeof(limits)] : (uint8_t)rng();
      const size_t count = (std::min<size_t>)(1 + rng() % 4, result.size() - pos);
      switch (rng() % 6)
      {
        case 0:
          result.insert(result.begin() + pos, count, value);
          break;
        case 1:
          result.erase(result.begin() + pos, result.begin() + pos + count);
          break;
        case 2:
          result.resize(pos);
          break;
        default:
          std::fill(result.begin() + pos, result.begin() + pos + count, value);
          break;
      }
    }
    return result;
  }

  /*
   * Calls the parser with a copy of the telegram, so that AddressSanitizer detects any access behind it.
   * The memory contains only a terminating zero after the telegram, which SickScanCommon::loopOnce() appends, too.
   */
  void parse(const Parser& parser, const Telegram& telegram)
  {
    Telegram copy;
    copy.reserve(telegram.size() + 1);
    copy.insert(copy.end(), telegram.begin(), telegram.end());
    copy.push_back(0);
    copy.pop_back();
    parser(copy);
  }

  size_t run(const std::string& name, const Parser& parser, const Telegram& telegram, std::mt19937& rng, int num_modified)
  {
    size_t num_calls = 1;
    parse(parser, telegram);
    // All lengths of the header, some lengths of the remaining data
    for (size_t length = 0; length < telegram.size(); length += (length < 256 ? 1 : 1 + telegram.size() / 64), num_calls++)
      parse(parser, Telegram(telegram.begin(), telegram.begin() + length));
    for (int n = 0; n < num_modified; n++, num_calls++)
      parse(parser, modify(telegram, rng));
    std::cout << name << ": " << num_calls << " telegrams processed, original size " << telegram.size() << " byte" << std::endl;
    return num_calls;
  }

  void parseScandataBinary(const std::string& scanner, Telegram& telegram)
  {
    sick_scan_xd::SickGenericParser parser(scanner);
    short elev_angle_x200 = 0;
    double elevation_angle = 0;
    rosTime timestamp = rosTimeNow();
    bool fire_encoder = false;
    sick_scan_msg::Encoder encoder;
    int num_echos = 0;
    std::vector<float> vang, azimuth;
    ros_sensor_msgs::LaserScan scan;
    sick_scan_xd::parseCommonBinaryResultTelegram(telegram.data(), (int)telegram.size(), elev_angle_x200, 1.0 / 200.0, elevation_angle,
      timestamp, false, true, &parser, fire_encoder, encoder, num_echos, vang, azimuth, scan);
  }

  void parseScandataAscii(const std::string& scanner, Telegram& telegram)
  {
    sick_scan_xd::SickGenericParser parser(scanner);
    sick_scan_xd::SickScanConfig config;
    ros_sensor_msgs::LaserScan scan;
    int num_echos = 1, echo_mask = 0;
    parser.parse_datagram((char*)telegram.data(), telegram.size(), config, scan, num_echos, echo_mask);
  }

  void parseRadar(rosNodePtr node, bool binary, Telegram& telegram)
  {
    sick_scan_msg::RadarScan radar_scan;
    sick_scan_xd::SickScanRadarSingleton* radar = sick_scan_xd::SickScanRadarSingleton::getInstance(node);
    for (sick_scan_xd::RADAR_TYPE_ENUM radar_type : { sick_scan_xd::RADAR_1D, sick_scan_xd::RADAR_3D })
    {
      std::vector<sick_scan_xd::SickScanRadarObject> objects;
      std::vector<sick_scan_xd::SickScanRadarRawTarget> targets;
      Telegram data(telegram);
      radar->setNameOfRadar("radar", radar_type);
      radar->parseRadarDatagram((char*)data.data(), data.size(), binary, &radar_scan, objects, targets);
    }
  }

  void parseImu(bool binary, Telegram& telegram)
  {
    sick_scan_xd::SickScanImu imu(nullptr, 0);
    sick_scan_xd::SickScanImuValue value;
    char* data = (char*)telegram.data();
    if (imu.isImuDatagram(data, telegram.size()))
    {
      if (binary)
        imu.parseBinaryDatagram(data, telegram.size(), &value);
      else
        imu.parseAsciiDatagram(data, telegram.size(), &value);
    }
  }

  void parseMonitoringField(bool binary, Telegram& telegram)
  {
    sick_scan_xd::SickScanFieldMonSingleton* field_mon = sick_scan_xd::SickScanFieldMonSingleton::getInstance();
    if (binary)
      field_mon->parseBinaryDatagram(telegram, 0);
    else
      field_mon->parseAsciiDatagram(telegram, 0);
  }

  void parseMessages(bool binary, Telegram& telegram)
  {
    const rosTime timestamp = rosTimeNow();
    const int length = (int)telegram.size();
    sick_scan_msg::LIDoutputstateMsg output_state;
    sick_scan_xd::SickScanMessages::parseLIDoutputstateMsg(timestamp, telegram.data(), length, binary, "cloud", output_state);
    for (sick_scan_xd::EVAL_FIELD_SUPPORT eval_field : { sick_scan_xd::USE_EVAL_FIELD_TIM7XX_LOGIC, sick_scan_xd::USE_EVAL_FIELD_LMS5XX_LOGIC })
    {
      sick_scan_msg::LFErecMsg lferec;
      sick_scan_xd::SickScanMessages::parseLFErecMsg(timestamp, telegram.data(), length, binary, eval_field, "cloud", lferec);
    }
    sick_scan_xd::SickScanMessages::getSopasCmdKeyword(telegram.data(), length);
    sick_scan_xd::SickScanFieldMonSingleton* field_mon = sick_scan_xd::SickScanFieldMonSingleton::getInstance();
    if (binary)
    {
      sick_scan_msg::LIDinputstateMsg input_state;
      field_mon->parseBinaryLIDinputstateMsg(telegram.data(), length, input_state);
    }
    uint16_t active_field_set = 0;
    uint8_t selection_method = 0;
    field_mon->parseActiveFieldSetResponse(telegram.data(), length, &active_field_set);
    field_mon->parseFieldSetSelectionMethodResponse(telegram.data(), length, &selection_method);
  }

  void parseReply(Telegram& telegram)
  {
    int value1 = 0, value2 = 0, length = 0;
    char text[8] = { 0 };
    binScanfVec(&telegram, "%4y%4ysRA SCdevicestate %1y", &value1, &value2, &length);
    binScanfVec(&telegram, "%4y%4ysRA LocationName %2y%7s", &value1, &value2, &length, text);
  }

  void parseCompact(Telegram& telegram)
  {
    sick_scansegment_xd::ScanSegmentParserConfig config;
    sick_scansegment_xd::ScanSegmentParserOutput output;
    sick_scan_xd::SickCloudTransform no_transform;
    sick_scansegment_xd::CompactDataParser::Parse(config, telegram, fifo_clock::now(), no_transform, output, false);
  }

  void parseMsgpack(Telegram& telegram)
  {
    sick_scansegment_xd::ScanSegmentParserOutput output;
    sick_scan_xd::SickCloudTransform no_transform;
    sick_scansegment_xd::MsgPackValidatorData validator_data;
    sick_scansegment_xd::MsgPackParser::Parse(telegram, fifo_clock::now(), no_transform, output, validator_data,
      sick_scansegment_xd::MsgPackValidator(), false, false, false, false);
  }

  /* Telegrams which are not part of the recordings */
  std::vector<Telegram> additionalTelegrams()
  {
    return {
      colaA("sSN LMDscandata 1 1 89A27F 0 0 343 347 27477BA9 2747813B 0 0 7 0 0 1388 168 0 1 DIST1 3F800000 00000000 186A0 1388 8 8A1 8A0 89F 8A2 8A5 8A3 0 1 1 RSSI1 3F800000 00000000 186A0 1388 8 FE FD FC FB FA F9 0 1 0 0 0 0 0 0"),
      colaA("sSN LIDoutputstate 0 1 1 1A 1 22 0 1 2 4 0 0 0 0"),
      colaA("sSN LFErec 1 1 0 3F800000 0 D05 FFF92230 0 0 0 1 7B2 1 1 8 33 2E 9AC90"),
      colaA("sSN InertialMeasurementUnit BD9B8E8F BC2A5E2C 411C9F9C 3A8D2A5E BA8D2A5E 3A0D2A5E 3F7FFA9E BBB08C5E 3C23D70A 0 0 0 0 1 8FB40"),
      colaA("sRA field001 1 0 0 3F800000 0 1388 0 1 3 3E8 0 3E8 1C2 3E8 384 0 0 0 0 0 field 0"),
      colaA("sRA ActiveFieldSet 1"),
      colaA("sRA FieldSetSelectionMethod 1"),
      colaB("sSN LIDoutputstate ", "000000000000010000012600000001220000000000010000000402000000000000"),
      colaB("sSN LIDinputstate ", "0000000000000100000000000000000000"),
      colaB("sSN LFErec ", "00030001010000""00003f8000000000000000000d05fff92230000000000000000107b2010108332e0009ac90"
        "0001020000""00003f8000000000000000000d05fff92230010000000000000107b201010834020006""9f50"
        "0001030000""00003f8000000000000000000d05fff92230010000000000000107b20101083335""0009ac90"),
      colaB("sRA ActiveFieldSet ", "0001"),
      colaB("sRA FieldSetSelectionMethod ", "01"),
      colaB("sRA SCdevicestate ", "01"),
      colaB("sRA LocationName ", "000B6e6f7420646566696e6564"),
    };
  }
}

int main(int argc, char** argv)
{
  if (argc < 3)
  {
    std::cerr << "Usage: " << argv[0] << " <telegram file> <sample directory> [seed] [number of modifications]" << std::endl;
    return 1;
  }
  std::vector<Telegram> telegrams = readTelegrams(argv[1]);
  const std::vector<Telegram> additional = additionalTelegrams();
  telegrams.insert(telegrams.end(), additional.begin(), additional.end());
  if (telegrams.size() == additional.size())
  {
    std::cerr << "## ERROR parser_robustness_test: no telegrams in " << argv[1] << std::endl;
    return 1;
  }
  const uint32_t seed = (argc > 3) ? (uint32_t)std::strtoul(argv[3], nullptr, 10) : 1;
  const int num_modified = (argc > 4) ? std::atoi(argv[4]) : 1000;
  std::cout << "seed " << seed << ", " << num_modified << " modifications of each telegram" << std::endl;
  std::mt19937 rng(seed);

  setVerboseLevel(5); // errors are expected
  int ros_argc = 1;
  ros::init(ros_argc, argv, "parser_robustness_test", ros::init_options::NoSigintHandler);
  ros::NodeHandle node("~");

  size_t num_calls = 0;
  for (const Telegram& telegram : telegrams)
  {
    const bool binary = (telegram.size() > 8 && telegram[0] == 2 && telegram[1] == 2);
    const std::string protocol = (binary ? " (CoLa-B)" : " (CoLa-A)");
    if (contains(telegram, "LMDscandata"))
    {
      for (const std::string& scanner : { std::string(SICK_SCANNER_TIM_5XX_NAME), std::string(SICK_SCANNER_MRS_1XXX_NAME), std::string(SICK_SCANNER_LMS_4XXX_NAME) })
      {
        Parser parser = [scanner, binary](Telegram& data) { binary ? parseScandataBinary(scanner, data) : parseScandataAscii(scanner, data); };
        num_calls += run("LMDscandata " + scanner + protocol, parser, telegram, rng, num_modified);
      }
    }
    else if (contains(telegram, "LMDradardata"))
      num_calls += run("LMDradardata" + protocol, [&](Telegram& data) { parseRadar(&node, binary, data); }, telegram, rng, num_modified);
    else if (contains(telegram, "InertialMeasurementUnit"))
      num_calls += run("InertialMeasurementUnit" + protocol, [&](Telegram& data) { parseImu(binary, data); }, telegram, rng, num_modified);
    else if (contains(telegram, "sRA field"))
      num_calls += run("field" + protocol, [&](Telegram& data) { parseMonitoringField(binary, data); }, telegram, rng, num_modified);
    else
    {
      num_calls += run("messages" + protocol, [&](Telegram& data) { parseMessages(binary, data); }, telegram, rng, num_modified);
      num_calls += run("reply" + protocol, parseReply, telegram, rng, num_modified);
    }
  }
  const std::string samples = argv[2];
  for (const std::string name : { "sample.compact", "sample_30deg.compact", "sample.msgpack", "sample_30deg.msgpack" })
  {
    const Telegram telegram = readFile(samples + "/" + name);
    if (telegram.empty())
    {
      std::cerr << "## ERROR parser_robustness_test: can't read " << samples << "/" << name << std::endl;
      return 1;
    }
    const bool compact = (name.find(".compact") != std::string::npos);
    num_calls += run(name, compact ? parseCompact : parseMsgpack, telegram, rng, num_modified);
  }
  std::cout << num_calls << " telegrams processed" << std::endl;
  return 0;
}
