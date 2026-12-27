/*
 * platform.h
 *
 * Platform definitions.
 *
 * Portable Windows Library
 *
 * Copyright (c) 1993-1998 Equivalence Pty. Ltd.
 *
 * The contents of this file are subject to the Mozilla Public License
 * Version 1.0 (the "License"); you may not use this file except in
 * compliance with the License. You may obtain a copy of the License at
 * http://www.mozilla.org/MPL/
 *
 * Software distributed under the License is distributed on an "AS IS"
 * basis, WITHOUT WARRANTY OF ANY KIND, either express or implied. See
 * the License for the specific language governing rights and limitations
 * under the License.
 *
 * The Original Code is Portable Windows Library.
 *
 * The Initial Developer of the Original Code is Equivalence Pty. Ltd.
 *
 * Portions are Copyright (C) 1993 Free Software Foundation, Inc.
 * All Rights Reserved.
 *
 * Contributor(s): ______________________________________.
 */

#ifndef PTLIB_PLATFORM_H
#define PTLIB_PLATFORM_H

#ifdef _MSC_VER
  #pragma warning(disable:4061)  // enumerator 'enum' in switch of enum 'value' is not explicitly handled by a case label
  #pragma warning(disable:4242)  // 'argument' : conversion from 'xxx' to 'yyy', possible loss of data
  #pragma warning(disable:4244)  // 'return' : conversion from 'xxx' to 'yyy', possible loss of data
  #pragma warning(disable:4267)  // possible loss of data -- just too many to fix.
  #pragma warning(disable:4324)  // 'xxx' : structure was padded due to alignment specifier
  #pragma warning(disable:4365)  // 'argument' : conversion from 'unsigned int' to 'int', signed/unsigned mismatch
  #pragma warning(disable:4371)  // 'cls' : layout of class may have changed from a previous version of the compiler due to better packing of member 'fn'
  #pragma warning(disable:4623)  // 'cls' : default constructor was implicitly defined as deleted
  #pragma warning(disable:4625)  // 'var' : copy constructor was implicitly defined as deleted
  #pragma warning(disable:4626)  // 'var' : assignment operator was implicitly defined as deleted
  #pragma warning(disable:4668)  // 'var' is not defined as a preprocessor macro, replacing with '0' for '#if/#elif'
  #pragma warning(disable:4710)  // 'fn' : function not inlined
  #pragma warning(disable:4820)  // 'var' : 'x' bytes padding added after data member 'var'
  #pragma warning(disable:4866)  // compiler may not enforce left-to-right evaluation order for call to 'operator<<'
  #pragma warning(disable:4946)  // 'var' : reinterpret_cast used between related classes : 'cls' and 'cls'
  #pragma warning(disable:5026)  // 'var' : move constructor was implicitly defined as deleted
  #pragma warning(disable:5027)  // 'var' : move assignment operator was implicitly defined as deleted
  #pragma warning(disable:5039)  // 'fn' : pointer or reference to potentially throwing function passed to 'extern "C"' function under -EHc.Undefined behavior may occur if this function throws an exception.
  #pragma warning(disable:5045)  // 'var' : 'x' bytes padding added after data member 'var'
  #pragma warning(disable:5219)  // implicit conversion from 'PInt64' to 'double', possible loss of data
  #pragma warning(disable:5267)  // 'var' : definition of implicit copy constructor for 'cls' is deprecated because it has a user-provided destructor

  // Should really fix these
  #pragma warning(disable:4263)  // 'fn' : member function does not override any base class virtual member function
  #pragma warning(disable:4264)  // 'fn' : no override available for virtual member function from base 'cls'; function is hidden
  #pragma warning(disable:4266)  // 'fn' : no override available for virtual member function from base 'cls'; function is hidden
#endif // _MSC_VER


 ///////////////////////////////////////////////////////////////////////////////
// Machine & Compiler dependent declarations

#ifndef WIN32
  #define WIN32  1
#endif

#ifndef _WIN32
  #define _WIN32  1
#endif

#if defined(_WIN64) && !defined(P_64BIT)
#define P_64BIT 1
#endif

#if defined(_WINDOWS) || defined(_WIN32)

  // At least Windows 2000, configure.ac will generally uprate this
  #ifndef WINVER
    #define WINVER 0x0500
  #endif

  #if !defined(_WIN32_WINNT)
    #define _WIN32_WINNT WINVER
  #endif

  #if defined(_WIN32_WINNT) && (_WIN32_WINNT == 0x0500) && P_HAS_IPV6 && !defined(NTDDI_VERSION)
    #define NTDDI_VERSION NTDDI_WIN2KSP1
  #endif

  #ifndef STRICT
    #define STRICT
  #endif

  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif

  #include <windows.h>

  // Remove some stupid defines from Windows headers.
static unsigned const P_WINDOWS_DELETE = DELETE;
  #undef DELETE
  #undef min
  #undef max

#endif


// Declaration for exported callback functions to OS
#define PEXPORTED __stdcall

// Declaration for static global variables
#define PSTATIC


// Declaration for platform independent architectures
#define PCHAR8 PANSI_CHAR
#define PBYTE_ORDER PLITTLE_ENDIAN

#if !defined(__MINGW32__) && _MSC_VER < 1600
  #include <ptlib/msos/stdint.h>
#else
  #include <stdint.h>
#endif


/////////////////////////////////////////////////////////////////
// Some backward compatibility stuff, really should use stdint now

// Declaration for signed integer that is 16 bits
typedef int16_t PInt16;

// Declaration for signed integer that is 32 bits
typedef int32_t PInt32;

#define P_HAS_INT64
typedef int64_t PInt64;
typedef uint64_t PUInt64;


// Standard array index type (depends on compiler)
// Type used in array indexes especially that required by operator[] functions.
#if defined(_MSC_VER) && !P_64BIT
  #define PINDEX int
  #define PINDEX_SIGNED 1
#else
  typedef size_t PINDEX;
  #define PINDEX_SIGNED 0
#endif


#if _MSC_VER>=1400
  #define strcasecmp(s1,s2) _stricmp(s1,s2)
  #define strncasecmp(s1,s2,n) _strnicmp(s1,s2,n)
#elif defined(_MSC_VER)
  #define strcasecmp(s1,s2) stricmp(s1,s2)
  #define strncasecmp(s1,s2,n) strnicmp(s1,s2,n)
#endif


class PWin32Overlapped : public OVERLAPPED
{
  // Support class for overlapped I/O in Win32.
  public:
    PWin32Overlapped();
    ~PWin32Overlapped();
    void Reset();
};


class PWin32Handle
{
  protected:
    HANDLE m_handle;
  public:
    explicit PWin32Handle(HANDLE h = NULL)
      : m_handle(h)
    { }

    ~PWin32Handle() { Close(); }

    void Close();
    bool IsValid() const { return m_handle != NULL && m_handle != INVALID_HANDLE_VALUE; }
    HANDLE Detach();
    HANDLE * GetPointer();

    PWin32Handle & operator=(HANDLE h);
    operator HANDLE() const { return m_handle; }

    bool Wait(DWORD timeout) const;
    bool Duplicate(HANDLE h, DWORD flags = DUPLICATE_SAME_ACCESS, DWORD access = 0);

    PWin32Handle(const PWin32Handle &) = delete;
    PWin32Handle & operator=(const PWin32Handle &) = delete;
};



enum { PWIN32ErrorFlag = 0x40000000 };

class PString;

class RegistryKey
{
  public:
    enum OpenMode {
      ReadOnly,
      ReadWrite,
      Create
    };
    RegistryKey(const PString & subkey, OpenMode mode);
    ~RegistryKey();

    BOOL EnumKey(PINDEX idx, PString & str);
    BOOL EnumValue(PINDEX idx, PString & str);
    BOOL DeleteKey(const PString & subkey);
    BOOL DeleteValue(const PString & value);
    BOOL QueryValue(const PString & value, PString & str);
    BOOL QueryValue(const PString & value, DWORD & num, BOOL boolean);
    BOOL SetValue(const PString & value, const PString & str);
    BOOL SetValue(const PString & value, DWORD num);
  private:
    HKEY key;
};

#undef Yield

#define PNullThreadIdentifier ((PThreadIdentifier)0)
typedef UINT  PThreadIdentifier;
#define P_THREAD_ID_FMT "%u"
typedef UINT  PUniqueThreadIdentifier;
#define P_UNIQUE_THREAD_ID_FMT "%u"
typedef DWORD PProcessIdentifier;

#ifdef _DEBUG
  __inline void PBreakToDebugger() { ::DebugBreak(); }
#else
  __inline void PBreakToDebugger() { }
#endif


#include <malloc.h>
#include <mmsystem.h>


#ifdef _MSC_VER
  #include <crtdbg.h>
#endif
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <io.h>
#include <fcntl.h>
#include <direct.h>
#include <time.h>

#include <signal.h>
typedef void (__cdecl * PRunTimeSignalHandler)(int);
#define SIGRTMAX NSIG

// used by various modules to disable the winsock2 include to avoid header file problems
#define _WINSOCK_DEPRECATED_NO_WARNINGS 1
#include <winsock2.h> // Version 2 of windows socket
#include <ws2tcpip.h> // winsock2 is not complete, ws2tcpip add some defines such as IP_TOS

typedef int socklen_t;

#ifndef EINPROGRESS
  #define EINPROGRESS             (WSAEINPROGRESS|PWIN32ErrorFlag)
  #define ENOTSOCK                (WSAENOTSOCK|PWIN32ErrorFlag)
  #define EMSGSIZE                (WSAEMSGSIZE|PWIN32ErrorFlag)
  #define EOPNOTSUPP              (WSAEOPNOTSUPP|PWIN32ErrorFlag)
  #define EAFNOSUPPORT            (WSAEAFNOSUPPORT|PWIN32ErrorFlag)
  #define EADDRINUSE              (WSAEADDRINUSE|PWIN32ErrorFlag)
  #define EADDRNOTAVAIL           (WSAEADDRNOTAVAIL|PWIN32ErrorFlag)
  #define ENETDOWN                (WSAENETDOWN|PWIN32ErrorFlag)
  #define ENETUNREACH             (WSAENETUNREACH|PWIN32ErrorFlag)
  #define ENETRESET               (WSAENETRESET|PWIN32ErrorFlag)
  #define ECONNABORTED            (WSAECONNABORTED|PWIN32ErrorFlag)
  #define ECONNRESET              (WSAECONNRESET|PWIN32ErrorFlag)
  #define ENOBUFS                 (WSAENOBUFS|PWIN32ErrorFlag)
  #define EISCONN                 (WSAEISCONN|PWIN32ErrorFlag)
  #define ENOTCONN                (WSAENOTCONN|PWIN32ErrorFlag)
  #define ETIMEDOUT               (WSAETIMEDOUT|PWIN32ErrorFlag)
  #define ECONNREFUSED            (WSAECONNREFUSED|PWIN32ErrorFlag)
  #define EHOSTUNREACH            (WSAEHOSTUNREACH|PWIN32ErrorFlag)
  #define EWOULDBLOCK             (WSAEWOULDBLOCK|PWIN32ErrorFlag)
#endif


#ifndef NETDB_SUCCESS
  #define NETDB_SUCCESS 0
#endif

struct THREADNAME_INFO
{
  DWORD dwType;      // must be 0x1000
  LPCSTR szName;     // pointer to name (in user addr space)
  DWORD dwThreadID;  // thread ID (-1=caller thread, but seems to set more than one thread's name)
  DWORD dwFlags;     // reserved for future use, must be zero
};


#endif // PTLIB_PLATFORM_H


// End Of File ///////////////////////////////////////////////////////////////
