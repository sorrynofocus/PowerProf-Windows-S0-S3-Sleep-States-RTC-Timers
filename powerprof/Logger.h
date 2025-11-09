#pragma once

#ifndef POWERPROF_LOGGER_H_
#define POWERPROF_LOGGER_H_

#include <string>
#include <vector>
#include <mutex>
#include <cstdint>
#include <cstdarg>

//#ifdef LOGGER_EXPORTS
//#  define LOGGER_API __declspec(dllexport)
//#else                          
//#  define LOGGER_API __declspec(dllimport)
//#endif

#ifdef POWERPROF_EXPORTS
#   define POWERPROF_API __declspec(dllexport)
#else
#   define POWERPROF_API __declspec(dllimport)
#endif

namespace powerprof
{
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
    //  A single log record (unused by clients, but kept for clarity)
    //--------------------------------------------------------------
    struct LogEntry
    {
        std::wstring timestamp;
        std::wstring message;
        LogSeverity  severity;
    };

    //--------------------------------------------------------------
    //  Thread-safe log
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
        // ctor/dtor private -> singleton
        Logger(); 
        ~Logger();
        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;

        void RotateLogIfNeeded();
        void CleanupOldLogs();
        std::wstring NowTimestamp() const;
        void WriteLine(const std::wstring& line);

        // data
        std::wstring logFilePath_;
        std::size_t  rotationSizeMB_;
        std::size_t  maxArchivedLogs_;
        bool         console_;
        std::mutex   mutex_;
    };

} // namespace powerprof

extern "C"
{
    POWERPROF_API void LogInfo(const wchar_t* fmt, ...);
    POWERPROF_API void LogWarn(const wchar_t* fmt, ...);
    POWERPROF_API void LogError(const wchar_t* fmt, ...);
    POWERPROF_API void LogDebug(const wchar_t* fmt, ...);
    POWERPROF_API void InitLogging(const wchar_t* path);
    POWERPROF_API void SetLogRotationSize(std::size_t mb);
    POWERPROF_API void SetMaxArchivedLogs(std::size_t count);
}
#endif // POWERPROF_LOGGER_H_

