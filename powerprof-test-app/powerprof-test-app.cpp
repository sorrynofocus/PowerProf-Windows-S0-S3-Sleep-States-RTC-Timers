// powerprof-test-app.cpp : This file contains the 'main' function. Program execution begins and ends there.
//
//build: msbuild powerprof-test-app.sln /filelogger /fileloggerparameters:Verbosity=diag
//Configuration Properties > Linker > Input > Additional Dependencies and enter ;$(OutDir)powerprof.lib; in the box(do not overwrite existing text).
#include <iostream>
#include <windows.h>
#include <string>
#include "..\powerprof\power_prof.h"
//#pragma comment(linker, "/LIBPATH:\"$(OutDir)\"")
#pragma comment(lib, "powerprof.lib")

using namespace powerprof;

bool ParseModeCmd(const wchar_t* arg);
void ShowHelp();

bool ParseDateTimeCmd(const wchar_t* arg, SYSTEMTIME& out)
{
    int year, month, day, hour, min;
    //swscanf_s has to match up the five elements of DT
    // Example: 2025-05-24_00:10
    if (swscanf_s(arg, L"%4d-%2d-%2d_%2d:%2d", &year, &month, &day, &hour, &min) == 5)
    {
        out = {};
        out.wYear = year;
        out.wMonth = month;
        out.wDay = day;
        out.wHour = hour;
        out.wMinute = min;
        out.wSecond = 0;
        return (true);
    }
    return (false);
}

bool ParseModeCmd(const wchar_t* arg)
{
    powerprof::LogDebug(L"[ParseModeCmd] Action Started");

    std::wstring s(arg);
    if (s == L"--mode=auto")
    {
        powerprof::g_preferredMode = powerprof::SleepMode::Auto;
        powerprof::LogDebug(L"SleepMode::Auto");
        return (true);
    }

    if (s == L"--mode=modern")
    {
        g_preferredMode = SleepMode::Modern;
        powerprof::LogDebug(L"SleepMode::Modern");
        return true;
    }

    if (s == L"--mode=s3")
    {
        g_preferredMode = SleepMode::S3;
        powerprof::LogDebug(L"SleepMode::S3");
        return true;
    }

    if (s == L"--mode=s4")
    {
        g_preferredMode = SleepMode::S4;
        powerprof::LogDebug(L"SleepMode::S4");
        return true;
    }

    powerprof::LogDebug(L"[ParseModeCmd] Action Ended");
    return (false);
}


void ShowHelp()
{
    std::wcout << LR"(
      Usage:
      TTimeObject.exe --mode=<auto|modern|s3|s4> --test           (sleep now, wake in 60s)
      TTimeObject.exe --mode=<auto|modern|s3|s4> <start> <end>    (YYYY-MM-DD_HH:MM) [Example: 2025-05-24_00:10]
      TTimeObject.exe -h | --help                                 (show this)
      TTimeObject.exe -d | --dump                                 (show System power capabilities)
      TTimeObject.exe -n | --hibernateoff                         (turn off hibernate S4 mode)
      TTimeObject.exe -o | --hibernateon                          (turn on hibernate S4 mode)
      TTimeObject.exe -2 | --acimportantwaketimersonly            (turn on important wake timers only - AC)
      TTimeObject.exe -1 | --acwaketimerson                       (turn on wake timers - AC)
      TTimeObject.exe -e | --showsignon                           (show sign on optios)
      TTimeObject.exe -s | --enablesignon                         (enable sign on option - AC)
      TTimeObject.exe -q | --disablesignon                        (disable sign on option - AC)
      TTimeObject.exe -t | --enablesignondc                         (enable sign on option - DC)
      TTimeObject.exe -u | --disablesignondc                        (disable sign on option - DC)

    Modes:
      auto    - pick best available (S4->S3->modern idle)
      modern  - use Modern Standby (S0 idle)
      s3      - use S3 Sleep (suspend to RAM)
      s4      - use S4 Hibernate (suspend to disk)

    Fallback behavior:
      * auto: tries S4, then S3, then Modern until success
      * explicit mode choice: logs error if the chosen mode is unavailable

      Sleep/Wake up example for S3 power state:
      powerprof-test-app.exe --mode=s3 2025-05-24_00:15 2025-05-24_00:20
    )";
}


int wmain(int argc, wchar_t* argv[])
{
    InitLogging(L"powerconversion.log");
    
    //TODO: Make argument option to enable console.
    Logger::Instance().EnableConsole(false);
    
    SetLogRotationSize(10);
    
    SetMaxArchivedLogs(5);
    
    LogInfo(L"----- power_conversion_project - welcome! ----------");
    
    std::tuple<std::wstring, bool> result = GetCurrentWiFiSSID();
    std::wstring currentSSID = std::get<0>(result);

    bool isConnected = std::get<1>(result);
    //
    //std::wcout << L"\nDetected Wifi: [" << currentSSID << "] Connected? " << (isConnected ? L"Yes" : L"No");

    if (argc > 1 && (wcscmp(argv[1], L"-h") == 0 || wcscmp(argv[1], L"--help") == 0))
    {
        ShowHelp();
        powerprof::LogInfo(L"----- power_conversion_project - completed! ----------\n");
        return (0);
    }

    // Show signon options
    if (argc > 1 && (wcscmp(argv[1], L"-e") == 0 || wcscmp(argv[1], L"--showsignon") == 0))
    {

        powerprof::LogDebug(L"Calling GetSignOnOption(2)\n");
        std::wcout << L"\n";
        
        powerprof::LogDebug(L"retVal [GetSignOnOption(2)] %d", GetSignOnOption(2));

        powerprof::LogDebug(L"GetSignOnOption() - Done");
        powerprof::LogInfo(L"----- power_conversion_project - completed! ----------\n");
        return (0);
    }


    // Enable sign-on for plugged-in mode
    if (argc > 1 && (wcscmp(argv[1], L"-s") == 0 || wcscmp(argv[1], L"--enablesignon") == 0))
    {
        powerprof::LogDebug(L"Calling SetSignOnOption(true, 1)\n");
        
        SetSignOnOption(true, 1);
        
        powerprof::LogDebug(L"SetSignOnOption() - Done");
        powerprof::LogDebug(L"retVal [GetSignOnOption(2)] %d", GetSignOnOption(2));
        
        powerprof::LogInfo(L"----- power_conversion_project - completed! ----------\n");
        return (0);
    }


    // Disable sign-on for plugged-in mode
    if (argc > 1 && (wcscmp(argv[1], L"-q") == 0 || wcscmp(argv[1], L"--disablesignon") == 0))
    {
        powerprof::LogDebug(L"Calling SetSignOnOption(false, 1)\n");
        SetSignOnOption(false, 1);
        powerprof::LogDebug(L"SetSignOnOption() - Done");
        powerprof::LogDebug(L"retVal [GetSignOnOption(2)] %d", GetSignOnOption(2));

        powerprof::LogInfo(L"----- power_conversion_project - completed! ----------\n");
        return (0);
    }


    // Enable sign-on for battery mode
    if (argc > 1 && (wcscmp(argv[1], L"-t") == 0 || wcscmp(argv[1], L"--enablesignondc") == 0))
    {
        powerprof::LogDebug(L"Calling SetSignOnOption(true, 1)\n");

        SetSignOnOption(true, 0);

        powerprof::LogDebug(L"SetSignOnOption() - Done");

        powerprof::LogDebug(L"retVal [GetSignOnOption(2)] %d", GetSignOnOption(2));

        powerprof::LogInfo(L"----- power_conversion_project - completed! ----------\n");
        return (0);
    }


    // Disable sign-on for battery mode
    if (argc > 1 && (wcscmp(argv[1], L"-u") == 0 || wcscmp(argv[1], L"--disablesignondc") == 0))
    {
        powerprof::LogDebug(L"Calling SetSignOnOption(false, 1)\n");
        SetSignOnOption(false, 0);
        powerprof::LogDebug(L"SetSignOnOption() - Done");
        powerprof::LogDebug(L"retVal [GetSignOnOption(2)] %d", GetSignOnOption(2));

        powerprof::LogInfo(L"----- power_conversion_project - completed! ----------\n");
        return (0);
    }


    //Dump power config capabilities
    if (argc > 1 && (wcscmp(argv[1], L"-d") == 0 || wcscmp(argv[1], L"--dump") == 0))
    {
        SupportedPowerStates sps = GetSupportedPowerStates();
        
        std::wcout << L"Detected: modern=" << (sps.modernStandby ? L"Yes" : L"No")
                    << L", s3=" << (sps.sleepS3 ? L"Yes" : L"No")
                    << L", s4=" << (sps.hibernateS4 ? L"Yes" : L"No")
                    << L", rtcWake=" << (sps.rtcWake ? L"Yes" : L"No") << L"\n";

        GetWakeTimerStatus();
        GetSignOnOption(2);

        powerprof::LogDebug(L"----- power_conversion_project - completed! ----------\n");
        return (0);
    }


    //Turn on hibernate S4 mode
    if (argc > 1 && (wcscmp(argv[1], L"-n") == 0 || wcscmp(argv[1], L"--hibernateoff") == 0))
    {
        std::wcout << L"\nTurning OFF hibernate...\n";

        EnsureHibernateEnabled(false);
        GetSupportedPowerStates();

        powerprof::LogDebug(L"----- power_conversion_project - completed! ----------\n");
        return (0);
    }

    //Turn on hibernate S4 mode
    if (argc > 1 && (wcscmp(argv[1], L"-o") == 0 || wcscmp(argv[1], L"--hibernateon") == 0))
    {
        std::wcout << L"\nTurning ON hibernate...\n";
        EnsureHibernateEnabled(true);
        GetSupportedPowerStates();

        powerprof::LogDebug(L"----- power_conversion_project - completed! ----------\n");
        return (0);
    }

    //Allow important wake timers for plugged in (AC)
    if (argc > 1 && (wcscmp(argv[1], L"-2") == 0 || wcscmp(argv[1], L"--acimportantwaketimersonly") == 0))
    {
        std::wcout << L"\nTurning OFF wake timers for AC (plugged in)...\n";
        
        SetWakeTimerStatus(2, 0);
        GetWakeTimerStatus();
        GetSupportedPowerStates();

        powerprof::LogDebug(L"----- power_conversion_project - completed! ----------\n");
        return (0);
    }


    //Turn on wake timers for plugged in (AC)
    if (argc > 1 && (wcscmp(argv[1], L"-1") == 0 || wcscmp(argv[1], L"--acwaketimerson") == 0))
    {
        std::wcout << L"\nTurning ON wake timers for AC (plugged in)...\n";
        
        SetWakeTimerStatus(1, 0);
        GetWakeTimerStatus();
        GetSupportedPowerStates();

        powerprof::LogDebug(L"----- power_conversion_project - completed! ----------\n");
        return (0);
    }

    SupportedPowerStates sps = GetSupportedPowerStates();

    std::wcout << L"Detected: modern=" << (sps.modernStandby ? L"Yes" : L"No")
                << L", s3=" << (sps.sleepS3 ? L"Yes" : L"No")
                << L", s4=" << (sps.hibernateS4 ? L"Yes" : L"No")
                << L", rtcWake=" << (sps.rtcWake ? L"Yes" : L"No") << L"\n";

    if (argc < 3)
    {
        std::wcerr << L"Error: missing arguments.\n";
        ShowHelp();
        return (1);
    }

    int idx = 1;
    if (!ParseModeCmd(argv[idx])) 
    {
        std::wcerr << L"Error: invalid --mode.\n";
        ShowHelp();
        return (1);
    }
    idx++;

    SYSTEMTIME stSleepAt = {}, stWakeAt = {};
    if (idx < argc && wcscmp(argv[idx], L"--test") == 0)
    {
        GetLocalTime(&stSleepAt);

        stWakeAt = stSleepAt;

        //been a minute
        int total = stSleepAt.wHour * 3600 + stSleepAt.wMinute * 60 + stSleepAt.wSecond + 60;

        stWakeAt.wHour = (total / 3600) % 24;
        stWakeAt.wMinute = (total / 60) % 60;
        stWakeAt.wSecond = total % 60;

        std::wcout << L"Test mode: sleeping now, wake in 60s...\n";
        powerprof::LogInfo(L"Test mode: sleeping now, wake in 60s...");
    }
    else if (idx + 1 < argc)
    {
        if (!ParseDateTimeCmd(argv[idx], stSleepAt) 
            || !ParseDateTimeCmd(argv[idx + 1], stWakeAt)) 
        {
            powerprof::LogError(L"Error: too few args.");
            std::wcerr << L"Error: invalid date format.\n";
            ShowHelp();
            return (1);
        }
    }
    else 
    {
        powerprof::LogError(L"Error: too few args.");
        std::wcerr << L"Error: too few args.\n";
        ShowHelp();
        return (1);
    }

    //if ( sup.hibernateS4)
    //if ((sup.hibernateS4) && (!sup.sleepS3))
    if (g_preferredMode == SleepMode::S4)
    {
        if (EnsureHibernateEnabled(true))
            powerprof::LogDebug(L"[main] Hibernate enabled = true");

        if (!CheckHibernateSupport())
        {
            powerprof::LogDebug(L"[main] Hibernate enabled = true, but hiberfile does not exist! hibernate needs to fully turn on and hiberfil.sys needs to be present!");
            std::wcerr << L"Error! hibernate needs to fully turn on and hiberfil.sys needs to be present!\n";
            return (false);
        }
        else
        {
            powerprof::LogDebug(L"[main] Hibernate enabled = true, hiberfil.sys exist! Continuing... ");
            std::wcout << L"Hibernate fully supported!\n";

        }
    }

    if (!ScheduleSleepThenWake(stSleepAt, stWakeAt))
    {
        std::wcerr << L"Failed to schedule sleep/wake.\n";
        return (1);
    }

    powerprof::LogInfo(L"Attempting to re-connect to Wifi SSID %ls", currentSSID.c_str());
    ReconnectWiFi(currentSSID);

    //FudgeMonitorPower(GetConsoleWindow(), false);
    std::wcout << L"Woke up successfully.\n";
    powerprof::LogInfo(L"Woke up successfully.");
    powerprof::LogInfo(L"----- power_conversion_project - completed! ----------\n");

    return (0);
}
