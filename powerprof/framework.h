#pragma once

//////////////////////////////////////////////////
// Exclude rarely-used stuff from Windows headers
// And specialities
#define WIN32_LEAN_AND_MEAN             

// Windows 10/11
#define _WIN32_WINNT 0x0A00   
//////////////////////////////////////////////////


//////////////////////////////////////////////////
// Windows Header Files
#include <windows.h>
#include <stddef.h>
#include <winternl.h>  // for NTSTATUS    
#include <ntstatus.h>  // for STATUS_SUCCESS  
//TODO, the two headers above will redefine macros. 
// Look into this later... treat warnings as errors.
#include <iostream>
#include <string>
#include <cstdarg>
#include <tchar.h>
#include <vector>
#include <sstream>
#include <mutex>
#include <ctime>
#include <fstream>
#include <stdarg.h>
#include <filesystem>
#include <tuple> 
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <algorithm>
//////////////////////////////////////////////////


//////////////////////////////////////////////////
//Linkages
#include <wlanapi.h>  // for WiFi
#pragma comment(lib, "wlanapi.lib")

// for CallNtPowerInformation(), SetSuspendState()
#include <powrprof.h>    
#pragma comment(lib, "PowrProf.lib")
//////////////////////////////////////////////////


//////////////////////////////////////////////////
//#DEFine Leppard! Pouuuur some sugar on mehh! 
#define CALLBACK __stdcall
#define VOID void
#define BOOL bool

#ifndef wlan_connection_state_connected
#define wlan_connection_state_connected 1
#endif
//////////////////////////////////////////////////


