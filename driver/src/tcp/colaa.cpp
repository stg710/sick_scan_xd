/**
* \file
* \brief ASCII-Handling of SOPAS-messages
 */
//
// colaa.cpp
//
// (c) 2011 SICK AG, Hamburg, Germany
//#define _CRT_SECURE_NO_WARNINGS

#include "sick_scan/tcp/colaa.hpp"
#include <cstring>
#include <cassert>
#include <stdexcept>
#include "sick_scan/tcp/toolbox.hpp"	// for "toString"
#include "sick_scan/tcp/errorhandler.hpp"
#include <stdlib.h>
#include <limits>
// #include "Trace.hpp"

namespace colaa
{

//
// Converts an ASCII character (= hex nibble or digit) to its numeric value.
//
UINT16 getValueOfChar(UINT8 c)
{
	UINT16 value = 0;

	if ((c >= '0') && (c <= '9'))
	{
		value = c - '0';
	}
	else if ((c >= 'A') && (c <= 'F'))
	{
		value = 10 + c - 'A';
	}
	else
	{
		// Not a hex digit
		throw std::out_of_range("Unknown character where 0..9 or A..F was expected: '" + std::string(c, 1) + "'");
	}

	return value;
}

//
// Converts a hex nibble (0..F) to ASCII.
//
// Return value: UINT8 (= Char)
//
UINT8 nibbleToAscii(UINT8 value)
{
	UINT8 c;

	if (value > 0x0f)
	{
		throw std::out_of_range("Tried to convert value > 0x0f into hex-nibble: " + toString((INT16)value));
	}

	if (value < 10)
	{
		c = ('0' + value);
	}
	else
	{
		c = ('A' + (value - 10));
	}

	return c;
}


/**
 * Creates the command string to send, including the "23 frame" (STX = 0x02, ETX = 0x03).
 * The string is created in CoLa-A format and stored in the buffer.
 * sendBuffer = destination buffer for the created data
 * cmdBuffer = source buffer with the command data, without the 23 frame
 * len = pointer to the length of cmdBuffer; on return the length of sendBuffer.
 */
void addFrameToBuffer(UINT8* sendBuffer, UINT8* cmdBuffer, UINT16* len)
{
	UINT16 pos = 0;

	// Start with the 23 frame header
	sendBuffer[pos++] = 0x02;
	sendBuffer[pos++] = 's';

	// Now the command
	memcpy(&(sendBuffer[pos]), cmdBuffer, *len);
	pos += *len;

//	for (UINT16 i = 0; i<(*len); i++)
//	{
//		sendBuffer[pos++] = cmdBuffer[i];
//	}

	// Close the 23 frame
	sendBuffer[pos++] = 0x03;

	// Done
	*len = pos;
}
/**
 * Writes the UINT8 value to the buffer as an ASCII hex string.
 * 1 to 2 bytes are written.
 *
 * Return value: #Bytes
 */
UINT16 addUINT8ToBuffer(UINT8* buffer, UINT8 value)
{
	UINT16 len;

	len = addUINT32ToBuffer(buffer, (UINT32)value);

	return len;
}
/**
 * Writes the UINT16 value to the buffer as an ASCII hex string.
 * 1 to 4 bytes (the 4 nibbles) are written.
 *
 * Return value: #Bytes
 */
UINT16 addUINT16ToBuffer(UINT8* buffer, UINT16 value)
{
	UINT16 len;

	len = addUINT32ToBuffer(buffer, (UINT32)value);

	return len;
}

/**
 * Writes an INT8 value to the buffer (as text).
 *
 * Return value: length of the added string
 */
UINT16 addINT8ToBuffer(UINT8* buffer, INT8 value)
{
	UINT16 stellenwert;
	UINT8 c;
	UINT16 pos = 0;
	bool firstZero = true;

	// Vorzeichen
	if (value < 0)
	{
		buffer[pos++] = '-';
		value *= -1;
	}
	else
	{
		buffer[pos++] = '+';
	}

	// Decimal conversion
	stellenwert = 100;

	while (stellenwert > 0)
	{
		c = value / stellenwert;
		if ((c != 0) || (firstZero == false) || (stellenwert == 1))
		{
			// Write the digit
			buffer[pos++] = ('0' + c);
		}
		if (c != 0)
		{
			// Value != 0, i.e. write every 0 from now on
			firstZero = false;
		}
		value -= c * stellenwert;
		stellenwert /= 10;
	}

	return pos;
}
/**
 * Writes an INT32 value to the buffer (as text).
 * The value is written as a hex value.
 *
 * Return value: length of the added string
 */
UINT16 addINT32ToBuffer(UINT8* buffer, INT32 value)
{
	UINT32 uValue = (UINT32)value;

	UINT16 pos = addUINT32ToBuffer(buffer, uValue);

	return pos;
}

/**
 * Writes the UINT32 value to the buffer as an ASCII hex string.
 * 1 to 8 bytes are written, depending on the value.
 *
 * Return value: #Bytes
 */
UINT16 addUINT32ToBuffer(UINT8* buffer, UINT32 value)
{
	// Loop over all nibbles
	bool firstZero = true;
	UINT16 pos = 0;
	UINT8 nibble;

	for (INT16 i = 7; i >= 0; i -= 1)
	{
		nibble = (value >> (i * 4)) & 0x0F;
		if ((nibble != 0) || (firstZero == false) || (i == 0))
		{
			buffer[pos++] = nibbleToAscii(nibble);
			firstZero = false;
		}
	}

	return pos;
}
/**
 * Copies the text into the buffer.
 *
 * Return: number of inserted characters.
 */
UINT16 addStringToBuffer(UINT8* buffer, const std::string& text)
{
	UINT16 len = (UINT16)text.length();

	// Copy the string
	strcpy ((char*)buffer, text.c_str());

	return len;
}

UINT16 detail::writeToBuffer(BYTE* buffer, double value)
{
	std::string tmp(toString(value, 6));
	printWarning("detail::writeToBuffer: Warning - Writing of floating-point values has not been cross-checked in Cola-A format!");
	return addStringToBuffer(buffer, tmp);
}

/**
 * Extracts the next string token. It ends at the next
 * space; leading spaces are removed.
 * The token is removed from the original string.
 */
std::string getNextStringToken(std::string* rxData)
{
	typedef std::string::size_type size_type;

	// Find the token
	size_type tokenStart = rxData->find_first_not_of(' ');	// Remove leading spaces
	size_type tokenEnd = rxData->find(' ', tokenStart);		// Find the next space
	size_type tokenLength = tokenEnd - tokenStart;

	// Cut out the token
	std::string token = rxData->substr(tokenStart, tokenLength);

	// Shorten the input string
	*rxData = rxData->substr(tokenEnd + 1);

	// Return the token
	return token;
}


/**
 * Extracts the next string token. It ends at the next
 * space; leading spaces are removed.
 * The original buffer is not modified.
 */
std::string getNextStringToken(UINT8* rxData)
{
//	typedef std::string::size_type size_type;
	
	UINT16 pos = 0;
	std::string token;
	
	// Remove leading spaces
	while (rxData[pos] != 0x00)
	{
		if (rxData[pos] != ' ')
		{
			break;
		}
		pos++;
	}
	
	// Found something valid?
	if (rxData[pos] != 0x00)
	{
		// start points to something valid.
		// Continue until the end is reached.
		while ((rxData[pos] != 0x00) && (rxData[pos] != ' '))
		{
			token += rxData[pos];
			pos++;
		}
	}

	// Return the token
	return token;
}


bool GetNibble(unsigned char data, unsigned char& rNibble)
{
	rNibble = 0;
	bool validHexData = true;
	if ((data >= '0') && (data <= '9'))
	{
		rNibble = (unsigned char)(data - '0');
	}
	else if ((data >= 'A') && (data <= 'F'))
	{
		rNibble = (unsigned char)(data - 'A' + 10);
	}
	else if ((data >= 'a') && (data <= 'f'))
	{
		rNibble = (unsigned char)(data - 'a' + 10);
	}
	else
	{
		validHexData = false;
	}
	return validHexData;
}

/**
 * Reads a real number from the receive buffer.
 * Returns NaN in case of an error.
 */
double decodeReal(std::string* rxData)
{
	double value = std::numeric_limits<double>::quiet_NaN();
	std::string text = colaa::getNextStringToken(rxData);
	if (text.empty() == false)
	{
		// Check representation
		if ((text[0] == '+') || (text[0] == '-'))
		{
			// ASCII
			value = atof(text.c_str());
		}
		else
		{
			// HEX
			// This simple conversion works only for fixed size!
			union
			{
				float f;
				unsigned char c[4];
			} converter;
			memset(&converter, 0, sizeof(converter));

			if (text.length() == 8)
			{
				int hexIndex = 0;
				int shift = 0;
				bool success = true;
				for (int i = 7; i >= 0; --i)
				{
					unsigned char nibble;
					success &= GetNibble(text[i], nibble);
					converter.c[hexIndex] |= (nibble << shift);
					hexIndex += (shift >> 2);
					shift ^= 4;
				}
				if (success == true)
				{
					value = converter.f;
				}
			}
		}
	}

	return value;
}

/**
 * Reads a real number from the receive buffer.
 * Returns NaN in case of an error.
 */
double decodeReal(const std::string& rxData)
{
	double value = std::numeric_limits<double>::quiet_NaN();
	const std::string& text = rxData;
	if (text.empty() == false)
	{
		// Check representation
		if ((text[0] == '+') || (text[0] == '-'))
		{
			// ASCII
			value = atof(text.c_str());
		}
		else
		{
			// HEX
			// TODO: Simple conversion working only for fixed size
			union
			{
				float f;
				unsigned char c[4];
			} converter;
			memset(&converter, 0, sizeof(converter));

			if (text.length() == 8)
			{
				int hexIndex = 0;
				int shift = 0;
				bool success = true;
				for (int i = 7; i >= 0; --i)
				{
					unsigned char nibble;
					success &= GetNibble(text[i], nibble);
					converter.c[hexIndex] |= (nibble << shift);
					hexIndex += (shift >> 2);
					shift ^= 4;
				}
				if (success == true)
				{
					value = converter.f;
				}
			}
		}
	}

	return value;
}


/**
 * Reads a UINT32 value from the receive buffer.
 */
UINT32 decodeUINT32(std::string* rxData)
{
	UINT32 value = 0;
	UINT32 tempVal;
	UINT32 factor = 1;
	UINT32 baseFactor = 10;
	UINT16 digits;

	// Extract the number string
	std::string number = colaa::getNextStringToken(rxData);

	if (number.at(0) == '+')
	{
		// Decimal number
		baseFactor = 10;
		number = number.substr(1);
	}
	else
	{
		// Hexadecimal number
		baseFactor = 16;
	}
	digits = (UINT16)number.length();

	// Extract the number, last digit first
	for (INT16 d = digits - 1; d >= 0; d -= 1)
	{
		tempVal = colaa::getValueOfChar(number.at(d));
		value += tempVal * factor;
		factor *= baseFactor;
	}

	return value;
}

/**
 * Reads an INT16 value from the receive buffer.
 */
INT16 decodeINT16(std::string* rxData)
{
	INT32 value = decodeINT32(rxData);
	assert ((value >= -32768) && (value <= 32767));
	return (INT16)value;
}

/**
 * Reads an INT value from the receive buffer.
 * The result is an INT32 value.
 */
INT32 decodeINT32(std::string* rxData)
{
	INT32 value = 0;
	INT32 tempVal;
	INT32 factor = 1;
	INT32 baseFactor = 10;	// 10 = decimal, 16 = hex
	INT32 sign = 1;		// 1 or -1
	UINT16 digits;

	// Extract the number string
	std::string number = colaa::getNextStringToken(rxData);

	// Distinguish positive, negative and hex
	if (number.at(0) == '+')
	{
		// positive decimal number
		number = number.substr(1);	// Remove the sign
	}
	else if (number.at(0) == '-')
	{
		// negative decimal number
		sign = -1;					// Negative sign
		number = number.substr(1);	// Remove the sign
	}
	else
	{
		// Hexadecimal number
		baseFactor = 16;			// Hex.
	}

	// Number of digits
	digits = (UINT16)number.length();

	// Extract the number, last digit first
	for (INT16 d = digits - 1; d >= 0; d -= 1)
	{
		tempVal = colaa::getValueOfChar(number.at(d));
		value += tempVal * factor;
		factor *= baseFactor;
	}

	// Apply the sign
	value *= sign;

	return value;
}


/**
 * Reads an INT16 value from the receive buffer.
 */
INT16 decodeINT16(const std::string& rxData)
{
	INT32 value = decodeINT32(rxData);
	assert ((value >= -32768) && (value <= 32767));
	return (INT16)value;
}

/**
 * Reads an INT value from the receive buffer.
 * The result is an INT32 value.
 */
INT32 decodeINT32(const std::string& rxData)
{
	INT32 value = 0;
	INT32 tempVal;
	INT32 factor = 1;
	INT32 baseFactor = 10;	// 10 = decimal, 16 = hex
	INT32 sign = 1;		// 1 or -1
	UINT16 digits;
	UINT16 offset = 0;

	// Extract the number string
	const std::string number = rxData;

	// Distinguish positive, negative and hex
	if (number.at(0) == '+')
	{
		// positive decimal number
//		number = number.substr(1);	// Remove the sign
		offset = 1;
	}
	else if (number.at(0) == '-')
	{
		// negative decimal number
		sign = -1;					// Negative sign
//		number = number.substr(1);	// Remove the sign
		offset = 1;
	}
	else
	{
		// Hexadecimal number
		baseFactor = 16;			// Hex.
	}

	// Number of digits
	digits = (UINT16)number.length();

	// Extract the number, last digit first
	for (INT16 d = digits - 1; d >= offset; d -= 1)
	{
		tempVal = colaa::getValueOfChar(number.at(d));
		value += tempVal * factor;
		factor *= baseFactor;
	}

	// Apply the sign
	value *= sign;

	return value;
}


/**
 * Reads a string from the receive buffer. The receive buffer is then
 * shortened by the string length + 1 character (separating space).
 *
 * If len is 0 (or omitted), the next available string is read.
 * If len > 0, exactly len characters are read.
 */
std::string decodeString(std::string* rxData, UINT16 len)
{
	std::string text;

	// Extract the string
	if (len == 0)
	{
		// No specific length requested.
		text = colaa::getNextStringToken(rxData);
	}
	else
	{
		// Cut out a string of known length
		text = rxData->substr(0, len);
		// Shorten the input string
		*rxData = rxData->substr(len + 1);
	}

	return text;
}

//
// Reads a UINT16 value from the receive buffer.
//
UINT16 decodeUINT16(BYTE* buffer)
{
	std::string data = getNextStringToken(buffer);
	return decodeUINT16(data);
}

//
// Reads a UINT16 value from the receive buffer.
//
UINT16 decodeUINT16(std::string* rxData)
{
	UINT32 value;

	value = decodeUINT32(rxData);

	assert (value < 0x10000);
	return (UINT16)value;
}

/**
 * Reads a UINT8 value from the receive buffer.
 */
UINT8 decodeUINT8(std::string* rxData)
{
	UINT32 value;

	value = decodeUINT32(rxData);

	assert (value < 256);
	return (UINT8)value;
}

/**
 * Reads a UINT16 value from the receive buffer.
 */
UINT16 decodeUINT16(const std::string& rxData)
{
	UINT32 value;

	value = decodeUINT32(rxData);

	assert (value < 0x10000);
	return (UINT16)value;
}

/**
 * Reads a UINT8 value from the receive buffer.
 */
UINT8 decodeUINT8(const std::string& rxData)
{
	UINT32 value;

	value = decodeUINT32(rxData);

	assert (value < 256);
	return (UINT8)value;
}

/**
 * Reads an INT value from the receive buffer.
 * The string must contain only the token of the number.
 * The result is an INT32 value.
 */
UINT32 decodeUINT32(const std::string& rxData)
{
	UINT32 value = 0;
	UINT32 factor = 1;
	UINT32 tempVal;
	UINT32 baseFactor = 10;	// 10 = decimal, 16 = hex
	UINT16 digits;
	UINT16 offset = 0;

	// Extract the number string
	const std::string& number = rxData;

	// Distinguish positive, negative and hex
	if (number.at(0) == '+')
	{
		// positive decimal number
//		number = number.substr(1);	// Remove the sign
		offset = 1;
	}
	else
	{
		// Hexadecimal number
		baseFactor = 16;			// Hex.
	}

	// Number of digits
	digits = (UINT16)number.length();

	// Extract the number, last digit first
	for (INT16 d = digits - 1; d >= offset; d -= 1)
	{
		tempVal = colaa::getValueOfChar(number.at(d));
		value += tempVal * factor;
		factor *= baseFactor;
	}

	return value;
}

/**
 * Reads an XByte array of known length (1..4 bytes) and packs it into a UINT32 value.
 * The first received byte is stored in the lower 8 bits of the result, and so on.
 *
 * len = number of bytes (= array elements)
 */
UINT32 decodeXByte(std::string* rxData, UINT16 len)
{
	UINT32 value;
	UINT32 result = 0;

	assert (len < 5);	// A UINT32 holds at most 4 bytes

	for (UINT16 i = 0; i < len; i++)
	{
		value = decodeUINT32(rxData);
		assert (value < 256);
		result += (value << (i * 8));
	}

	return result;
}

//
std::string convertRxBufferToString(UINT8* buffer, UINT16 bufferLen)
{
	buffer[bufferLen-1] = 0x00;	// Overwrite the end code 0x03 with 0x00
	std::string result = std::string((char*)(&(buffer[2])));
	return result;
}


} // END namespace colaa
