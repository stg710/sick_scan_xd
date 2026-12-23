//
// Tcp.cpp
//
// TCP-Client.
//

#include "sick_scan/tcp/tcp.hpp"
#include "sick_scan/tcp/errorhandler.hpp"
#include "sick_scan/tcp/toolbox.hpp"
#include "sick_scan/tcp/wsa_init.hpp"
#include <stdio.h>      // for sprintf()

#ifdef _MSC_VER
#include <WinSock2.h>
#include <ws2tcpip.h>   // for getaddrinfo()
#else
#include <sys/socket.h> // for socket(), bind(), and connect()
#include <arpa/inet.h>  // for sockaddr_in and inet_ntoa()
#endif
#include <string.h>     // for memset()
#include <netdb.h>      // for getaddrinfo()
#include <iostream>     // for cout
#ifndef _MSC_VER
#include <sys/poll.h>
#include <poll.h>
#endif

Tcp::Tcp()
{
	m_beVerbose = false;
	m_connectionSocket = -1;
	
	m_readThread = 0; // m_readThread.m_threadShouldRun = false;
	
	m_longStringWarningPrinted = false;
	m_disconnectFunction = NULL;
	m_disconnectFunctionObjPtr = NULL;
	m_readFunction = NULL;
	m_readFunctionObjPtr = NULL;

    m_last_tcp_msg_received_nsec = 0; // no message received
}

//
// Destructor.
//
Tcp::~Tcp(void)
{
	close();
}


//
// Writes a number of bytes to the interface.
//
// This call blocks until all bytes have been written.
//
bool Tcp::write(UINT8* buffer, UINT32 numberOfBytes)
{
	// Is the connection open?
	if (isOpen() == false)
	{
		ROS_ERROR("Tcp::write: Connection is not open");
		return false;
	}
	INT32 bytesSent;
	bool result;
#ifdef _MSC_VER
	SOCKET* socketPtr = &m_connectionSocket;
	bytesSent = ::send(*socketPtr, (const char*)buffer, numberOfBytes, 0);
#else
	INT32* socketPtr = &m_connectionSocket;
	// MSG_NOSIGNAL: report a connection closed by the scanner as error instead of terminating the process by SIGPIPE
	bytesSent = ::send(*socketPtr, buffer, numberOfBytes, MSG_NOSIGNAL);
#endif	
	// Send data to the socket
	if (bytesSent != (INT32)numberOfBytes)
	{
		printWarning("Tcp::write: Failed to send data to socket.");
		result = false;
	}
	else
	{
		printInfoMessage("Tcp::write: Sent " + toString(numberOfBytes) + " bytes to client.", m_beVerbose);
		result = true;
	}

	return result;
}


//
// Sets the function that is called on a disconnect event.
//
void Tcp::setDisconnectCallbackFunction(DisconnectFunction discFunction, void* obj)
{
	m_disconnectFunction = discFunction;
	m_disconnectFunctionObjPtr = obj;
}



/**
 * True = open
 *
 * -- We are the client and connected to a server --
 */
bool Tcp::isOpen()
{
	if (m_connectionSocket >= 0)
	{
//		printInfoMessage("Tcp::isOpen: Reporting open connection.", m_beVerbose);
		return true;
	}

//	printInfoMessage("Tcp::isOpen: Reporting no connection.", m_beVerbose);
	return false;
}

//
// Sets the read callback function.
//
void Tcp::setReadCallbackFunction(Tcp::ReadFunction readFunction, void* obj)
{
	m_readFunction = readFunction;
	m_readFunctionObjPtr = obj;
}

//
// Alternative open function.
//
bool Tcp::open(UINT32 ipAddress, UINT16 port,  bool enableVerboseDebugOutput)
{
	std::string ipAdrStr;
	
	ipAdrStr = ipAdrToString(ipAddress);
				
	bool result = open(ipAdrStr, port, enableVerboseDebugOutput);
	
	return result;
}


//
// Opens the connection.
//
// -- We are the client and connect e.g. to a scanner --
//
bool Tcp::open(std::string ipAddress, UINT16 port, bool enableVerboseDebugOutput)
{
	INT32 result;
	m_beVerbose = enableVerboseDebugOutput;
    m_last_tcp_msg_received_nsec = 0; // no message received
//	printInfoMessage("Tcp::open: Setting up input buffer with size=" + convertValueToString(requiredInputBufferSize) + " bytes.", m_beVerbose);
//	m_inBuffer.init(requiredInputBufferSize, m_beVerbose);
	
	printInfoMessage("Tcp::open: Opening connection.", m_beVerbose);
	wsa_init();

	// Create the socket
	m_connectionSocket = -1;	// No connection
	{
		ScopedLock lock(&m_socketMutex);		// Lock the mutex
		m_connectionSocket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
	}
	if (m_connectionSocket  < 0)
	{
        ROS_ERROR("Tcp::open: socket() failed, aborting.");
		return false;
	}

	// Setting a timeout on the TCP connection (fix issue #424 picoScan recovery)
	struct timeval timeout;
	timeout.tv_sec = 2; // Set timeout seconds
	timeout.tv_usec = 0; // Set timeout microseconds
	if (setsockopt(m_connectionSocket, SOL_SOCKET, SO_SNDTIMEO, (const char*)&timeout, sizeof(timeout)) < 0) 
	{
		ROS_ERROR("Tcp::open: setsockopt failed to set timeout, aborting.");
		close();
		return false;
	}

	// The socket exists. Now open the connection.
	ROS_INFO_STREAM("sick_scan_xd: Tcp::open: connecting to " << ipAddress << ":"  << port << " ...");
	printInfoMessage("Tcp::open: Connecting. Target address is " + ipAddress + ":" + toString(port) + ".", m_beVerbose);
	
	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));     		// Zero out structure
	addr.sin_family = AF_INET;
	// Resolve the IPv4 address (thread-safe, unlike gethostbyname)
	struct addrinfo hints;
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	struct addrinfo* resolved = 0;
	if (getaddrinfo(ipAddress.c_str(), NULL, &hints, &resolved) == 0 && resolved != 0
		&& resolved->ai_family == AF_INET && resolved->ai_addr != 0 && (size_t)resolved->ai_addrlen >= sizeof(struct sockaddr_in))
	{
		struct sockaddr_in resolved_addr;
		memcpy(&resolved_addr, resolved->ai_addr, sizeof(resolved_addr));
		addr.sin_addr = resolved_addr.sin_addr;
	}
	else
	{
		addr.sin_addr.s_addr = inet_addr(ipAddress.c_str());
	}
	if (resolved != 0)
	{
		freeaddrinfo(resolved);
	}
	addr.sin_port = htons(port);				// Host-2-Network byte order
#ifdef _MSC_VER
	result = connect(m_connectionSocket, (SOCKADDR*)(&addr), sizeof(addr));
#else
	result = connect(m_connectionSocket, (sockaddr*)(&addr), sizeof(addr));
#endif
	if (result < 0)
	{
		// The connection attempt failed
		std::string text = "Tcp::open: Failed to open TCP connection to " + ipAddress + ":" + toString(port) + ", aborting.";
#ifdef _MSC_VER
		char msgbuf[256] = "";
		int err = WSAGetLastError();
		FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, err, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),	msgbuf,	sizeof(msgbuf), NULL);
		text = text + " Connect error " + toString(WSAGetLastError()) + std::string(msgbuf);
#endif
		ROS_ERROR_STREAM("" << text);
		close(); // close socket
		return false;
	}

	printInfoMessage("Tcp::open: Connection established. Now starting read thread.", m_beVerbose);

	// Start the receive thread
	m_readThread = new SickThread<Tcp, &Tcp::readThreadFunction>("TcpRecvThread");
	m_readThread->run(this);
	
	ROS_INFO_STREAM("sick_scan_xd Tcp::open: connected to " << ipAddress << ":"  << port);
	printInfoMessage("Tcp::open: Done, leaving now.", m_beVerbose);

	return true;
}


//
// Read thread (main function).
//
void Tcp::readThreadFunction(bool& endThread, UINT16& waitTimeMs)
{
	INT32 result;

	result = readInputData();

	if (result < 0)
	{
		// The connection was closed
		if (m_readThread && m_readThread->m_threadShouldRun == true)
		{
			// We should still be running!
			printInfoMessage("Tcp::readThreadMain: Connection is lost! Read thread terminates now.", m_beVerbose);
			endThread = true; // interrupt thread
		}
		waitTimeMs = 0;
	}
	else if (result == 0)
	{
		// Nothing received. Sleep and continue.
		waitTimeMs = 1;
	}
	else
	{
		// Data received, so do not sleep
		waitTimeMs = 0;
	}
}

//
// Read some data from the TCP connection.
//
INT32 Tcp::readInputData()
{
	// Prepare the input buffer
	const UINT16 max_length = 8192;
	UINT8 inBuffer[max_length];
	INT32 recvMsgSize = 0;

	// Is the connection open?
	if (isOpen() == false)
	{
    if (rosOk())
  		ROS_ERROR("Tcp::readInputData: Connection is not open, aborting!");
		else
  		ROS_INFO("Tcp::readInputData: Connection is not open, aborting");
		return -1;
	}
		
	// Read some data, if any
#ifdef _MSC_VER
	recvMsgSize = recv(m_connectionSocket, (char *)inBuffer, max_length, 0);
#else
	{
		int ret = -1;
		do {
			struct pollfd fd;

			fd.fd = m_connectionSocket; // your socket handler
			fd.events = POLLIN;
			ret = poll(&fd, 1, 1000); // 1 second for timeout
			switch (ret) {
				case -1:
					// Error
					break;
				case 0:
					// Timeout
					break;
				default:
					recvMsgSize = recv(m_connectionSocket, inBuffer, max_length, 0);
					break;
			}
			if (!m_readThread || m_readThread->m_threadShouldRun == false)
			{
				recvMsgSize = 0;
				break;
			}
		} while (ret == 0);
	}
#endif
	if (recvMsgSize < 0)
	{
    if (rosOk())
  		ROS_ERROR("Tcp::readInputData: Failed to read data from socket, aborting!");
		else
  		ROS_INFO("Tcp::readInputData: Failed to read data from socket, aborting!");
		ScopedLock lock(&m_socketMutex);
		closeSocket(); // otherwise the driver can terminate with broken pipe in next call to Tcp::write()
	}
	else if (recvMsgSize > 0)
	{
		printInfoMessage("Tcp::readInputData: Read " + toString(recvMsgSize) + " bytes from the connection.", m_beVerbose);
		
		// If a callback function is set, call it with the
		// received data.
		if (m_readFunction != NULL)
		{
			// Pass the data to the callback function
			UINT32 length_uint32 = (UINT32)recvMsgSize;
			m_readFunction(m_readFunctionObjPtr, inBuffer, length_uint32);
		}
		else
		{
			// No callback function is set, so store the data in the
			// local buffer.
			for (INT32 i = 0; i < recvMsgSize; i++)
			{
				m_rxBuffer.push_back(inBuffer[i]);
			}
		}
	    m_last_tcp_msg_received_nsec = rosNanosecTimestampNow(); // timestamp in nanoseconds of the last received tcp message (or 0 if no message received)
		
	}
	else if (recvMsgSize == 0)
	{
		// Connection closed
    if (rosOk())
  		ROS_ERROR("Tcp::readInputData: Read 0 bytes, connection is lost!");
		else
  		ROS_INFO("Tcp::readInputData: Read 0 bytes, connection is lost");
		
		// Notify?
		if (m_disconnectFunction != NULL)
		{
			m_disconnectFunction(m_disconnectFunctionObjPtr);
		}
		
		// Lock the mutex
		ScopedLock lock(&m_socketMutex);
		closeSocket(); // otherwise the driver can terminate with broken pipe in next call to Tcp::write()
		// m_connectionSocket = -1;	// No longer connected
	}
	
	return recvMsgSize;
}


//
// Close an open connection, if any, and stops the read thread (if running)
//
void Tcp::close()
{
	printInfoMessage("Tcp::close: Closing Tcp connection.", m_beVerbose);

	// Signal the read thread to stop
	if(m_readThread)
		m_readThread->m_threadShouldRun = false;
	// Close TCP socket
	if (isOpen() == true)
	{
		closeSocket();
	}
	else
	{
		printInfoMessage("Tcp::close: Nothing to do - no open connection? Aborting.", m_beVerbose);
	}
    // Stop the thread
	if(m_readThread)
		stopReadThread();
	m_last_tcp_msg_received_nsec = 0; // no message received

	printInfoMessage("Tcp::close: Done - Connection is now closed.", m_beVerbose);
}

/**
 * Closes the tcp connection (if it's currently open)
 */
void Tcp::closeSocket()
{
	// Close TCP socket
	if (isOpen() == true)
	{
		// Close the connection
#ifdef _MSC_VER
		::shutdown(m_connectionSocket, SD_BOTH);
		closesocket(m_connectionSocket);  // might be correct for Linux as well
#else
		::shutdown(m_connectionSocket, SHUT_RDWR);
		::close(m_connectionSocket);
#endif
		m_connectionSocket = -1;	// No longer connected
	}
}

/**
 * Stops the read thread.
 */
void Tcp::stopReadThread()
{
	if(m_readThread)
	{
		printInfoMessage("Tcp::stopReadThread: Stopping thread.", m_beVerbose);
		
		m_readThread->m_threadShouldRun = false;
		m_readThread->join();
		delete m_readThread;
		m_readThread = 0;
		printInfoMessage("Tcp::stopReadThread: Done - Read thread is now closed.", m_beVerbose);
	}
}



/**
 * Returns the number of bytes available for reading.
 *
 * Return: number of bytes in the read buffer.
 */
UINT32 Tcp::getNumReadableBytes()
{
	return (UINT32)m_rxBuffer.size();
}


//
// Read function.
//
// 0..bufferLen bytes are returned.
// Return value is the number of returned bytes.
//
// DEPRECATED. Use the callback mechanism instead!
//
UINT32 Tcp::read(UINT8* buffer, UINT32 bufferLen)
{
	UINT32 bytesRead = 0;
	
	while ((getNumReadableBytes() > 0) && (bufferLen > bytesRead))
	{
		buffer[bytesRead] = m_rxBuffer.front();
		m_rxBuffer.pop_front();
		bytesRead += 1;	// m_inBuffer.read(buffer, bufferLen);
	}
	
	return bytesRead;
}


/**
 * Reads a string up to the delimiter.
 *
 * ** DO NOT INTERMIX WITH CALLS TO READ() **
 */
std::string Tcp::readString(UINT8 delimiter)
{
	UINT8 c = delimiter;
	std::string outString;
	const UINT16 maxStringLength = 8192;

	// Fill the string
	while (m_rxBuffer.size() > 0)
	{
		// There is still data in the buffer
		c = m_rxBuffer.front();
		m_rxBuffer.pop_front();
		if (c == delimiter)
		{
			// Delimiter found, done
			outString = m_rxString;
			m_rxString.clear();
			break;
		}
		m_rxString += c;
	}

	// Output overflow?
	if (m_rxString.length() > maxStringLength)
	{
		if (m_longStringWarningPrinted == false)
		{
			// The long version
			printWarning("Receive-String has excessive length (" + toString(m_rxString.length()) +" bytes). Clearing string. On serial devices, incorrect bitrate settings may cause this behaviour.");
			m_longStringWarningPrinted = true;
		}
		else
		{
			// The short version
			printWarning("Receive-String has excessive length (" + toString(m_rxString.length()) +" bytes). Clearing string.");
		}
		m_rxString.clear();
	}

	// Text message
	if ((m_beVerbose == true) && (outString.length() > 0))
	{
		printInfoMessage("Tcp::readString: Returning string: " + outString, true);
	}

	return outString;
}


