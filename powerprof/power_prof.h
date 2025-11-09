#ifdef POWERPROF_EXPORTS
#   define POWERPROF_API __declspec(dllexport)
#else
#   define POWERPROF_API __declspec(dllimport)
#endif

#pragma once
//#include "pch.h"

//CHANGE void to VOID, bool to BOOL and use CALLBACK if needed!




#include <mutex> //framworks.h has this but if we import, we'll need it.

#pragma region sign-on options stuff
// This is some secret sauce  -and took some time discovering. 
// Bare with me. The DEFINE_GUID() has a purpose! 

// Idea was to enable automatic logins after waking up timers. 
// This seems like a more secure way of allowing the option
// to not require a password at login.
// 
// There are several ways, but aren't as secure, and I will list those I've 
// worked with in the past:
// 
// Reg settings:
// HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows\CurrentVersion\Policies\System
// Set DisableLockWorkstation to 1 to prevent lock screen after wake.
//
// So... I started to dig back into my old code, to try this- but it may not be
// promising. Adding for clarity:
// 
// May be possible to use the old "hack" to prevent lock screen from happening:
// SystemParametersInfo(SPI_SETSCREENSAVERRUNNING, FALSE, NULL, SPIF_UPDATEINIFILE);
// A reverse is:
// SystemParametersInfo(SPI_SETSCREENSAVEACTIVE, TRUE, NULL, SPIF_UPDATEINIFILE);
// This worked before, but after Windows Vista, GINA was replaced and the credential providors
// do their own litlte magic. Thus, the old hacks don't really work anymore. 
//
// Another option is to mod HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Winlogon
// and configure the keys AutoAdminLogon, DefaultUserName, and DefaultPassword. 
// [HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Winlogon]
//    "AutoAdminLogon" = "1"
//    "DefaultUserName" = "YourUsername"
//    "DefaultPassword" = "YourPassword"
// 
// This still works but the end-user may not have admin privs since HKLM requires 
// elevated ones to mod it. The cons: security; as the reg data is in plain text 
// and not secure. 
//
// But... disabling console lock will do it! This is very similar to the mentioned reg and policy mod
// that gives the option to "require a password on sign in" (or wake up in this case ^_^). This is 
// better security than modding the policy or reg keys.
// 
// The way this works is configuring the power schemes for AC (plugged-in) and DC (battery) directly via 
// PowerWriteACValueIndex() and PowerWriteDCValueIndex() funcs.
// 
// In the CPP file the funcs SetSignOnOption() and GetSignOnOption() are getter and setters
// that rely on these GUIDs, ergo, writing all this. SetSignOnOption() allows the selection 
// of AC(plugged in), DC(battery), or both. Typically, you'd probably want an AC config
// and leave DC alone.
//
// I've tested it with both sleep states S3 and S4. Not tested with modern Standby yet but assume 
// it'll work. There's many other test that need to get done, and I won't list them here.
//
// FINDING this was a bit difficult but a *NICE* gem!
//
// Below, are some of the docs that really help me get there. 
// And, I have to give credit to chat gitpity for ironing out the GUIDs.
// I wasn't aware of DEFINE_GUID macro (a URL is below on that). I should've paid more attention 
// to driver development when I was at SYMC.
// 
// TODO: Scrape these sites! In my experience, people abandon blogs and they tend to disappear after a few years!!!
// https://bitbandit.org/20230217/how-to-disable-windows-auto-sleep-in-ac-mode-with-code/
// https://bitsum.com/known-windows-power-guids
// https://stackoverflow.com/questions/10980920/referencing-guids
// https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/including-guids-in-driver-code

#define INITGUID          // make DEFINE_GUID emit the variables
#include <initguid.h>     // must come *before* any DEFINE_GUID
// Hidden subgroup "SUB_NONE" settings -sneaky
DEFINE_GUID(GUID_SUB_NONE, 0xfea3413e, 0x7e05, 0x4911, 0x9a, 0x71, 0x70, 0x03, 0x31, 0xf1, 0xc2, 0x94);
// power setting to require password at login or waking up.
DEFINE_GUID(GUID_CONSOLE_LOCK, 0x0e796bdb, 0x100d, 0x47d6, 0xa2, 0xd5, 0xf7, 0xd2, 0xda, 0xa5, 0x1f, 0x51);
// DEFINE_GUID(GUID_SYSTEM_SUBGROUP, 0x7ea2e6b3, 0x2e49, 0x4b5b, 0xa0, 0x55, 0x1f, 0x72, 0x3c, 0x1a, 0x1f, 0x5f);
#pragma endregion sign-on options stuff

// C++-only types go outside extern C (reminder!)
namespace powerprof
{
    // Represents the user-preferred option for sleep mode
    enum class SleepMode : int { Auto, Modern, S3, S4 };
    extern POWERPROF_API SleepMode g_preferredMode;

    //Forward declaring struct
    //struct POWERPROF_API SupportedPowerStates;
    struct SupportedPowerStates
    {
        bool modernStandby = false;
        bool sleepS3 = false;
        bool hibernateS4 = false;
        bool rtcWake = false;
    };

    POWERPROF_API std::wstring FormatFileSize(ULONGLONG fileSize);
    void SendKeyString(const std::string& str, bool sendCtrlAlt = true, bool sendEnter = true);
    POWERPROF_API SupportedPowerStates GetSupportedPowerStates();

    // Light WiFi API 
    POWERPROF_API std::tuple<std::wstring, bool> GetCurrentWiFiSSID();
    POWERPROF_API void ReconnectWiFi(const std::wstring& ssid);

    //////////////////////////////////////////////////////////////////////////////
    /// <summary>
    /// this is special stuff trying to get the sign on options disabled.
    /// </summary>
    // subgroup “no-sub-group settings”
    //extern "C" const GUID GUID_SUB_NONE;     

    // setting  “Require password on wake”
    //extern "C" const GUID GUID_CONSOLE_LOCK; 

    // optionACDC : 0 = DC-only, 1 = AC-only, 2 = both
    POWERPROF_API bool SetSignOnOption(bool enable, int optionACDC);
    POWERPROF_API int  GetSignOnOption(int optionACDC);
    //////////////////////////////////////////////////////////////////////////////

    // === Logging API ===
    //POWERPROF_EXPORTS VOID InitLogging(const wchar_t* logFilePath);
    //POWERPROF_EXPORTS VOID SetLogRotationSize(size_t sizeLimitMB);
    //POWERPROF_EXPORTS VOID SetMaxArchivedLogs(size_t maxLogs);
    //POWERPROF_EXPORTS VOID LogInfo(const wchar_t* fmt, ...);
    //POWERPROF_EXPORTS VOID LogWarn(const wchar_t* fmt, ...);
    //POWERPROF_EXPORTS VOID LogError(const wchar_t* fmt, ...);
    //POWERPROF_EXPORTS VOID LogDebug(const wchar_t* fmt, ...);
    //POWERPROF_EXPORTS VOID SaveLogs();
    //POWERPROF_EXPORTS VOID ClearLogs();

    //--------------------------------------------------------------
    //  Message severity
    //--------------------------------------------------------------
    enum class LogSeverity
    {
        Info = 0,
        Warn = 1,
        Error = 2,
        Debug = 3
    };

    //--------------------------------------------------------------
    //  log struct (unused by client-side)
    //--------------------------------------------------------------
    struct LogEntry
    {
        std::wstring timestamp;
        std::wstring message;
        LogSeverity  severity;
    };

    //--------------------------------------------------------------
    //  Thread-safe singleton logger
    //--------------------------------------------------------------
    class POWERPROF_API Logger
    {
    public:
        static Logger& Instance();

        void SetLogFilePath(const std::wstring& path);
        void SetRotationSizeMB(std::size_t mb);     // default 250 MB
        void SetMaxArchivedLogs(std::size_t count); // default 5
        void EnableConsole(bool enable);            // default true

        void Log(LogSeverity sev, const wchar_t* fmt, ...);
        void LogV(LogSeverity sev, const wchar_t* fmt, va_list args);

    private:
        // ctor / dtor private -> singleton
        Logger();
        ~Logger();
        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;

        void RotateLogIfNeeded();
        void CleanupOldLogs();
        std::wstring NowTimestamp() const;
        void WriteLine(const std::wstring& line);

        // data
        std::wstring _logFilePath;
        std::size_t  _rotationSizeMB;
        std::size_t  _maxArchivedLogs;
        bool         _console;
        std::mutex   _mutex;
    };


    POWERPROF_API void LogInfo(const wchar_t* fmt, ...);
    POWERPROF_API void LogWarn(const wchar_t* fmt, ...);
    POWERPROF_API void LogError(const wchar_t* fmt, ...);
    POWERPROF_API void LogDebug(const wchar_t* fmt, ...);
    POWERPROF_API void InitLogging(const wchar_t* path);
    POWERPROF_API void SetLogRotationSize(std::size_t mb);
    POWERPROF_API void SetMaxArchivedLogs(std::size_t count);

    #ifdef __cplusplus
    extern "C"
    {
    #endif
        //extern POWERPROF_API const wchar_t* LOGFILE = L"TTimeObject.log";
        extern POWERPROF_API const wchar_t LOGFILE[];

        // Power/Profile API 
        POWERPROF_API bool SetWakeTimerStatus(int option, int optionACDC);
        POWERPROF_API void GetWakeTimerStatus();
        POWERPROF_API bool CheckHibernateSupport();
        POWERPROF_API void GetHibernateFileInfo();
        POWERPROF_API bool ScheduleSleepThenWake(const SYSTEMTIME& stSleepAt, const SYSTEMTIME& stWakeAt);
        POWERPROF_API void CALLBACK SleepAPC(LPVOID, DWORD, DWORD);
        POWERPROF_API bool SystemTimeToAbsolute(const SYSTEMTIME& stLocal, LARGE_INTEGER& out);
        POWERPROF_API void DelayOnNowReset();
        POWERPROF_API void DelayOnNow();
        POWERPROF_API void FudgeMonitorPower(HWND hwnd, bool powerOff);
        POWERPROF_API bool EnsureHibernateEnabled(bool enable);

        // Utility funcs 
        //POWERPROF_API bool ParseDateTimeCmd(const wchar_t* arg, SYSTEMTIME& out);
        POWERPROF_API void UserActivitySimulation();
        POWERPROF_API void JiggleMouse(int iTimes = 5, bool bIncludeLeftClick = false, int iPixelsMove = 50);


        // Logging - but for windows get last errors.
        POWERPROF_API void LogLastError(const wchar_t* context);
        //POWERPROF_API int InternalDebugit(const wchar_t* fmt, ...);
    #ifdef __cplusplus
    }
    #endif

} //End of namespace