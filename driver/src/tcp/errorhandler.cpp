/**
 * ErrorHandler.
 *
 */
#include <stdio.h>      // for printf() and fprintf()
#include <stdlib.h>     // for atoi() and exit()
#include "mutex"
#include "sick_scan/tcp/errorhandler.hpp"
#ifndef ROSSIMU
#include "sick_scan/tcp/Time.hpp"
#endif
// Print mutex to print thread-safe
std::mutex m_printMutex;

/**
 * Does nothing.
 */
void doNothing()
{
}


/**
 * Error "handling": prints the error message and exits.
 */
void dieWithError(std::string errorMessage)
{
	{
	std::lock_guard<std::mutex> printGuard(m_printMutex);

	// Lock the mutex
	// pthread_mutex_lock(&m_printMutex);
	
	// Write the message
    printError(errorMessage.c_str());
	
	// Unlock the mutex
	// pthread_mutex_unlock(&m_printMutex);
	}

	// Exit the program
    exit(1);
}

/**
 * Writes an info text to the output.
 */
void infoMessage(std::string message, bool print)
{
	if (print == true)
	{
#ifndef ROSSIMU
		Time t = Time::now();
#endif	
    	std::lock_guard<std::mutex> printGuard(m_printMutex);
		// Lock the mutex
		// pthread_mutex_lock(&m_printMutex);
		
		// Write the message
#ifndef ROSSIMU
		printf("%s ", t.toString().c_str());
#endif	
		printf ("Info: %s\n", message.c_str());
		fflush(0);

		// Unlock the mutex
		// pthread_mutex_unlock(&m_printMutex);
	}
}



//
// Writes a warning text to the output.
//
void printWarning(std::string message)
{
#ifndef ROSSIMU
	Time t = Time::now();
#endif	
	std::lock_guard<std::mutex> printGuard(m_printMutex);
	// Lock the mutex
	// pthread_mutex_lock(&m_printMutex);
		
#ifndef ROSSIMU
	printf ("%s ", t.toString().c_str());
#endif
	printf ("Warning: %s\n", message.c_str());
	fflush(0);
		
	// Unlock the mutex
	// pthread_mutex_unlock(&m_printMutex);
}

//
// Writes an error text to the output.
//
void printError(std::string message)
{
#ifndef ROSSIMU
	Time t = Time::now();
#endif	
	
	std::lock_guard<std::mutex> printGuard(m_printMutex);
	// Lock the mutex
	// pthread_mutex_lock(&m_printMutex);
		
#ifndef ROSSIMU
	printf("%s ", t.toString().c_str());
#endif
	printf ("ERROR: %s\n", message.c_str());
	fflush(0);
	
	// Unlock the mutex
	// pthread_mutex_unlock(&m_printMutex);
}
