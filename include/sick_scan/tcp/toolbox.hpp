#include "sick_scan/sick_scan_base.h" /* Base definitions included in all header files, added by add_sick_scan_base_header.py. Do not edit this line. */
/**
 * Toolbox. Some useful functions.
 *
 */
#ifndef TOOLBOX_HPP
#define TOOLBOX_HPP

#include <stdio.h>      /* for printf() and fprintf() */
#ifdef _MSC_VER
#include <winsock2.h>
#else
#include <sys/socket.h> /* for socket(), bind(), and connect() */
#include <arpa/inet.h>  /* for sockaddr_in and inet_ntoa() */
#endif
#include <stdlib.h>     /* for atoi() and exit() */
#include <string.h>     /* for memset() */
#include "sick_scan/tcp/BasicDatatypes.hpp"	// for PI

// Converts a hex character to its numeric value.
int hexCharToValue(char c);

// Converts a value (0-15) to a hex character.
char convertNibbleToHexChar(int value, bool useLowerCaseLetters = false);

// Converts a byte (0-255) to a hex string 00-FF
void convertUINT8toHexString(UINT8 byte, char* buffer);

// Converts 3 byte values (RGB) to a char string
void convertRGBtoHexString(UINT8 r, UINT8 g, UINT8 b, char* buffer);

// Normalizes the angle to the range ]PI..-PI]
double makeAngleValid(double angle);

// Converts an IP address (IPv4) and port to a string
std::string ipTargetToString(UINT32 ipAddress, UINT16 port);
// Converts an IP address (IPv4) without port to a string
std::string ipAdrToString(UINT32 ipAddress);

// Splits a string (IP address (IPv4) and port) into its parts.
// The port remains unchanged if the string does not contain one.
void stringToIpTarget(std::string ipAdrStr, UINT32& ipAddress, UINT16& port);

// Converts an integer to a hex string
std::string toHexString(UINT32 val);
std::string toHexString(UINT16 val);
std::string toHexString(UINT8 val);
std::string toHexStringNbble(UINT8 val);

// Converts an integer to a string
std::string toString(UINT32 val);
std::string toString(INT32 val);
#if INTPTR_MAX != INT32_MAX
std::string toString(size_t val);
#endif

// Converts a floating point number to a string
std::string toString(double val, int digits_after_decimal_point);
std::string doubleToString(double val, int digits_after_decimal_point);
std::string doubleToString(double val, int digits_before_decimal_point, int digits_after_decimal_point);

// Converts a length in [m] to a string with feet and inches. Intended for text output.
std::string convertMeterToFeetAndInch(double m);

// Converts a string to a number
UINT16 fromString(const std::string& text);

// Converts a string to lower case
std::string toLower(const std::string& text);

//
// Write a binary trace output, e.g. of buffer contents.
// Can be used for debugging.
//
void traceBuffer(std::string headerText, BYTE* buffer, UINT32 len);

//
// Access functions for binary data in buffers (big endian format)
//
UINT32 memread_UINT32(BYTE*& buffer);
UINT16 memread_UINT16(BYTE*& buffer);
UINT8 memread_UINT8(BYTE*& buffer);
INT32 memread_INT32(BYTE*& buffer);
INT16 memread_INT16(BYTE*& buffer);
float memread_float(BYTE*& buffer);
std::string memread_string(BYTE*& buffer, UINT16 length);

void memwrite_float(BYTE*& buffer, float value);
void memwrite_INT32(BYTE*& buffer, INT32 value);
void memwrite_UINT32(BYTE*& buffer, UINT32 value);
void memwrite_INT16(BYTE*& buffer, INT16 value);
void memwrite_UINT16(BYTE*& buffer, UINT16 value);
void memwrite_INT8(BYTE*& buffer, INT8 value);
void memwrite_UINT8(BYTE*& buffer, UINT8 value);
void memwrite_string(BYTE*& buffer, std::string text);

#endif // TOOLBOX_HPP
