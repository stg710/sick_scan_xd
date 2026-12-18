/**
* \file
* \brief Laser Scanner communication (TCP Helper Class)
* Copyright (C) 2013, Osnabrueck University
* Copyright (C) 2017, Ing.-Buero Dr. Michael Lehning, Hildesheim
* Copyright (C) 2017, SICK AG, Waldkirch
* All rights reserved.
*
* Licensed under the Apache License, Version 2.0 (the "License");
* you may not use this file except in compliance with the License.
* You may obtain a copy of the License at
*
*       http://www.apache.org/licenses/LICENSE-2.0
*
*   Unless required by applicable law or agreed to in writing, software
*   distributed under the License is distributed on an "AS IS" BASIS,
*   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
*   See the License for the specific language governing permissions and
*   limitations under the License.
*
*
* All rights reserved.
*
* Redistribution and use in source and binary forms, with or without
* modification, are permitted provided that the following conditions are met:
*
*     * Redistributions of source code must retain the above copyright
*       notice, this list of conditions and the following disclaimer.
*     * Redistributions in binary form must reproduce the above copyright
*       notice, this list of conditions and the following disclaimer in the
*       documentation and/or other materials provided with the distribution.
*     * Neither the name of Osnabrueck University nor the names of its
*       contributors may be used to endorse or promote products derived from
*       this software without specific prior written permission.
*     * Neither the name of SICK AG nor the names of its
*       contributors may be used to endorse or promote products derived from
*       this software without specific prior written permission
*     * Neither the name of Ing.-Buero Dr. Michael Lehning nor the names of its
*       contributors may be used to endorse or promote products derived from
*       this software without specific prior written permission
*
* THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
* AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
* IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
* ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
* LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
* CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
* SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
* INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
* CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
* ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
* POSSIBILITY OF SUCH DAMAGE.
*
*  Last modified: 12th Dec 2017
*
*      Authors:
*         Michael Lehning <michael.lehning@lehning.de>
*         Jochen Sprickerhof <jochen@sprickerhof.de>
*         Martin Günther <mguenthe@uos.de>
*
* Based on the TiM communication example by SICK AG.
*
*/

#ifdef _MSC_VER
#pragma warning(disable: 4996)
#pragma warning(disable: 4267)
#pragma warning(disable: 4101)   // C4101: "e" : Unreferenzierte lokale Variable
//#define _WIN32_WINNT 0x0501

#endif

#include <sick_scan/sick_scan_common_tcp.h>
#include <sick_scan/sick_scan_messages.h>
#include <sick_scan/tcp/colaa.hpp>
#include <sick_scan/tcp/colab.hpp>

#include <algorithm>
#include <iterator>
#include <vector>
#include <sick_scan/sick_generic_radar.h>

std::vector<unsigned char> exampleData(65536);
std::vector<unsigned char> receivedData(65536);
static long receivedDataLen = 0;

static int getDiagnosticErrorCode()
{
#ifdef _MSC_VER
#undef ERROR
  return(2);
#else
  return diagnostic_msgs_DiagnosticStatus_ERROR; // (diagnostic_msgs::DiagnosticStatus::ERROR);
#endif
}

namespace sick_scan_xd
{
  bool emulateReply(UINT8 *requestData, int requestLen, std::vector<unsigned char> *replyVector)
  {
    std::string request;
    std::string reply;
    std::vector<std::string> keyWordList;
    std::vector<std::string> answerList;

    keyWordList.push_back("sMN SetAccessMode");
    answerList.push_back("sAN SetAccessMode 1");

    keyWordList.push_back("sWN EIHstCola");
    answerList.push_back("sWA EIHstCola");

    keyWordList.push_back("sRN FirmwareVersion");
    answerList.push_back("sRA FirmwareVersion 8 1.0.0.0R");

    keyWordList.push_back("sRN OrdNum");
    answerList.push_back("sRA OrdNum 7 1234567");

    keyWordList.push_back("sWN TransmitTargets 1");
    answerList.push_back("sWA TransmitTargets");

    keyWordList.push_back("sWN TransmitObjects 1");
    answerList.push_back("sWA TransmitObjects");

    keyWordList.push_back("sWN TCTrackingMode 0");
    answerList.push_back("sWA TCTrackingMode");

    keyWordList.push_back("sRN SCdevicestate");
    answerList.push_back("sRA SCdevicestate 1");

    keyWordList.push_back("sRN DItype");
    answerList.push_back("sRA DItype F RMSxxxxx.xxxxxx");

    keyWordList.push_back("sRN ODoprh");
    answerList.push_back("sRA ODoprh 451");

    keyWordList.push_back("sMN mSCloadappdef");
    answerList.push_back("sAN mSCloadappdef");


    keyWordList.push_back("sRN SerialNumber");
    answerList.push_back("sRA SerialNumber 8 18020073");

    keyWordList.push_back("sMN Run");
    answerList.push_back("sAN Run 1s");

    keyWordList.push_back("sRN ODpwrc");
    answerList.push_back("sRA ODpwrc 20");

    keyWordList.push_back("sRN LocationName");
    answerList.push_back("sRA LocationName B not defined");

    keyWordList.push_back("sEN LMDradardata 1");
    answerList.push_back("sEA LMDradardata 1");

    for (int i = 0; i < requestLen; i++)
    {
      request += (char) requestData[i];
    }
    for (int i = 0; i < keyWordList.size(); i++)
    {
      if (request.find(keyWordList[i]) != std::string::npos)
      {
        reply = (char) 0x02;
        reply += answerList[i];
        reply += (char) 0x03;
      }
    }

    replyVector->clear();
    for (int i = 0; i < reply.length(); i++)
    {
      replyVector->push_back((unsigned char) reply[i]);
    }

    /*
    [ INFO] [1528529344.549395616]: Sending  : sMN SetAccessMode 3 F4724744
    [ INFO] [1528529344.561586132]: Receiving: <STX>sAN SetAccessMode 1<ETX>
    [ INFO] [1528529344.762744671]: Sending  : sWN EIHstCola 0
    [ INFO] [1528529344.773724438]: Receiving: <STX>sWA EIHstCola<ETX>
    [ INFO] [1528529344.974179025]: Sending  : sRN FirmwareVersion
    [ INFO] [1528529344.984661053]: Receiving: <STX>sRA FirmwareVersion 8 1.0.0.0R<ETX>
    [ INFO] [1528529345.185611387]: Sending  : sRN SCdevicestate
    [ INFO] [1528529345.196674196]: Receiving: <STX>sRA SCdevicestate 0<ETX>
    [ INFO] [1528529345.397188260]: Sending  : sRN ODoprh
    [ INFO] [1528529345.408031755]: Receiving: <STX>sRA ODoprh 451<ETX>
    [ INFO] [1528529345.614470312]: Sending  : sRN ODpwrc
    [ INFO] [1528529345.625206208]: Receiving: <STX>sRA ODpwrc 20<ETX>
    [ INFO] [1528529345.833883454]: Sending  : sRN LocationName
    [ INFO] [1528529345.844817147]: Receiving: <STX>sRA LocationName B not defined<ETX>
    [ INFO] [1528529345.847471777]: Sending  : sEN LMDradardata 1
    [ INFO] [1528529345.858786921]: Receiving: <STX>sEA LMDradardata 1<ETX>
    */
    return (true);
  }


  SickScanCommonTcp::SickScanCommonTcp(const std::string &hostname, const std::string &port, int &timelimit,
      rosNodePtr nh, SickGenericParser *parser, char cola_dialect_id)
      :
      SickScanCommon(nh, parser),
      //deadline_(io_service_),
      hostname_(hostname),
      port_(port),
      timelimit_(timelimit)
  {

    setEmulSensor(false);
    if ((cola_dialect_id == 'a') || (cola_dialect_id == 'A'))
    {
      this->setProtocolType(CoLa_A);
    }

    if ((cola_dialect_id == 'b') || (cola_dialect_id == 'B'))
    {
      this->setProtocolType(CoLa_B);
    }

    assert(this->getProtocolType() != CoLa_Unknown);

    m_numberOfBytesInReceiveBuffer = 0;
    m_alreadyReceivedBytes = 0;
    this->setReplyMode(0);
    // io_service_.setReadCallbackFunction(boost::bind(&SopasDevice::readCallbackFunction, this, _1, _2));

    // Set up the deadline actor to implement timeouts.
    // Based on blocking TCP example on:
    // http://www.boost.org/doc/libs/1_46_0/doc/html/boost_asio/example/timeouts/blocking_tcp_client.cpp
    //deadline_.expires_at(boost::posix_time::pos_infin);
    //checkDeadline();

  }

  SickScanCommonTcp::~SickScanCommonTcp()
  {
    // stop_scanner(true);
    close_device();
  }


  int SickScanCommonTcp::reinit(rosNodePtr nh, int delay_millisec)
  {
    close_device();
    usleep(delay_millisec * 1000);
    return init(nh);
  }


  //using boost::asio::ip::tcp;
  //using boost::lambda::var;
  //using boost::lambda::_1;


  void SickScanCommonTcp::disconnectFunction()
  {

  }

  void SickScanCommonTcp::disconnectFunctionS(void *obj)
  {
    if (obj != NULL)
    {
      ((SickScanCommonTcp *) (obj))->disconnectFunction();
    }
  }

  void SickScanCommonTcp::readCallbackFunctionS(void *obj, UINT8 *buffer, UINT32 &numOfBytes)
  {
    ((SickScanCommonTcp *) obj)->readCallbackFunction(buffer, numOfBytes);
  }


  void SickScanCommonTcp::setReplyMode(int _mode)
  {
    m_replyMode = _mode;
  }

  int SickScanCommonTcp::getReplyMode()
  {
    return (m_replyMode);
  }

#if 0
  void SickScanCommonTcp::setProtocolType(char cola_dialect_id)
  {
    if ((cola_dialect_id == 'a') || (cola_dialect_id == 'A'))
    {
      this->m_protocol = CoLa_A;
    }
    else
    {
      this->m_protocol = CoLa_B;
    }
  }
#endif

/*!
		\brief Set emulation flag (using emulation instead of "real" scanner - currently implemented for radar
		\param _emulFlag: Flag to switch emulation on or off
		\return
*/
  void SickScanCommonTcp::setEmulSensor(bool _emulFlag)
  {
    m_emulSensor = _emulFlag;
  }

/*!
		\brief get emulation flag (using emulation instead of "real" scanner - currently implemented for radar
		\param
		\return bool: Flag to switch emulation on or off
*/
  bool SickScanCommonTcp::getEmulSensor()
  {
    return (m_emulSensor);
  }

  //
  // Look for 23-frame (STX/ETX) in receive buffer.
  // Move frame to start of buffer
  //
  // Return: 0 : No (complete) frame found
  //        >0 : Frame length
  //
  SopasEventMessage SickScanCommonTcp::findFrameInReceiveBuffer()
  {
    // Discard bytes up to the next occurrence of start_seq after offset 0. If no complete start sequence follows,
    // keep the longest suffix that begins one, since a TCP read can end in the middle of the start sequence.
    auto discardUntilNextStart = [this](const uint8_t* start_seq, size_t start_seq_len)
    {
      if (m_numberOfBytesInReceiveBuffer == 0)
        return;
      size_t next = 1;
      while (next + start_seq_len <= m_numberOfBytesInReceiveBuffer && memcmp(&m_receiveBuffer[next], start_seq, start_seq_len) != 0)
        next++;
      if (next + start_seq_len > m_numberOfBytesInReceiveBuffer)
      {
        size_t keep = std::min<size_t>(start_seq_len - 1, m_numberOfBytesInReceiveBuffer - 1);
        while (keep > 0 && memcmp(&m_receiveBuffer[m_numberOfBytesInReceiveBuffer - keep], start_seq, keep) != 0)
          keep--;
        memmove(&m_receiveBuffer[0], &m_receiveBuffer[m_numberOfBytesInReceiveBuffer - keep], keep);
        m_numberOfBytesInReceiveBuffer = (UINT32)keep;
      }
      else
      {
        memmove(&m_receiveBuffer[0], &m_receiveBuffer[next], m_numberOfBytesInReceiveBuffer - next);
        m_numberOfBytesInReceiveBuffer -= (UINT32)next;
      }
    };

    if (getProtocolType() == CoLa_A)
    {
      // CoLa-A frame := STX (0x02) + payload + ETX (0x03)
      const uint8_t stx = 0x02;
      while (m_numberOfBytesInReceiveBuffer > 0)
      {
        if (m_receiveBuffer[0] != stx)
        {
          // Look for starting STX
          UINT32 i = 1;
          while (i < m_numberOfBytesInReceiveBuffer && m_receiveBuffer[i] != stx)
            i++;
          if (i >= m_numberOfBytesInReceiveBuffer)
          {
            m_numberOfBytesInReceiveBuffer = 0; // No start found, everything can be discarded
            return SopasEventMessage();
          }
          memmove(&(m_receiveBuffer[0]), &(m_receiveBuffer[i]), m_numberOfBytesInReceiveBuffer - i);
          m_numberOfBytesInReceiveBuffer -= i;
        }
        // Look for ending ETX within the maximum frame size
        UINT32 search_end = std::min<UINT32>(m_numberOfBytesInReceiveBuffer, (UINT32)MAX_SOPAS_FRAME_SIZE);
        UINT32 i = 1;
        while (i < search_end && m_receiveBuffer[i] != 0x03)
          i++;
        if (i < search_end)
        {
          return SopasEventMessage(m_receiveBuffer, CoLa_A, i + 1);
        }
        if (m_numberOfBytesInReceiveBuffer < (UINT32)MAX_SOPAS_FRAME_SIZE)
        {
          return SopasEventMessage(); // frame not complete yet
        }
        // No ETX within the maximum frame size: drop this start and resynchronize on the next STX
        printWarning("SickScanCommonNw::findFrameInReceiveBuffer: CoLa-A frame exceeds " + ::toString(MAX_SOPAS_FRAME_SIZE) + " bytes, frame discarded.");
        discardUntilNextStart(&stx, 1);
      }
      return SopasEventMessage();
    }
    else if (getProtocolType() == CoLa_B)
    {
      // CoLa-B frame := 0x02020202 + 4 byte payload length (big endian) + payload + 1 byte checksum (xor over payload)
      const uint8_t magic[4] = { 0x02, 0x02, 0x02, 0x02 };
      const UINT32 header_len = 8, frame_overhead = 9;
      while (m_numberOfBytesInReceiveBuffer >= sizeof(magic))
      {
        if (memcmp(&m_receiveBuffer[0], magic, sizeof(magic)) != 0)
        {
          discardUntilNextStart(magic, sizeof(magic));
          continue;
        }
        if (m_numberOfBytesInReceiveBuffer < frame_overhead)
        {
          printInfoMessage("SickScanCommonNw::findFrameInReceiveBuffer: Frame cannot be decoded yet, only " +
                           ::toString(m_numberOfBytesInReceiveBuffer) + " bytes in the buffer.", m_beVerbose);
          return SopasEventMessage();
        }
        UINT32 payloadlength = ((UINT32)m_receiveBuffer[4] << 24) | ((UINT32)m_receiveBuffer[5] << 16) | ((UINT32)m_receiveBuffer[6] << 8) | (UINT32)m_receiveBuffer[7];
        printInfoMessage("SickScanCommonNw::findFrameInReceiveBuffer: Decoded payload length is " + ::toString(payloadlength) + " bytes.", m_beVerbose);
        if (payloadlength > (UINT32)MAX_SOPAS_FRAME_SIZE - frame_overhead)
        {
          printWarning("SickScanCommonNw::findFrameInReceiveBuffer: Frame too big. Frame discarded with length:" + ::toString(payloadlength) + ".");
          discardUntilNextStart(magic, sizeof(magic));
          continue;
        }
        UINT32 frameLen = payloadlength + frame_overhead;
        if (frameLen > m_numberOfBytesInReceiveBuffer)
        {
          printInfoMessage("SickScanCommonNw::findFrameInReceiveBuffer: Frame not complete yet. Waiting for the rest of it (" +
            ::toString(frameLen - m_numberOfBytesInReceiveBuffer) + " bytes missing).", m_beVerbose);
          return SopasEventMessage(); // frame not complete
        }
        // Test checksum of payload
        UINT8 temp_xor = 0;
        for (UINT32 j = header_len; j < frameLen - 1; j++)
          temp_xor ^= m_receiveBuffer[j];
        if (temp_xor != m_receiveBuffer[frameLen - 1])
        {
          printWarning("SickScanCommonNw::findFrameInReceiveBuffer: Wrong checksum, Frame discarded.");
          discardUntilNextStart(magic, sizeof(magic));
          continue;
        }
        return SopasEventMessage(m_receiveBuffer, CoLa_B, frameLen);
      }
      return SopasEventMessage();
    }

    // Return empty frame
    return SopasEventMessage();
  }


  /**
 * Read callback. Diese Funktion wird aufgerufen, sobald Daten auf der Schnittstelle
 * hereingekommen sind.
 */

  void SickScanCommonTcp::processFrame(rosTime timeStamp, SopasEventMessage &frame)
  {

    if (getProtocolType() == CoLa_A)
    {
      printInfoMessage(
          "SickScanCommonNw::processFrame: Calling processFrame_CoLa_A() with " + ::toString(frame.size()) + " bytes.",
          m_beVerbose);
      // processFrame_CoLa_A(frame);
    }
    else if (getProtocolType() == CoLa_B)
    {
      printInfoMessage(
          "SickScanCommonNw::processFrame: Calling processFrame_CoLa_B() with " + ::toString(frame.size()) + " bytes.",
          m_beVerbose);
      // processFrame_CoLa_B(frame);
    }

    // Push frame to recvQueue

    DatagramWithTimeStamp dataGramWidthTimeStamp(timeStamp, std::vector<unsigned char>(frame.getRawData(),
                                                                                       frame.getRawData() +
                                                                                       frame.size()));
    // recvQueue.push(std::vector<unsigned char>(frame.getRawData(), frame.getRawData() + frame.size()));
    recvQueue.push(dataGramWidthTimeStamp);
  }

  void SickScanCommonTcp::readCallbackFunction(UINT8 *buffer, UINT32 &numOfBytes)
  {
    rosTime rcvTimeStamp = rosTimeNow(); // stamp received datagram
    bool beVerboseHere = false;
    printInfoMessage(
        "SickScanCommonNw::readCallbackFunction(): Called with " + toString(numOfBytes) + " available bytes.",
        beVerboseHere);

    ScopedLock lock(&m_receiveDataMutex); // Mutex for access to the input buffer
    UINT32 remainingSpace = sizeof(m_receiveBuffer) - m_numberOfBytesInReceiveBuffer;
    UINT32 bytesToBeTransferred = numOfBytes;
    if (remainingSpace < numOfBytes)
    {
      bytesToBeTransferred = remainingSpace;
      // printWarning("SickScanCommonNw::readCallbackFunction(): Input buffer space is to small, transferring only " +
      //              ::toString(bytesToBeTransferred) + " of " + ::toString(numOfBytes) + " bytes.");
    }
    else
    {
      // printInfoMessage("SickScanCommonNw::readCallbackFunction(): Transferring " + ::toString(bytesToBeTransferred) +
      //                   " bytes from TCP to input buffer.", beVerboseHere);
    }

    if (bytesToBeTransferred > 0)
    {
      // Data can be transferred into our input buffer
      memcpy(&(m_receiveBuffer[m_numberOfBytesInReceiveBuffer]), buffer, bytesToBeTransferred);
      m_numberOfBytesInReceiveBuffer += bytesToBeTransferred;

      UINT32 size = 0;

      while (1)
      {
        // Now work on the input buffer until all received datasets are processed
        SopasEventMessage frame = findFrameInReceiveBuffer();

        size = frame.size();
        if (size == 0)
        {
          // Framesize = 0: There is no valid frame in the buffer. The buffer is either empty or the frame
          // is incomplete, so leave the loop
          printInfoMessage("SickScanCommonNw::readCallbackFunction(): No complete frame in input buffer, we are done.",
                           beVerboseHere);

          // Leave the loop
          break;
        }
        else
        {
          // A frame was found in the buffer, so process it now.
          printInfoMessage(
              "SickScanCommonNw::readCallbackFunction(): Processing a frame of length " + ::toString(frame.size()) +
              " bytes.", beVerboseHere);
          processFrame(rcvTimeStamp, frame);
          UINT32 bytesToMove = m_numberOfBytesInReceiveBuffer - size;
          memmove(&(m_receiveBuffer[0]), &(m_receiveBuffer[size]), bytesToMove); // payload+magic+length+s+checksum
          m_numberOfBytesInReceiveBuffer = bytesToMove;

        }
      }
    }
    else
    {
      // There was input data from the TCP interface, but our input buffer was unable to hold a single byte.
      // Either we have not read data from our buffer for a long time, or something has gone wrong. To re-sync,
      // we clear the input buffer here.
      m_numberOfBytesInReceiveBuffer = 0;
    }
  }

  /**
   * @brief Returns whether the TCP connection is in "listen-only" mode.
   * 
   * In listen-only mode, the scanner receives data but does not send any commands.
   * 
   * @return true if the scanner operates in listen-only mode, false otherwise.
   */
  bool SickScanCommonTcp::getListenOnlyMode() const
  {
    return m_listenOnlyMode; 
  }

  /**
    * @brief Enables or disables the "listen-only" mode.
    *
    * When set to true, the scanner will only listen for incoming data
    * without sending any commands or control messages.
    *
    * @param _listenOnlyMode Set to true to enable listen-only mode, false to disable it.
    */
  void SickScanCommonTcp::setListenOnlyMode(bool _listenOnlyMode)
  {
    this->m_listenOnlyMode = _listenOnlyMode; 
  }

  int SickScanCommonTcp::init_device()
  {
    int portInt;
    sscanf(port_.c_str(), "%d", &portInt);
    m_nw.init(hostname_, portInt, disconnectFunctionS, (void *) this);
    m_nw.setReadCallbackFunction(readCallbackFunctionS, (void *) this);
    if (this->getEmulSensor())
    {
      ROS_INFO("Sensor emulation is switched on - network traffic is switched off.");
    }
    else
    {
      if (!getListenOnlyMode())  
      {
        m_nw.connect();  // only connect, if listen only mode is  off 
      }
    }
    return ExitSuccess;
  }

  int SickScanCommonTcp::close_device()
  {
    if (rosOk())
    {
      ROS_WARN("Disconnecting TCP-Connection.");
    }
    else
    {
      ROS_INFO("Disconnecting TCP-Connection.");
    }
    m_nw.disconnect();
    return 0;
  }


  bool SickScanCommonTcp::stopScanData(bool force_immediate_shutdown)
  {
    int retval = stop_scanner(force_immediate_shutdown);
    return retval == ExitSuccess;
  }

  // void SickScanCommonTcp::handleRead(boost::system::error_code error, size_t bytes_transfered)
  // {
  //   ec_ = error;
  //   bytes_transfered_ += bytes_transfered;
  // }


  // void SickScanCommonTcp::checkDeadline()
  // {
  //   if (deadline_.expires_at() <= boost::asio::deadline_timer::traits_type::now())
  //   {
  //     // The reason the function is called is that the deadline expired. Close
  //     // the socket to return all IO operations and reset the deadline
  //     deadline_.expires_at(boost::posix_time::pos_infin);
  //   }

  //   // Nothing bad happened, go back to sleep
  //   deadline_.async_wait(boost::bind(&SickScanCommonTcp::checkDeadline, this));
  // }


  int SickScanCommonTcp::numberOfDatagramInInputFifo()
  {
    int ret = 0;
    ret = this->recvQueue.getNumberOfEntriesInQueue();
    return(ret);
  }

  int SickScanCommonTcp::readWithTimeout(size_t timeout_ms, char *buffer, int buffer_size, int *bytes_read, const std::vector<std::string>& datagram_keywords)
  {
    bool retVal = this->recvQueue.waitForIncomingObject(timeout_ms, datagram_keywords);
    if (retVal == false)
    {
      ROS_WARN("Timeout during waiting for new datagram");
      return ExitError;
    }
    DatagramWithTimeStamp datagramWithTimeStamp = this->recvQueue.pop(datagram_keywords);
    if(datagramWithTimeStamp.datagram.size() > buffer_size)
    {
      ROS_WARN_STREAM("Length of received datagram is " << datagramWithTimeStamp.datagram.size() << " byte, exceeds buffer size (" << buffer_size << " byte), datagram truncated");
      datagramWithTimeStamp.datagram.resize(buffer_size);
    }

    *bytes_read = datagramWithTimeStamp.datagram.size();
    memcpy(buffer, &(datagramWithTimeStamp.datagram[0]), datagramWithTimeStamp.datagram.size());
    return (ExitSuccess);
  }

  /**
   * Send a SOPAS command to the device and print out the response to the console.
   */
  int SickScanCommonTcp::sendSOPASCommand(const char *request, std::vector<unsigned char> *reply, int cmdLen, bool wait_for_reply)
  {
    int sLen = 0;
    int msgLen = 0;
    int preambelCnt = 0;
    bool cmdIsBinary = false;

    if (request != NULL)
    {
      sLen = cmdLen;
      preambelCnt = 0; // count 0x02 bytes to decide between ascii and binary command
      if (sLen >= 4)
      {
        for (int i = 0; i < 4; i++)
        {
          if (request[i] == 0x02)
          {
            preambelCnt++;
          }
        }
      }

      if (preambelCnt < 4)
      {
        cmdIsBinary = false;
      }
      else
      {
        cmdIsBinary = true;
      }
      if (cmdIsBinary == false)
      {
        msgLen = strlen(request);
      }
      else
      {
        int dataLen = 0;
        for (int i = 4; i < 8; i++)
        {
          dataLen |= ((unsigned char) request[i] << (7 - i) * 8);
        }
        msgLen = 8 + dataLen + 1; // 8 Msg. Header + Packet + CRC
      }
      if (getEmulSensor())
      {
        emulateReply((UINT8 *) request, msgLen, reply);
      }
      else
      {
        bool debugBinCmd = false;
        if (debugBinCmd)
        {
          printf("=== START HEX DUMP ===\n");
          for (int i = 0; i < msgLen; i++)
          {
            unsigned char *ptr = (UINT8 *) request;
            printf("%02x ", ptr[i]);
          }
          printf("\n=== END HEX DUMP ===\n");
        }
        if (!m_nw.sendCommandBuffer((UINT8 *) request, msgLen))
        {
          ROS_ERROR("## ERROR in sendSOPASCommand(): sendCommandBuffer failed");
          return ExitError;
        }
      }
    }
    if(!wait_for_reply)
    {
      return ExitSuccess;
    }

    // Set timeout in 5 seconds
    const int BUF_SIZE = 65536;
    char buffer[BUF_SIZE];
    int bytes_read;
    // !!!
    if (getEmulSensor())
    {

    }
    else
    {
      std::vector<std::string> response_keywords = { sick_scan_xd::SickScanMessages::getSopasCmdKeyword((uint8_t*)request, msgLen) }; 
      if (readWithTimeout(getReadTimeOutInMs(), buffer, BUF_SIZE, &bytes_read, response_keywords) == ExitError)
      {
          ROS_WARN_STREAM("sendSOPASCommand: no full reply available for read after " << getReadTimeOutInMs() << " ms");
#ifdef USE_DIAGNOSTIC_UPDATER
          if(diagnostics_ && rosOk())
            diagnostics_->broadcast(getDiagnosticErrorCode(),
                               "sendSOPASCommand: no full reply available for read after timeout.");
#endif
        setDiagnosticStatus(SICK_DIAGNOSTIC_STATUS_ERROR, "SOPAS timeout");
        return ExitError;
      }


      if (reply)
      {
        reply->resize(bytes_read);

        std::copy(buffer, buffer + bytes_read, &(*reply)[0]);
      }
    }
    return ExitSuccess;
  }


  int SickScanCommonTcp::get_datagram(rosNodePtr nh, rosTime &recvTimeStamp, unsigned char *receiveBuffer, int bufferSize,
                                      int *actual_length, bool isBinaryProtocol, int *numberOfRemainingFifoEntries, const std::vector<std::string>& datagram_keywords)
  {
    if (NULL != numberOfRemainingFifoEntries)
    {
      *numberOfRemainingFifoEntries = 0;
    }
    this->setReplyMode(1);

    if (this->getEmulSensor())
    {
      // boost::this_thread::sleep(boost::posix_time::milliseconds(waitingTimeInMs));
      rosTime timeStamp = rosTimeNow();
      uint32_t nanoSec = nsec(timeStamp);
      double waitTime10Hz = 10.0 * (double) nanoSec / 1E9;  // 10th of sec. [0..10[

      uint32_t waitTime = (int) waitTime10Hz; // round down

      double waitTimeUntilNextTime10Hz = 1 / 10.0 * (1.0 - (waitTime10Hz - waitTime));

      rosSleep(waitTimeUntilNextTime10Hz);

      SickScanRadarSingleton *radar = SickScanRadarSingleton::getInstance(nh);
      radar->setEmulation(true);
      radar->simulateAsciiDatagram(receiveBuffer, actual_length);
      recvTimeStamp = rosTimeNow();
    }
    else
    {
      const int maxWaitInMs = getReadTimeOutInMs();
      std::vector<unsigned char> dataBuffer;
#if 1 // prepared for reconnect
      bool retVal = this->recvQueue.waitForIncomingObject(maxWaitInMs, datagram_keywords);
      if (retVal == false)
      {
        ROS_WARN("Timeout during waiting for new datagram");
        return ExitError;
      }
      else
      {
        // Look into receiving queue for new Datagrams
        //
        //
        DatagramWithTimeStamp datagramWithTimeStamp = this->recvQueue.pop(datagram_keywords);
        if (NULL != numberOfRemainingFifoEntries)
        {
          *numberOfRemainingFifoEntries = this->recvQueue.getNumberOfEntriesInQueue();
        }
        recvTimeStamp = datagramWithTimeStamp.timeStamp;
        dataBuffer = datagramWithTimeStamp.datagram;

      }
#endif
      // dataBuffer = this->recvQueue.pop();
      if (dataBuffer.empty() || bufferSize <= 0 || dataBuffer.size() > (size_t)bufferSize)
      {
        ROS_WARN_STREAM("SickScanCommonTcp::get_datagram(): " << dataBuffer.size() << " byte datagram does not fit into " << bufferSize << " byte buffer, datagram discarded");
        *actual_length = 0;
        return ExitSuccess;
      }
      memcpy(receiveBuffer, dataBuffer.data(), dataBuffer.size());
      *actual_length = (int)dataBuffer.size();
    }

    return ExitSuccess;
  }

} /* namespace sick_scan_xd */
