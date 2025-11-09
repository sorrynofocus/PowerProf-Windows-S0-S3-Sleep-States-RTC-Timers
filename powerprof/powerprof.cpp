
// Chris Winters / US / Arizona/ Thinkpad T15g gen 1
// 2025.05.14
// Purpose: Power profile management library functions for sleep state management
//		  
//Ensure proper language is selected!
// Project > Properties > C/C++ > Language > Language Standard: C++ 17 (/std:c++17)
// Project > Properties > C/C++ > Language > Language Standard: C Langauge standard (C17) (/std:c17)
// Always Use Fallback Location in Tools > Options and set to true if you don't want the autopch precompiled headers building up.
//
//#define POWERPROF_EXPORTS
//if done in Project > Properties > C/C++ > Pre-processor > Pre-processor Definitions for __declspec(dllexport)

#include "pch.h"
#include "power_prof.h"

namespace powerprof
{
    extern "C" const wchar_t LOGFILE[] = L"TTimeObject.log";
    //-----------------------------------------------------------------------------
    // Enum: SleepMode
    // Represents the user-preferred suspend mode
    //-----------------------------------------------------------------------------
    //enum class SleepMode { Auto, Modern, S3, S4 };

    SleepMode g_preferredMode = SleepMode::Auto;

    //-----------------------------------------------------------------------------
    // Function: InternalDebugit
	// Logs a timestamped message to LOGFILE and OutputDebugString in the console debugger
    // wchar_t* = use %ls, not %s
	// Example: powerprof::InternalDebugit(L"Test message: %d", 42);
    //-----------------------------------------------------------------------------
    int InternalDebugit(const wchar_t* fmt, ...)
    {
        // build the message string
        wchar_t buf[1024];

        va_list ap;
        va_start(ap, fmt);
        _vsnwprintf_s(buf, _countof(buf), _TRUNCATE, fmt, ap);
        va_end(ap);

        // Visual Studio or DbgView can still peep the messagees.
        OutputDebugStringW(buf);
        OutputDebugStringW(L"\r\n");

        //Console, /if/ the running process owns one
        if (HWND hCon = GetConsoleWindow())
            fputws(buf, stdout), fputwc(L'\n', stdout);

        //Send to our logger
        powerprof::Logger::Instance().Log(powerprof::LogSeverity::Debug, L"%ls", buf);
        //powerprof::Logger::Instance().LogV(powerprof::LogSeverity::Debug, fmt, ap);
        return (0);
    }


/// <summary>
/// Gets the error context of last known error
/// </summary>
/// <param name="context">string of the context to discover additional error</param>
void LogLastError(const wchar_t* context)
{
    DWORD err = GetLastError();
    LPWSTR msg = nullptr;
    FormatMessageW( FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
                    nullptr, 
                    err, 
                    0,
                    (LPWSTR)&msg, 0, nullptr);

    powerprof::InternalDebugit(L"[%s] Error %u: %s", context, err, msg ? msg : L"(unknown)");
    
    if (msg) LocalFree(msg);
}

/// <summary>
/// Format file size to MB -> gb -> TB
/// </summary>
/// <param name="fileSize"></param>
/// <returns>formatted string of the size of the file including digtial unit sizes</returns>
// Each value is computed as a power of two based on the number of bits shifted:
//
// 1ULL << 40 -> TB = 2 to the 40th power = 1,099,511,627,776 bytes
//
// 1ULL << 30 -> GB = 2 to the 30th power = 1,073,741,824 bytes
//
// 1ULL << 20 -> MB = 2 to the 20th = 1,048,576 bytes
// Example usage: std::wstring sizeStr = FormatFileSize(1234567890);
// Expected Output: "1.23 GB"  

std::wstring FormatFileSize(ULONGLONG fileSize)
{
    const double TB = 1ULL << 40;
    const double GB = 1ULL << 30;
    const double MB = 1ULL << 20;

    wchar_t formattedSize[50];
    std::memset(formattedSize, 0, sizeof(formattedSize));

    if (fileSize >= TB) 
        swprintf(formattedSize, sizeof(formattedSize) / sizeof(wchar_t), L"%.2f TB", fileSize / TB);
        
    else if (fileSize >= GB) 
        swprintf(formattedSize, sizeof(formattedSize) / sizeof(wchar_t), L"%.2f GB", fileSize / GB);
        
    else if (fileSize >= MB) 
        swprintf(formattedSize, sizeof(formattedSize) / sizeof(wchar_t), L"%.2f MB", fileSize / MB);

    else 
        swprintf(formattedSize, sizeof(formattedSize) / sizeof(wchar_t), L"%llu bytes", fileSize);

    return (std::wstring(formattedSize));
}


/// <summary>
/// Retrieves and displays the hibernate file on the system, if hibernation is enabled.
/// </summary>
// 
// TODO: 
// - This function should have a return type (struct). during design, it's mainly console friendly. 
// - string table.
// 
void GetHibernateFileInfo()
{
    powerprof::InternalDebugit(L"\n\nHibernation support/file info");

    std::wstring filePath = L"C:\\hiberfil.sys";

    WIN32_FIND_DATAW findDataW;
    HANDLE hFind = FindFirstFileW(filePath.c_str(), &findDataW);
    
    if (hFind == INVALID_HANDLE_VALUE) 
    {
        std::wcout << L"Hibernation file not found or hibernation is disabled.\n";
        powerprof::InternalDebugit(L"Hibernation file not found at %s", filePath.c_str());
        return;
    }
    FindClose(hFind);

    ULONGLONG fileSize = 
    (static_cast<ULONGLONG>(findDataW.nFileSizeHigh) << 32) | findDataW.nFileSizeLow;

    SYSTEMTIME stUTC;
    FileTimeToSystemTime(&findDataW.ftCreationTime, &stUTC);

    // Output to console
    std::wcout  << L"  Hibernate File: " << filePath << L"\n"
                << L"  Created:       " << stUTC.wYear << L"-"
                << stUTC.wMonth << L"-"
                << stUTC.wDay << L"\n"
                << L"  Size:          " << FormatFileSize(fileSize) << L"\n";

    powerprof::InternalDebugit(L"Hibernation file path      = %s", filePath.c_str());
    powerprof::InternalDebugit(L"Hibernation file created   = %04d-%02d-%02d", stUTC.wYear, stUTC.wMonth, stUTC.wDay);
    powerprof::InternalDebugit(L"Hibernation file size (B)  = %llu", fileSize);
    return;
}

/// <summary>
/// Check if system firmware supports hibernate support (S4)
/// </summary>
/// <returns>Returns true if hibernate (S4) is enabled, false otherwise</returns>
/// 
// Helper to log & print hiberfil.sys info - used in CheckHibernateSupport() func
// https://github.com/gtworek/PSBits/blob/master/NtPowerInformation/README.md
// https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-ntpowerinformation
// This is an insteresting function -undocumented NtPowerInformation
// keyword search: NtPowerInformation CallNtPowerInformation SystemHiberFileSize SystemHiberFileType POWER_INFORMATION_LEVEL 
//
// Example usage: uh...ok()
/// 
BOOL CheckHibernateSupport()
{
    SYSTEM_POWER_CAPABILITIES spc;
    ULONG status = CallNtPowerInformation( SystemPowerCapabilities,
                                            nullptr,
                                            0,
                                            &spc,
                                            sizeof(spc) );

    if (status != ERROR_SUCCESS)
    {
        powerprof::InternalDebugit(L"CallNtPowerInformation(SystemPowerCapabilities) failed: %u", status);
        std::wcout << L"Error querying power capabilities: " << status << L"\n";
        return (FALSE);
    }

    bool firmwareSupportsS4 = (spc.SystemS4 == TRUE);
    bool hiberFileExists = (spc.HiberFilePresent == TRUE);

    std::wcout << L"Hibernate support in firmware: " << (firmwareSupportsS4 ? L"Yes\n" : L"No\n")
               << L"Hiberfil.sys present:         " << (hiberFileExists ? L"Yes\n" : L"No\n");

    powerprof::InternalDebugit(L"SystemS4 (firmware)           = %s", firmwareSupportsS4 ? L"Yes" : L"No");
    powerprof::InternalDebugit(L"HiberFilePresent (OS)         = %s", hiberFileExists ? L"Yes" : L"No");

    if (firmwareSupportsS4 && hiberFileExists)
    {
        std::wcout << L"--> Hibernate (S4) is available.\n";
        powerprof::InternalDebugit(L"Hibernate is available.");
    
        GetHibernateFileInfo();
        return (TRUE);
    }
    else
    {
        std::wcout << L"--> Hibernate (S4) is unavailable.\n";
        powerprof::InternalDebugit(L"Hibernate is unavailable.");
        return (FALSE);
    }

    return (FALSE);
}


//-----------------------------------------------------------------------------
// Function: GetSupportedPowerStates
// Queries SystemPowerCapabilities and populates SupportedPowerStates struct
//-----------------------------------------------------------------------------
/// <summary>
/// Get the supported power states from the system firmware and see all available options to use for sleep states.
/// </summary>
/// <returns>struct to SystempowerStates containing sleep state capability flags</returns>
powerprof::SupportedPowerStates GetSupportedPowerStates()
{
    powerprof::InternalDebugit(L"[GetSupportedPowerStates] Action Started.");

    powerprof::SupportedPowerStates sps;
    SYSTEM_POWER_CAPABILITIES spc{};

    if (CallNtPowerInformation( SystemPowerCapabilities, 
                                nullptr, 
                                0, 
                                &spc, 
                                sizeof(spc)) != ERROR_SUCCESS) 
    {
        powerprof::InternalDebugit(L"CallNtPowerInformation failed");
        //std::wcout << L"Failed to query power capabilities\n";
        return (sps);
    }

    sps.modernStandby = spc.AoAc == TRUE;
    sps.sleepS3 = spc.SystemS3 == TRUE;
    sps.hibernateS4 = spc.SystemS4 == TRUE && spc.HiberFilePresent == TRUE;
    sps.rtcWake = spc.WakeAlarmPresent == TRUE && spc.RtcWake != PowerSystemUnspecified;

    //std::wcout << L"\n=== SYSTEM_POWER_CAPABILITIES ===\n";
    powerprof::InternalDebugit(L"=== SYSTEM_POWER_CAPABILITIES ===");

	//Cool lamda to print flag status while updating some of my old code and upgraded C++
    auto P = [&](const wchar_t* flagName, bool flagValue) 
        {
            powerprof::InternalDebugit(L"  %s = %s", flagName, flagValue ? L"Supported" : L"Not supported");
            //std::wcout << L"  " << flagName << L" = " << (flagValue ? L"Supported" : L"Not supported") << L"\n";
        };

    P(L"AoAc (ModernStandby S0)", spc.AoAc);
    P(L"SystemS3", spc.SystemS3);
    P(L"SystemS4", spc.SystemS4);
    P(L"HiberFilePresent", spc.HiberFilePresent);

    if (spc.HiberFilePresent && spc.SystemS4)
        GetHibernateFileInfo();
    else
        //std::wcout << L"  Hibernate is turned OFF.\n";
        powerprof::InternalDebugit(L"  Hibernate is turned OFF.");

    P(L"WakeAlarmPresent", spc.WakeAlarmPresent);

    //std::wcout << L"  Preferred mode: ";
    powerprof::InternalDebugit(L"  Preferred mode:");

    switch (powerprof::g_preferredMode)
    {
        case powerprof::SleepMode::Auto:
                                         //std::wcout << L"Auto\n"; 
                                         powerprof::InternalDebugit(L"  Auto\n");
                                         break;

        case powerprof::SleepMode::Modern: 
                                         //std::wcout << L"Modern Standby\n";
                                         powerprof::InternalDebugit(L"  Modern Standby\n");
                                         break;

        case powerprof::SleepMode::S3:
                                        //std::wcout << L"S3 Sleep\n";
                                        powerprof::InternalDebugit(L"  S3 Sleep\n");
                                        break;

        case powerprof::SleepMode::S4:
                                        //std::wcout << L"S4 Hibernate\n";
                                        powerprof::InternalDebugit(L"  S4 Hibernate\n");
                                        break;
    }

    powerprof::InternalDebugit(L"  PreferredMode = %d", (int)powerprof::g_preferredMode);
    //std::wcout << L"==============================\n";
    powerprof::InternalDebugit(L"==============================\n");
    powerprof::InternalDebugit(L"[GetSupportedPowerStates] Action ended.");

    return (sps);
}





//-----------------------------------------------------------------------------
// Function: EnsureHibernateEnabled
// Enables or disables the hibernation file (S4 sleep state)
//-----------------------------------------------------------------------------
/// <summary>
/// Enables or disables the hibernate file if sleep state S4 is enabled.
/// </summary>
/// <param name="enable"></param>
/// <returns>Returns true if the file is enabled, false otherwise</returns>
/// 
// NOTE: It _is_ possible to have S4 sleep state enabled and the hibernate 
// file not present (BUT the functionality will not work /correctly/). 
// *This* function will ensure the file is present if the 
// system is placed into S4. If S4 is enabled and the system 
// attemptedsleep state, the functionality will fail. 
// 
// TODO: The word "ensure" is bothering me. This is because 
// we are "ensuring" hibernate is enabled, BUT the hiberfil is not 
// validated as we can do with GetHibernateFileInfo(). but, with
// SystemReserveHiberFile being being sent true, we can give faith 
// CallNtPowerInformation() will create it. 
// This ensuring should also check for user's permission to create the file
// and a mini GetHibernateFileInfo() to validate the file is present.
//
// This function name may change.
bool EnsureHibernateEnabled(bool enable)
{
    powerprof::InternalDebugit(L"[EnsureHibernateEnabled] Action Started.");
    powerprof::InternalDebugit(L"[CallNtPowerInformation] Action Started.");

    if (enable) powerprof::InternalDebugit(L" - hibernate set to ENABLED...");
        else powerprof::InternalDebugit(L" - hibernate set to DISABLED...");

    if (CallNtPowerInformation( SystemReserveHiberFile, 
                                &enable, 
                                sizeof(enable), 
                                nullptr,
                                0) != STATUS_SUCCESS)
    {
        powerprof::InternalDebugit(L"ReserveHiberFile failed");
        return (false);
    }
    powerprof::InternalDebugit(L"[CallNtPowerInformation] Action ended");
    powerprof::InternalDebugit(L"[EnsureHibernateEnabled] Action Started.");
    return (true);
}

//-----------------------------------------------------------------------------
// Function: FudgeMonitorPower
// Attempts to power off or on the monitor
//-----------------------------------------------------------------------------

/// <summary>
/// Places the monitor into a sleep state or awakes from a sleep state. 
/// </summary>
/// <param name="hwnd">Handle to the current window</param>
/// <param name="powerOff">Flag to power off or on the monitor</param>
/// NOTE: This was an older ported function from previous power management functions. 
/// Not fully tested. Some monitors behave differently with this function.
void FudgeMonitorPower(HWND hwnd, bool powerOff)
{
    powerprof::InternalDebugit(L"[FudgeMonitorPower] Action Started.");
    //SC_MONITORPOWER
    //    0xF170
    //    Sets the state of the display.This command supports devices that have power - saving features, such as a battery - powered personal computer.
    //    The lParam parameter can have the following values :
    //   -1 (the display is powering on)
    //    1 (the display is going to low power)
    //    2 (the display is being shut off)

    powerprof::InternalDebugit(L"FudgeMonitorPower: %s", powerOff ? L"OFF" : L"ON");
    SendMessage(hwnd, WM_SYSCOMMAND, SC_MONITORPOWER, powerOff ? 2 : -1);
    powerprof::InternalDebugit(L"[FudgeMonitorPower] Action Started.");
}


//-----------------------------------------------------------------------------
// Function: DelayOnNow
// This function prevents the system from going into sleep mode by resetting the system's
// execution state to indicate that the system and display are required to stay on.
//-----------------------------------------------------------------------------
/// <summary>
/// Ensures other power management functionality/tactics will shut the system down.
/// NOTE: This was an older ported function from previous power management functions. 
/// It was used in previous development to halt any power management functions
/// from putting the system into a potential sleep state. 
/// </summary>
void DelayOnNow() 
{
    powerprof::InternalDebugit(L"[DelayOnNow] Action Started.");
    SetThreadExecutionState(ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED | ES_CONTINUOUS);
    powerprof::InternalDebugit(L"[DelayOnNow] Action Ended.\n");
}


//-----------------------------------------------------------------------------
// Function: DelayOnNowReset
// This function resets the system's execution state to allow the system and display
// to enter power management states.
//-----------------------------------------------------------------------------
/// <summary>
/// Reset the system power state to allow system and display power management
/// </summary>
/// NOTE: This was an older ported function from previous power management functions. 
/// It was used in previous development to reset the power functionality from previous
/// timers putting the system in sleep. It was used as an aid to help wake the system.
/// This was mainly used in conjunction with DelayOnNow().
void DelayOnNowReset() 
{
    powerprof::InternalDebugit(L"[DelayOnNowReset] Action Started.");
    SetThreadExecutionState(ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED);
    powerprof::InternalDebugit(L"[DelayOnNowReset] Action Ended.\n");
}

//-----------------------------------------------------------------------------
// Function: SendKeystroke
// This function synthesizes a keystroke to the system for input. Older code
// the sends key combinations by sending key down and key up events. It helped
// wake up the system indeed, but used in other applications as well.
// This is a helper func for SendKeyString()
//-----------------------------------------------------------------------------
/// <summary>
/// Synthesizes keystroke to the system for input
/// </summary>
/// <param name="keyCode">key code of the key you wish to send</param>
/// <param name="keyDown">When sneding key combinations, flag this as true</param>
void SendKeystroke(WORD keyCode, bool keyDown)
{
    powerprof::InternalDebugit(L"[SendKeystroke] Action Started.");

    powerprof::InternalDebugit(L"[SendKeystroke] keycode: %hu", keyCode);

    INPUT input = { 0 };
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = keyCode;
    input.ki.dwFlags = keyDown ? 0 : KEYEVENTF_KEYUP;
    
    SendInput(1, &input, sizeof(INPUT));
    
    powerprof::InternalDebugit(L"[SendKeystroke] Action Started.");
}

//-----------------------------------------------------------------------------
// Function: SendKeystroke
//-----------------------------------------------------------------------------
/// <summary>
/// Synthesiszes a string to the system with an option to bumpb the control-alt key and end by sending the enter key
/// </summary>
/// <param name="str">string that you wish to synthesize</param>
/// <param name="sendCtrlAlt">If you need to bump control-alt. This is useful if you need to "bump" the systemfor keystrokes.</param>
/// <param name="sendEnter">If you send a string and need to end the input with a closing ENTER key, flag this as true</param>
void SendKeyString(const std::string& str, bool sendCtrlAlt, bool sendEnter)
{
    powerprof::InternalDebugit(L"[SendKeyString] Action Started.");

    if (sendCtrlAlt)
    {
        //Can't simulate CTRL+ALT+DELETE directly but can send CTRL+ALT
        //Why is this here? Previously used to wake up the system, or if you need
        //to nudge the system (screensaver, for example)
        SendKeystroke(VK_CONTROL, TRUE);
        SendKeystroke(VK_MENU, TRUE);

        Sleep(100); // Small delay to simulate press

        SendKeystroke(VK_MENU, FALSE);
        SendKeystroke(VK_CONTROL, FALSE);
    }

    //Send each character as a keystroke
    for (char ch : str)
    {
        SHORT key = VkKeyScan(ch);
        powerprof::InternalDebugit(L"[SendKeyString] ch: %c", ch);
        SendKeystroke(key, TRUE);
        Sleep(50); 
        SendKeystroke(key, FALSE);
    }

    if (sendEnter)
    {
        INPUT input = { 0 };
        input.type = INPUT_KEYBOARD;
        input.type = INPUT_KEYBOARD;
        input.ki.wVk = VK_RETURN;
    }

    powerprof::InternalDebugit(L"[SendKeyString] Action Started.");
}

/// <summary>
/// Jiggle the mouse with alternating moves in pixels and simulate left mouse click
/// </summary>
/// <param name="iTimes">The amount of times to move the mouse in pixels (default: 5)</param>
/// <param name="bIncludeLeftClick">optional to simulate left mouse clikc (default: FALSE)</param>
/// <param name="iPixelsMove">Amount of pixels to move mouse cursor (default: 50)</param>
void JiggleMouse(int iTimes, bool bIncludeLeftClick, int iPixelsMove)
{
    powerprof::InternalDebugit(L"[JiggleMouse] Action Started.");

    INPUT input = { 0 };

    //move up down (x, y pos) 50 pixels
    int iXMove = iPixelsMove;
    int iYMove = iXMove;

    //wax on, wax off.
    for (int i = 0; i < iTimes; i++)
    {
        input.type = INPUT_MOUSE;
        input.mi.dx = (i % 2 == 0) ? iXMove : -iXMove;
        input.mi.dy = (i % 2 == 0) ? -iYMove : iYMove;
        input.mi.dwFlags = MOUSEEVENTF_MOVE;
        SendInput(1, &input, sizeof(INPUT));
        Sleep(100);
    }

    if (bIncludeLeftClick)
    {
        ZeroMemory(&input, sizeof(INPUT));

        input.type = INPUT_MOUSE;
        input.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
        
        SendInput(1, &input, sizeof(INPUT));

        //give a /slight/ delay for simulating a "human touch" ^_^
        Sleep(50); 

        input.mi.dwFlags = MOUSEEVENTF_LEFTUP;
        SendInput(1, &input, sizeof(INPUT));
    }
    
    ZeroMemory(&input, sizeof(INPUT));
    powerprof::InternalDebugit(L"[JiggleMouse] Action End.");
}


/// <summary>
/// Simulate user activity as if they press keys -just to make sure to wake up system
/// NOTE: This is a test function, but TODO is to include a input parameter
/// to enter keys.Will turn this function into a workable one soon.
/// This function serves as a "last resort" to wake up the system (until things improve)
/// </summary>
void UserActivitySimulation()
{
    const wchar_t* szLogEntry = L"[LogEntry] ";
    powerprof::InternalDebugit(L"[UserActivitySimulation] Action Started.");
    // Simulate user activity to wake the system
    // Move the mouse slightly
    //INPUT input = { 0 };
    //input.type = INPUT_MOUSE;
    //input.mi.dwFlags = MOUSEEVENTF_MOVE;
    //SendInput(1, &input, sizeof(INPUT));
    JiggleMouse(5, TRUE, 50);

    SendKeyString("4587966", TRUE, TRUE);

    // Optionally, simulate a keyboard press
    //INPUT input = { 0 };
    //input.type = INPUT_KEYBOARD;
    //input.ki.wVk = VK_SHIFT; // Simulate pressing the Shift key
    //SendInput(1, &input, sizeof(INPUT));
    //Sleep(100); // Brief pause
    //input.ki.dwFlags = KEYEVENTF_KEYUP; // Simulate releasing the Shift key
    //SendInput(1, &input, sizeof(INPUT));
    //Sleep(100);
    //SendInput(1, &input, sizeof(INPUT));


    // Send keys to press control-alt-delete - migrated from old code.
    // This interactive secure attention sequence doesn't work anymore.
    // Starting with Windows Vista, GINA was deprecated and replaced by 
    // Credential Providers.
    // 
    //INPUT inputs[4] = { 0 };
    //inputs[0].type = INPUT_KEYBOARD;
    //// Control key down 
    //inputs[0].ki.wVk = VK_CONTROL;  
    //inputs[1].type = INPUT_KEYBOARD;
    //// Alt key down 
    //inputs[1].ki.wVk = VK_MENU; 
    //inputs[2].type = INPUT_KEYBOARD;
    //// Delete key down    
    //inputs[2].ki.wVk = VK_DELETE; 
    //inputs[3].type = INPUT_KEYBOARD;
    //inputs[3].ki.wVk = VK_DELETE; 
    //// Delete key up  
    //inputs[3].ki.dwFlags = KEYEVENTF_KEYUP;
    //// Alt key up
    //inputs[2].ki.dwFlags = KEYEVENTF_KEYUP; 
    //// Control key up   
    //inputs[1].ki.dwFlags = KEYEVENTF_KEYUP; 
    //SendInput(4, inputs, sizeof(INPUT));
    //Sleep(100); 

    //Call taskman
    //SendMessage(HWND_BROADCAST, WM_SYSCOMMAND, SC_TASKLIST, 0);

    // Simulate pressing 4587966
    //INPUT input2 = { 0 };
    //input2.type = INPUT_KEYBOARD;
    
    // Not using virtual key codes, scan codes only
    //input2.ki.wVk = 0; 
    
    //input2.ki.dwFlags = KEYEVENTF_SCANCODE;
    //input2.ki.wScan = 0x34; //scan code '4'
    //SendInput(1, &input2, sizeof(INPUT)); 
    //Sleep(100); 
    //input2.ki.wScan = 0x35; //'5'
    //SendInput(1, &input2, sizeof(INPUT));
    //Sleep(100); 
    //input2.ki.wScan = 0x38; //'8'
    //SendInput(1, &input2, sizeof(INPUT));
    //Sleep(100); 
    //input2.ki.wScan = 0x37; //'7'
    //SendInput(1, &input2, sizeof(INPUT));
    //Sleep(100);
    //input2.ki.wScan = 0x39; //'9'
    //SendInput(1, &input2, sizeof(INPUT));
    //Sleep(100); 
    //input2.ki.wScan = 0x36; //'6'    
    //SendInput(1, &input2, sizeof(INPUT));
    //Sleep(100); 
    //SendInput(1, &input2, sizeof(INPUT)); //sending '6' again...
    //Sleep(100);
     //Reset scan code to 0 for "key up"
    //input2.ki.wScan = 0x00;
    //input2.ki.dwFlags = KEYEVENTF_KEYUP;
    //SendInput(1, &input2, sizeof(INPUT)); 
    //Sleep(100);

    //control-shit-esc
    //keybd_event(VK_LCONTROL, 0, 0, 0);
    //keybd_event(VK_LSHIFT, 0, 0, 0);
    //keybd_event(VK_ESCAPE, 0, 0, 0);
    //keybd_event(VK_ESCAPE, 0, KEYEVENTF_KEYUP, 0);
    //keybd_event(VK_LSHIFT, 0, KEYEVENTF_KEYUP, 0);
    //keybd_event(VK_LCONTROL, 0, KEYEVENTF_KEYUP, 0);

    powerprof::InternalDebugit(L"[UserActivitySimulation] Last resort - simulated user activity to wake the system.");
    powerprof::InternalDebugit(L"[UserActivitySimulation] Action Ended.");
}



//-----------------------------------------------------------------------------
// Function: SystemTimeToAbsolute
// Converts SYSTEMTIME to UTC LARGE_INTEGER ticks. Need this to properly create timers
//-----------------------------------------------------------------------------
BOOL SystemTimeToAbsolute(const SYSTEMTIME& stLocal, LARGE_INTEGER& out)
{
    powerprof::InternalDebugit(L"[SleepAPC] started");

    FILETIME ftLocal, ftUtc;

    powerprof::InternalDebugit(L"[SystemTimeToFileTime] started");
    powerprof::InternalDebugit(L"[LocalFileTimeToFileTime] started, no ending status = [OK]");

    if (!SystemTimeToFileTime(&stLocal, &ftLocal) ||
        !LocalFileTimeToFileTime(&ftLocal, &ftUtc))
    {
        powerprof::InternalDebugit(L"[SystemTimeToFileTime] ended");
        powerprof::InternalDebugit(L"[LocalFileTimeToFileTime] ended");
        return (false);
    }

    ULARGE_INTEGER ui;
    ui.LowPart = ftUtc.dwLowDateTime;
    ui.HighPart = ftUtc.dwHighDateTime;
    out.QuadPart = static_cast<LONGLONG>(ui.QuadPart);
    
    powerprof::InternalDebugit(L"[SleepAPC] out.QuadPart: %llu", out.QuadPart);
    powerprof::InternalDebugit(L"[SleepAPC] ended");
    powerprof::InternalDebugit(L"[SleepAPC] ended");
    return (true);
}

//-----------------------------------------------------------------------------
// Callback: SleepAPC
// Invoked by the timer tickers to initiate the selected APC sleep mode.
// APC, or APCI - Advanced configuration Power Interface 
//-----------------------------------------------------------------------------
VOID CALLBACK SleepAPC(LPVOID, DWORD, DWORD)
{
    powerprof::InternalDebugit(L"[SleepAPC] Invoked");

    HANDLE hToken;
    TOKEN_PRIVILEGES tkp = {};
    
    if (OpenProcessToken(GetCurrentProcess(),
        TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY,
        &hToken))
    {
        LookupPrivilegeValue(NULL, SE_SHUTDOWN_NAME, &tkp.Privileges[0].Luid);

        tkp.PrivilegeCount = 1;
        tkp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        
        AdjustTokenPrivileges(hToken, FALSE, &tkp, 0, NULL, NULL);
        
        CloseHandle(hToken);
    }

    powerprof::SupportedPowerStates sps = GetSupportedPowerStates();

    powerprof::SleepMode sleepMode = powerprof::g_preferredMode;

    if (sleepMode == powerprof::SleepMode::Auto)
    {
        //Mode fallback - here's the order: S4 -> S3 -> Modern
        //..and "Modern" hasn't been figured out now, but hoping
        //OS will tak control of this.
        if (sps.hibernateS4) sleepMode = powerprof::SleepMode::S4;
            else if (sps.sleepS3) sleepMode = powerprof::SleepMode::S3;
                else if (sps.modernStandby) sleepMode = powerprof::SleepMode::Modern;
    }

    switch (sleepMode)
    {
        case powerprof::SleepMode::Modern:
            if (sps.modernStandby)
                SetSuspendState(FALSE, FALSE, FALSE);
            else
                powerprof::InternalDebugit(L"[SleepAPC] Modern unavailable");
            break;

        case powerprof:: SleepMode::S3:
            if (sps.sleepS3) SetSuspendState(FALSE, FALSE, FALSE);
            else powerprof::InternalDebugit(L"[SleepAPC] S3 unavailable");
            break;

        case powerprof::SleepMode::S4:
            if (sps.hibernateS4) SetSuspendState(TRUE, FALSE, FALSE);
            else powerprof::InternalDebugit(L"[SleepAPC] S4 unavailable");
            break;

        default:
            powerprof::InternalDebugit(L"[SleepAPC] No supported mode");
    }
}

//-----------------------------------------------------------------------------
// Function: ScheduleSleepThenWake
// Creates timers, figures out the sleep states ordering, clean up after wake timers
// and finally restores monitor
//-----------------------------------------------------------------------------
bool ScheduleSleepThenWake(const SYSTEMTIME& stSleepAt, const SYSTEMTIME& stWakeAt)
{
    powerprof::InternalDebugit(L"ScheduleSleepThenWake start");

    LARGE_INTEGER liSleep = {}, liWake = {};

    if (!SystemTimeToAbsolute(stSleepAt, liSleep) ||
        !SystemTimeToAbsolute(stWakeAt, liWake))
    {
        powerprof::InternalDebugit(L"Invalid SYSTEMTIME conversion");
        //FudgeMonitorPower(GetConsoleWindow(), FALSE);
        return (false);
    }

    //Checking: wake is > sleep!
    if (liWake.QuadPart <= liSleep.QuadPart) 
    {
        powerprof::InternalDebugit(L"Error: Wake time <= sleep time; aborting...");
        
        std::wcerr << L"Error: wake tmer must follow sleep timer.\n";
        
        //FudgeMonitorPower(GetConsoleWindow(), FALSE);
        return (false);
    }

    //timer creation 
    HANDLE hWake = CreateWaitableTimer(nullptr, TRUE, nullptr);
    HANDLE hSleep = CreateWaitableTimer(nullptr, TRUE, nullptr);

    if (!hWake || !hSleep) 
    {
        powerprof::InternalDebugit(L"Failed to create timers");

        if (hWake)  CloseHandle(hWake);
        if (hSleep) CloseHandle(hSleep);

        //FudgeMonitorPower(GetConsoleWindow(), FALSE);
        return (false);
    }

    if ( !SetWaitableTimer(hWake, &liWake, 0, nullptr, nullptr, TRUE) ||
         !SetWaitableTimer(hSleep, &liSleep, 0, SleepAPC, nullptr, FALSE))
    {
        LogLastError(L"SetWaitableTimer");
        CloseHandle(hWake);
        CloseHandle(hSleep);
        
        //FudgeMonitorPower(GetConsoleWindow(), FALSE);
        return (FALSE);
    }

    //WAIT!~ For the SleepAPC() func... 
    SleepEx(INFINITE, TRUE);
    // -THEN wake...
    WaitForSingleObject(hWake, INFINITE);

    DelayOnNowReset();
    powerprof::InternalDebugit(L"[ScheduleSleepThenWake] DelayOnNowReset() [OK]");

    UserActivitySimulation();
    powerprof::InternalDebugit(L"[ScheduleSleepThenWake] UserActivitySimulation() [OK]");

    CloseHandle(hWake);
    CloseHandle(hSleep);

    //FudgeMonitorPower(GetConsoleWindow(), FALSE);
    powerprof::InternalDebugit(L"ScheduleSleepThenWake end");
    return (true);
}


//-----------------------------------------------------------------------------
// Function: ParseDateTimeCmd
// Parses YYYY-MM-DD_HH:MM into SYSTEMTIME
// Disabling for now. Other time formats cannot be supported with this func.
//  TESTING only!
//-----------------------------------------------------------------------------
//bool ParseDateTimeCmd(const wchar_t* arg, SYSTEMTIME& out)
//{
//    int year, month, day, hour, min;
//    //swscanf_s has to match up the five elements of DT
//    if (swscanf_s(arg, L"%4d-%2d-%2d_%2d:%2d", &year, &month, &day, &hour, &min) == 5) 
//    {
//        out = {};
//        out.wYear = year;
//        out.wMonth = month;
//        out.wDay = day;
//        out.wHour = hour;
//        out.wMinute = min;
//        out.wSecond = 0;
//        return (true);
//    }
//    return (false);
//}





/// <summary>
/// GetWakeTimerStatus - gets the status of wake timers on the system.
/// 
/// Note - If wake timers are "disabled" or set wth "important wake timers only"
/// then the sleep states will not work. The need in finding out the status 
/// 
/// TODO: This only prints out the status of wake timers. This function
/// should return a value 0-2
/// </summary>
void GetWakeTimerStatus()
{
    GUID* scheme;
    DWORD acValue, dcValue;

    if (PowerGetActiveScheme(NULL, &scheme) == ERROR_SUCCESS) 
    {
        PowerReadACValueIndex(NULL, scheme, &GUID_SLEEP_SUBGROUP, &GUID_ALLOW_RTC_WAKE, &acValue);
        PowerReadDCValueIndex(NULL, scheme, &GUID_SLEEP_SUBGROUP, &GUID_ALLOW_RTC_WAKE, &dcValue);

        std::cout << "Wake Timer Status:\n";

        // Checking plugged-in state
        if (acValue == 0) 
            std::cout << " - Plugged in: Disabled (Hibernate will NOT work with wake timers)\n";
        else if (acValue == 1) 
            std::cout << " - Plugged in: Enabled (Hibernate CAN work with wake timers)\n";
        else if (acValue == 2) 
            std::cout << " - Plugged in: Important wake timers only (Hibernate CANNOT work with wake timers)\n";

        // Checking battery state
        if (dcValue == 0) 
            std::cout << " - On battery: Disabled (Hibernate will NOT work with wake timers)\n";
        else if (dcValue == 1) 
            std::cout << " - On battery: Enabled (Hibernate CAN work with wake timers)\n";
        else if (dcValue == 2) 
            std::cout << " - On battery: Important wake timers only (Hibernate CANNOT work with wake timers)\n";
    }
}

//Modify Wake timers on system
// (option)
// 0 - Disable wake timers
// 1 - Enable wake timers
// 2 - Allow important wake timers only
// (optionACDC)
// 0 - Set wake timers for plugged-in only.
// 1 - Set wake timers for battery only
// 2 - Set wake timers for both plugged-in and battery.
// default case: Enable wake timers for both plugged-in and battery.

/*
int option = std::stoi(argv[1]);
int optionACDC = std::stoi(argv[2]);

if (option < 0 || option > 2 || optionACDC < 0 || optionACDC > 2) 
{
    std::cerr << "Invalid input values!\n";
    return (1);
}

if (!SetWakeTimerStatus(option, optionACDC)) 
{
    return (1); 
}

option (0: Disabled, 1: Enabled, 2: Important wake timers only)
optionACDC (0: Plugged-in only, 1: Battery only, 2: Both)
*/


/// <summary>
/// SetWakeTimerStatus - Sets the wake timers for AC/DC. If the system needs to get into a sleep state
/// then the timers need to be enabled. "Important wake timers only" or "disabled" will not set the skeeo
/// states.
/// </summary>
/// <param name="option"></param>
/// <param name="optionACDC"></param>
/// <returns></returns>
bool SetWakeTimerStatus(int option, int optionACDC)
{
    GUID* curPowerScheme;

    if (PowerGetActiveScheme(NULL, &curPowerScheme) != ERROR_SUCCESS)
    {
        std::cerr << "Error: Failed to retrieve active power scheme.\n";
        return (FALSE);
    }

    bool success = FALSE;

    switch (optionACDC)
    {
            //AC =  Plugged-in only
        case 0: 
            success = (PowerWriteACValueIndex(NULL, curPowerScheme, &GUID_SLEEP_SUBGROUP, &GUID_ALLOW_RTC_WAKE, option) == ERROR_SUCCESS);
            break;

            //DC = Battery only
        case 1: 
            success = (PowerWriteDCValueIndex(NULL, curPowerScheme, &GUID_SLEEP_SUBGROUP, &GUID_ALLOW_RTC_WAKE, option) == ERROR_SUCCESS);
            break;

            // Both AC/DC (plugged-in and battery)
        case 2: 
            success = (PowerWriteACValueIndex(NULL, curPowerScheme, &GUID_SLEEP_SUBGROUP, &GUID_ALLOW_RTC_WAKE, option) == ERROR_SUCCESS) &&
                      (PowerWriteDCValueIndex(NULL, curPowerScheme, &GUID_SLEEP_SUBGROUP, &GUID_ALLOW_RTC_WAKE, option) == ERROR_SUCCESS);
            break;

            // Default: Enable wake timers for both ac/dc
        default: 
            success = (PowerWriteACValueIndex(NULL, curPowerScheme, &GUID_SLEEP_SUBGROUP, &GUID_ALLOW_RTC_WAKE, 1) == ERROR_SUCCESS) &&
                      (PowerWriteDCValueIndex(NULL, curPowerScheme, &GUID_SLEEP_SUBGROUP, &GUID_ALLOW_RTC_WAKE, 1) == ERROR_SUCCESS);
            break;
    }

    if (success && PowerSetActiveScheme(NULL, curPowerScheme) == ERROR_SUCCESS)
    {
        std::cout << "Wake timer setting updated to: " << (option == 0 ? "Disabled" : (option == 1 ? "Enabled" : "Important wake timers only")) << "\n";
        return (true);
    }
    else
    {
        std::cerr << "Error: Failed to update wake timer settings.\n";
        return (false);
    }
}


#pragma region WIFI stuff

//std::wstring GetCurrentWiFiSSID() 
//{
//    HANDLE hClient = NULL;
//    DWORD dwVersion;
//    PWLAN_INTERFACE_INFO_LIST pIfList = NULL;
//    PWLAN_CONNECTION_ATTRIBUTES pConnectInfo = NULL;
//    DWORD dwSize = sizeof(WLAN_CONNECTION_ATTRIBUTES);
//    std::wstring ssid = L""; 
//
//    if (WlanOpenHandle(2, NULL, &dwVersion, &hClient) == ERROR_SUCCESS) 
//    {
//        if (WlanEnumInterfaces(hClient, NULL, &pIfList) == ERROR_SUCCESS) 
//        {
//            for (DWORD i = 0; i < pIfList->dwNumberOfItems; i++) 
//            {
//                DWORD dwResult = WlanQueryInterface(hClient, &pIfList->InterfaceInfo[i].InterfaceGuid,
//                    wlan_intf_opcode_current_connection, NULL, &dwSize,
//                    (PVOID*)&pConnectInfo, NULL);
//                if (dwResult == ERROR_SUCCESS) {
//                    std::wcout << L"Connected Wi-Fi SSID: " << pConnectInfo->strProfileName << std::endl;
//                }
//            }
//        }
//        WlanFreeMemory(pConnectInfo);
//        WlanFreeMemory(pIfList);
//        WlanCloseHandle(hClient, NULL);
//    }
//
//    return (ssid);
//}




/// <summary>
///  GetCurrentWiFiSSID - Gets the current connected WiFi SSID Name. Requirements are the network must have been previously authenticated.
/// </summary>
/// <returns>tuple of the Wifi SSID and if connected or not</returns>
/// Example:
/// std::tuple<std::wstring, bool> result = GetCurrentWiFiSSID();
/// std::wstring currentSSID = std::get<0>(result);
/// bool isConnected = std::get<1>(result);
std::tuple<std::wstring, bool> GetCurrentWiFiSSID()
{
    powerprof::InternalDebugit(L"[GetCurrentWiFiSSID] Action Started");
    
    HANDLE hClient = NULL;
    DWORD dwMaxClient = 2;
    DWORD dwCurVersion = 0;
    PWLAN_INTERFACE_INFO_LIST pIfList = NULL;
    PWLAN_CONNECTION_ATTRIBUTES pConnectInfo = NULL;
    DWORD dwSize = sizeof(WLAN_CONNECTION_ATTRIBUTES);

    std::wstring ssid = L"";
    bool isConnected = FALSE;

    //open handle and enumerate through devices
    if (WlanOpenHandle(dwMaxClient, nullptr, &dwCurVersion, &hClient) != ERROR_SUCCESS)
    {
        powerprof::InternalDebugit(L" WlanOpenHandle() failed. ");
        return { L"", FALSE };
    }

    if (WlanEnumInterfaces(hClient, nullptr, &pIfList) != ERROR_SUCCESS)
    {
        WlanCloseHandle(hClient, nullptr);
        powerprof::InternalDebugit(L" WlanEnumInterfaces() failed. ");
        return { L"", FALSE };
    }


    // Interfaces live here -> C:\\ProgramData\\Microsoft\\Wlansvc\\Profiles\\Interfaces\\
    // For each interface....
    for (DWORD i = 0; i < pIfList->dwNumberOfItems; ++i)
    {
        PWLAN_CONNECTION_ATTRIBUTES pConnectInfo = nullptr;
        DWORD dwDataSize = 0;
        WLAN_OPCODE_VALUE_TYPE opCode = wlan_opcode_value_type_invalid;

        //..query each one...
        DWORD dwResult = WlanQueryInterface(
                                            hClient,
                                            &pIfList->InterfaceInfo[i].InterfaceGuid,
                                            wlan_intf_opcode_current_connection,
                                            nullptr,
                                            &dwDataSize,
                                            reinterpret_cast<PVOID*>(&pConnectInfo),
                                            &opCode
                                        );

        if (dwResult == ERROR_SUCCESS && pConnectInfo)
        {
            // ..see if they're connectd....
            if (pConnectInfo->isState == wlan_interface_state_connected)
            {
                //..if so... get SSID bytes out of the DOT11_SSID struct
                // https://learn.microsoft.com/en-us/windows/win32/nativewifi/dot11-ssid
                const auto& dot11Ssid = pConnectInfo->wlanAssociationAttributes.dot11Ssid;
                
                ssid.clear();

                for (DWORD j = 0; j < dot11Ssid.uSSIDLength; ++j)
                {
                    //powerprof::InternalDebugit(L"  dot11Ssid.ucSSID -> Rotating: %c", static_cast<wchar_t>(dot11Ssid.ucSSID[j]));
                    ssid.push_back(static_cast<wchar_t>(dot11Ssid.ucSSID[j]));
                }
                isConnected = TRUE;
                WlanFreeMemory(pConnectInfo);

                //...from this point, we found what we're looking for...
                break;
            }
            WlanFreeMemory(pConnectInfo);
        }
        else
            powerprof::InternalDebugit(L" pConnectInfo - null, !ERROR_SUCCESS ");
    }

    if (pIfList) WlanFreeMemory(pIfList);

    WlanCloseHandle(hClient, nullptr);

    powerprof::InternalDebugit(L"Detected: %ls", ssid.c_str());
    powerprof::InternalDebugit(L"[GetCurrentWiFiSSID] Action Ended");
    return { ssid, isConnected };
}




/// <summary>
/// Reconnects to a WiFi SSID previously authenticated on the system
/// </summary>
/// <param name="ssid"></param>
/// Note: all authenticated networks are stored at this location: C:\\ProgramData\\Microsoft\\Wlansvc\\Profiles\\Interfaces\\
/// 
/// Example:
/// std::tuple<std::wstring, bool> result = GetCurrentWiFiSSID();
/// std::wstring currentSSID = std::get<0>(result);
/// bool isConnected = std::get<1>(result);
//
/// TODO: Return type void, should return reason why fail.
void ReconnectWiFi(const std::wstring& ssid)
{
    powerprof::InternalDebugit(L"[ReconnectWiFi] Action Started: %ls", ssid.c_str());

    HANDLE hClient = NULL;
    DWORD dwMaxClient = 2, dwVersion = 0;
    PWLAN_INTERFACE_INFO_LIST pIfList = nullptr;

    if (WlanOpenHandle(dwMaxClient, nullptr, &dwVersion, &hClient) != ERROR_SUCCESS) 
    {
        powerprof::InternalDebugit(L"WlanOpenHandle() failed");
        return;
    }

    if (WlanEnumInterfaces(hClient, nullptr, &pIfList) != ERROR_SUCCESS) 
    {
        powerprof::InternalDebugit(L"WlanEnumInterfaces() failed");
        WlanCloseHandle(hClient, nullptr);
        return;
    }

    for (DWORD i = 0; i < pIfList->dwNumberOfItems; ++i)
    {
        WlanScan(hClient, &pIfList->InterfaceInfo[i].InterfaceGuid, NULL, NULL, NULL);
        Sleep(200);

        WLAN_CONNECTION_PARAMETERS params = {};
        params.wlanConnectionMode = wlan_connection_mode_profile;
        params.strProfile = ssid.c_str();
        params.dot11BssType = dot11_BSS_type_any;
        params.dwFlags = 0;

        powerprof::InternalDebugit(L"Attempting WlanConnect() with profile %ls", params.strProfile);

        //TODO: get better return vals.
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wlanapi/nf-wlanapi-wlanconnect
        DWORD retVal = WlanConnect(
                                hClient,
                                &pIfList->InterfaceInfo[i].InterfaceGuid,
                                &params,
                                nullptr
                            );

        if (retVal == ERROR_SUCCESS)
            powerprof::InternalDebugit(L"WlanConnect() succeeded");
        else
            powerprof::InternalDebugit(L"WlanConnect() failed: %u", retVal);
    }

    WlanFreeMemory(pIfList);
    WlanCloseHandle(hClient, nullptr);

    powerprof::InternalDebugit(L"[ReconnectWiFi] Action Ended");
}


#pragma endregion wifi stuff



#pragma region sign-on options stuff


//Ensures proper error handling and reports success / failure.
//
//SetSignOnOption(false, 0); // Disable sign-on for battery mode
//SetSignOnOption(true, 1);  // Enable sign-on for plugged-in mode
//SetSignOnOption(false, 2); // Disable sign-on for both AC & DC

/*-----------------------------------------------------------------------------
    optionACDC : 0 = Battery (DC) | 1 = Plugged-in (AC) | 2 = both
-----------------------------------------------------------------------------*/
bool SetSignOnOption(bool enable, int optionACDC)
{
    GUID* scheme = nullptr;
    if (PowerGetActiveScheme(nullptr, &scheme) != ERROR_SUCCESS) 
    {
        std::cerr << "Error: couldn't obtain active power scheme\n";
        return false;
    }

    DWORD idx = enable ? 1 : 0;
    bool ok = false;

    switch (optionACDC) 
    {
        case 0: // DC only
            ok = (PowerWriteDCValueIndex( nullptr, 
                                          scheme,
                                          &GUID_SUB_NONE,
                                          &GUID_CONSOLE_LOCK, 
                                          idx) == ERROR_SUCCESS);
            break;
        case 1: // AC only
            ok = (PowerWriteACValueIndex( nullptr,
                                          scheme,
                                          &GUID_SUB_NONE,
                                          &GUID_CONSOLE_LOCK,
                                          idx) == ERROR_SUCCESS);
            break;
        case 2: // both
            ok = (PowerWriteACValueIndex( nullptr,
                                          scheme,
                                          &GUID_SUB_NONE, 
                                          &GUID_CONSOLE_LOCK, 
                                          idx) == ERROR_SUCCESS) &&
                                           (PowerWriteDCValueIndex( nullptr, 
                                                                    scheme,
                                                                    &GUID_SUB_NONE, 
                                                                    &GUID_CONSOLE_LOCK,
                                                                    idx) == ERROR_SUCCESS);
            break;
        default:
            std::cerr << "Invalid optionACDC parameter\n";
    }

    if (ok)
        ok = (PowerSetActiveScheme(nullptr, scheme) == ERROR_SUCCESS);

    LocalFree(scheme);               // release handle from PGAS
    return ok;
}


//#include <windows.h>
//#include <powrprof.h>
//#include <iostream>

//Reads the current sign - on setting for AC(plugged - in) and DC(battery).
//
//Handles both power modes separately or together(optionACDC == 2).
//
//Returns 1 (enabled) or 0 (disabled) for single mode checks.
//
//Prints values for both AC / DC if checking both at once.

//int batteryState = GetSignOnOption(0); // Get sign-on requirement for battery mode
//int pluggedInState = GetSignOnOption(1); // Get sign-on requirement for plugged-in mode
//GetSignOnOption(2); // Display both states

/// <summary>
/// Returns
/// </summary>
/// <param name="optionACDC"></param>
/// <returns></returns>
/// 
/// TODO: 
/// -Needs more testing for the value indexes
/// -This func was written for console R&D, needs to provide more data in a struct.
int GetSignOnOption(int optionACDC)
{
    //Magic: https://learn.microsoft.com/en-us/windows/win32/api/powrprof/nf-powrprof-powerreaddcvalueindex
    GUID* scheme = nullptr;
    
    if (PowerGetActiveScheme(nullptr, &scheme) != ERROR_SUCCESS) 
    {
        std::cerr << "Error: couldn�t obtain active power scheme\n";
        return -1;
    }

    DWORD acVal = 0, dcVal = 0;
    bool updateSuccess = false;

    switch (optionACDC) 
    {
        //DC
        case 0: 
                updateSuccess = (PowerReadDCValueIndex( nullptr, 
                                                        scheme,
                                                        &GUID_SUB_NONE,
                                                        &GUID_CONSOLE_LOCK,
                                                        &dcVal) == ERROR_SUCCESS);
                break;

        // AC
        case 1: 
            updateSuccess = (PowerReadACValueIndex( nullptr, 
                                                    scheme,
                                                    &GUID_SUB_NONE,
                                                    &GUID_CONSOLE_LOCK,
                                                    &acVal) == ERROR_SUCCESS);
            break;

    //We do both!
        case 2: 
            updateSuccess = (PowerReadACValueIndex(nullptr,
                scheme,
                &GUID_SUB_NONE,
                &GUID_CONSOLE_LOCK,
                &acVal) == ERROR_SUCCESS) &&
                            (PowerReadDCValueIndex( nullptr, 
                                scheme,
                                &GUID_SUB_NONE,
                                &GUID_CONSOLE_LOCK,
                                &dcVal) == ERROR_SUCCESS);

            std::cout << "\nPlugged-in : " << (acVal ? "Enabled" : "Disabled") << "\n"
                << "Battery    : " << (dcVal ? "Enabled" : "Disabled") << "\n";
            
            LocalFree(scheme);
            return (updateSuccess ? 2 : -1);

        default:
            std::cerr << "Invalid optionACDC parameter\n";
            LocalFree(scheme);
            return (- 1);
    }

    LocalFree(scheme);

    //if (!updateSuccess) return 1;
    //return ((optionACDC ? acVal : dcVal);

    //TODO: Needs more testing for the value indexes
    return (updateSuccess ? (optionACDC ? acVal : dcVal) : -1);
}

//SetSignOnOption(false, 2);   // disable sign-in prompt for both AC & DC
//int dc = GetSignOnOption(0); // query battery state
#pragma endregion sign-on options stuff



#pragma region logging stuff
POWERPROF_API void LogInfo(const wchar_t* fmt, ...)
{
    va_list ap; va_start(ap, fmt);
    Logger::Instance().LogV(LogSeverity::Info, fmt, ap);
    va_end(ap);
}
POWERPROF_API void LogWarn(const wchar_t* fmt, ...)
{
    va_list ap; va_start(ap, fmt);
    Logger::Instance().LogV(LogSeverity::Warn, fmt, ap);
    va_end(ap);
}
POWERPROF_API void LogError(const wchar_t* fmt, ...)
{
    va_list ap; va_start(ap, fmt);
    Logger::Instance().LogV(LogSeverity::Error, fmt, ap);
    va_end(ap);
}
POWERPROF_API void LogDebug(const wchar_t* fmt, ...)
{
    va_list ap; va_start(ap, fmt);
    Logger::Instance().LogV(LogSeverity::Debug, fmt, ap);
    va_end(ap);
}

// one-time initialisation
POWERPROF_API void InitLogging(const wchar_t* path)
{
    powerprof::Logger::Instance().SetLogFilePath(path);
}

POWERPROF_API void SetLogRotationSize(std::size_t mb)
{
    powerprof::Logger::Instance().SetRotationSizeMB(mb);
}

POWERPROF_API void SetMaxArchivedLogs(std::size_t count)
{
    powerprof::Logger::Instance().SetMaxArchivedLogs(count);
}
#pragma endregion logging stuff




} // namespace powerprof





// entry point
BOOL APIENTRY DllMain(HMODULE hModule,
    DWORD  ulReason,
    LPVOID lpReserved
)
{
    switch (ulReason)
    {
    case DLL_PROCESS_ATTACH:
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}



// Functions that give infromation about options and flags.
// Format the output/logging and remove all wcout()s
// 
//    GetWakeTimerStatus();
//       GetSignOnOption(2);

//       In the main section of parameters:
//          std::wcout << L"Detected: modern=" << (sps.modernStandby ? L"Yes" : L"No")
//                << L", s3=" << (sps.sleepS3 ? L"Yes" : L"No")
//                << L", s4=" << (sps.hibernateS4 ? L"Yes" : L"No")
//                << L", rtcWake=" << (sps.rtcWake ? L"Yes" : L"No") << L"\n";

//    std::tuple<std::wstring, bool> result = GetCurrentWiFiSSID();

// SupportedPowerStates sps = GetSupportedPowerStates();