#include "sick_scan/sick_scan_base.h" /* Base definitions included in all header files, added by add_sick_scan_base_header.py. Do not edit this line. */

#ifndef SICK_SCAN_SICK_SCAN_COMMON_NW_H
#define SICK_SCAN_SICK_SCAN_COMMON_NW_H

#include "sick_scan/tcp/BasicDatatypes.hpp"
#include "sick_scan/tcp/tcp.hpp"
#include <map>  // for std::map

//
// SickScanCommonNw.cpp
//
//  Created on: 18.07.2011
//      Author: sick
//
#include "sick_scan/tcp/tcp.hpp"
#include "sick_scan/tcp/errorhandler.hpp"
#include "sick_scan/tcp/toolbox.hpp"
#include "sick_scan/tcp/Mutex.hpp"


#include <string>

class SopasEventMessage;


enum SopasProtocol
{
  CoLa_A, ///< Command Language ASCI
  CoLa_B,  ///< Command Language binary
  CoLa_Unknown  ///< Unknown Command Language
};


class SickScanCommonNw
{
public:


  SickScanCommonNw();

  ~SickScanCommonNw();

  bool init(std::string ipAddress,
            unsigned short portNumber,
            Tcp::DisconnectFunction disconnectFunction,
            void *obj);

  bool setReadCallbackFunction(Tcp::ReadFunction readFunction,
                               void *obj);

  /// Connects to a sensor via tcp and reads the device name.
  bool connect();

  /// Returns true if the tcp connection is established.
  bool isConnected();

  /** \brief Closes the connection to the LMS. This is the opposite of init().
   *
   * Switches this device from the CONNECTED state back in the
   * CONSTRUCTED state.
   *
   * \return True if the device is now in the CONSTRUCTED state
   */
  bool disconnect();

  bool sendCommandBuffer(UINT8 *buffer, UINT16 len);

  // Returns a timestamp in nanoseconds of the last received tcp message (or 0 if no message received)
	uint64_t getNanosecTimestampLastTcpMessageReceived(void);

private:
  // TCP
  bool openTcpConnection();

  void closeTcpConnection();

  bool m_beVerbose;


  // TCP
  Tcp m_tcp;
  std::string m_ipAddress;
  UINT16 m_portNumber = 0;

protected:
  enum State
  {
    /// Object has been constructed. Use init() to go into CONNECTED state.
    CONSTRUCTED
    /// Object is now connected. Use run() to go into RUNNING
    /// state, or disconnect() to go back into CONSTRUCTED state.
    ,
    CONNECTED
    /// Object is connected and emitting data. Use stop() to go back into CONNECTED,
    /// or disconnect() to go back into CONSTRUCTED state.
    //		, RUNNING
  };

  State m_state;
};

/// Class that represents a message that was sent by a sensor. (Event message)
class SopasEventMessage
{
public:
  /// Default constructor
  SopasEventMessage();

  /// Destructor
  ~SopasEventMessage()
  {}

  /**
   * @brief Constructor. This class will only store a pointer to the byte buffer. It will not deallocate the
   *        memory. Please make sure that the buffer is not deallocated while you are working with this class.
   * @param buffer byte buffer with the message (Sopas frame)
   * @param protocol type of protocol (Cola-A, Cola-B)
   * @param frameLength length of the frame
   */
  SopasEventMessage(BYTE *buffer, SopasProtocol protocol, UINT32 frameLength);

  SopasProtocol getProtocolType() const
  {
    return m_protocol;
  }


  UINT32 size() const
  {
    return m_frameLength;
  }

  BYTE *getRawData();

  bool isValid() const
  { return (m_buffer != NULL); }

private:
  BYTE *m_buffer;
  SopasProtocol m_protocol;
  UINT32 m_frameLength;
};

#endif //SICK_SCAN_SICK_SCAN_COMMON_NW_H
