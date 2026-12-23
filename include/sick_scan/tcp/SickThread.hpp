#include "sick_scan/sick_scan_base.h" /* Base definitions included in all header files, added by add_sick_scan_base_header.py. Do not edit this line. */
//
// SickThread.hpp
//
#ifndef SICKTHREAD_HPP
#define SICKTHREAD_HPP

#include <thread>
#include "sick_scan/tcp/BasicDatatypes.hpp"
#include "sick_scan/sick_ros_wrapper.h"
#ifdef _MSC_VER
#include <usleep.h>
#else
#include <unistd.h>
#endif

extern "C" void* wrapper_prerun(void*);
class ThreadWrapperBase
{
    std::thread* t_id = 0;
    friend void* wrapper_prerun(void*);
    virtual void thread_entry() = 0;
  protected:
    void* pthis;
	std::string m_thread_name;
  public:
	
	ThreadWrapperBase(const std::string& thread_name = "") : m_thread_name(thread_name) {pthis = NULL;};
	virtual ~ThreadWrapperBase() { delete t_id; };
	  
    void run(void* classptr)
	{
		if (pthis == NULL)
		{
			pthis = classptr;
			t_id = new std::thread(&wrapper_prerun, this); 
		}
    }
    
    bool isRunning()
	{
		if (pthis == NULL)
		{
			return false;
		}
		
		return true;
	}
	
    void join()
	{
		if(t_id && t_id->joinable())
		    t_id->join();
		pthis = NULL;
    }
    
    std::thread* get_thread_id() { return t_id; }

};


/// Wrapper class for std::thread
/**
 * Usage: Using object must create an instance of this class, and then
 * call start() with its callback function as argument (see start()
 * for more details).  To stop the thread execution, call stop().
 *
 * Setting the parameter m_beVerbose to true (e.g. via
 * enableVerboseDebugOutput in function start()) will turn on *very*
 * verbose output that should be useful for debugging.
 *
 * The thread callback function itself has 2 parameters:
 *
 * endThisThread: A bool flag that may be set by the callback function
 *  to "false" in case the thread function decides this thread
 *  needs to end.
 *
 * sleepTimeMs: The sleep time, in ms, that will be spent between
 *  subsequent calls to the callback function. Default is 10 ms, but
 *  other times may be set. Note that not all operating systems may be
 *  able to schedule very short sleep times.
 */
template <typename T, void (T::*M)(bool&, UINT16&)>
class SickThread : public ThreadWrapperBase
{
 	void thread_entry()
 	{
 		T* pt = static_cast<T*>(pthis);

		m_threadShouldRun = true;
		bool endThread = false;
		UINT16 sleepTimeMs = 0;
		ROS_INFO_STREAM("SickThread " << m_thread_name << " started.");
		
		while ((m_threadShouldRun == true) && (endThread == false))
		{
			usleep(((UINT32)sleepTimeMs) * 1000);
			(pt->*M)(endThread, sleepTimeMs);
		}

		ROS_INFO_STREAM("SickThread " << m_thread_name << " finished (flags: threadShouldRun=" << m_threadShouldRun << ", endThread=" << endThread << ").");
 	}
 	
		
public:
 	void join()
	{
		m_threadShouldRun = false;
		ThreadWrapperBase::join();
	}
	
	SickThread(const std::string& thread_name = "") : ThreadWrapperBase(thread_name) {m_threadShouldRun = true;}
	virtual ~SickThread(){};
	bool m_threadShouldRun;
};


#endif // SICKTHREAD_HPP
