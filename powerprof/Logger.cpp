#include "pch.h"
//#include "Logger.h"
#include "power_prof.h"

// warning C4251: 'powerprof::Logger::logFilePath_': 'std::basic_string<wchar_t,std::char_traits<wchar_t>,std::allocator<wchar_t>>' needs to have dll-interface to be used by clients of 'powerprof::Logger'
//#ifdef _MSC_VER
//template class POWERPROF_API std::basic_string<wchar_t, std::char_traits<wchar_t>, std::allocator<wchar_t>>; 
//#endif

using namespace powerprof;

namespace
{
    // file size in bytes (0 on error)
    uint64_t FileSizeBytes(const std::wstring& file)
    {
        HANDLE hFile = CreateFileW(file.c_str(), 
                                GENERIC_READ,
                                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                nullptr, 
                                OPEN_EXISTING, 
                                FILE_ATTRIBUTE_NORMAL,
                                nullptr);

        if (hFile == INVALID_HANDLE_VALUE) return (0);

        LARGE_INTEGER pLargeInteger{};
        
        BOOL bOK = GetFileSizeEx(hFile, &pLargeInteger);
        
        CloseHandle(hFile);
        
        return (bOK ? static_cast<uint64_t>(pLargeInteger.QuadPart) : 0);
    }

    // path -> directory part C:\dir\file.log -> C:\dir
    std::wstring FilePathSource(const std::wstring& path)
    {
        const std::size_t pos = path.find_last_of(L"\\/");
        return (pos == std::wstring::npos) ? std::wstring() : path.substr(0, pos);
    }

    // path -> basename C:\dir\file.log -> file.log
    std::wstring FileNameOnly(const std::wstring& path)
    {
        const std::size_t pos = path.find_last_of(L"\\/");
        return (pos == std::wstring::npos) ? path : path.substr(pos + 1);
    }
}

//--------------------------------------------------------------
//  Singleton instance
//--------------------------------------------------------------
Logger& Logger::Instance()
{
    static Logger s_inst;
    return (s_inst);
}

//Class defaults
Logger::Logger(): _rotationSizeMB(250),
                  _maxArchivedLogs(5),
                  _console(true)
{
}

//Deconstruct
Logger::~Logger() = default;

//--------------------------------------------------------------
//  Config
//--------------------------------------------------------------
void Logger::SetLogFilePath(const std::wstring& path)
{
    std::lock_guard<std::mutex> lk(_mutex);
    _logFilePath = path;
}

void Logger::SetRotationSizeMB(std::size_t filesize)
{
    std::lock_guard<std::mutex> lk(_mutex);
    _rotationSizeMB = filesize;
}

void Logger::SetMaxArchivedLogs(std::size_t count)
{
    std::lock_guard<std::mutex> lk(_mutex);
    _maxArchivedLogs = count;
}

void Logger::EnableConsole(bool enable) { _console = enable; }

//--------------------------------------------------------------
//  Timestamp helper  (YYYY-MM-DD hh:mm:ss)
//--------------------------------------------------------------
std::wstring Logger::NowTimestamp() const
{
    SYSTEMTIME st;
    GetLocalTime(&st);

    wchar_t buf[32] = L"\0";

    swprintf_s(buf, L"%04d-%02d-%02d %02d:%02d:%02d",
                st.wYear, st.wMonth, st.wDay,
                st.wHour, st.wMinute, st.wSecond);
    return (buf);
}

//--------------------------------------------------------------
//  Core engine logger
//--------------------------------------------------------------
void Logger::WriteLine(const std::wstring& line)
{
    if (_console) wprintf(L"%s\n", line.c_str());

    if (_logFilePath.empty()) return;

    RotateLogIfNeeded();

    std::wofstream wofs(_logFilePath, std::ios::app);
    wofs << line << L'\n';
}

void Logger::Log(LogSeverity sev, const wchar_t* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    LogV(sev, fmt, ap);
    va_end(ap);
}

void Logger::LogV(LogSeverity sev, const wchar_t* fmt, va_list args)
{
    wchar_t msg[1024] =L"\0";
    
    _vsnwprintf_s(msg, _countof(msg), _TRUNCATE, fmt, args);

    static const wchar_t* sevNames[] = { L"INFO", L"WARN", L"ERROR", L"DEBUG" };
    
    std::wstring logLine = L"[" + NowTimestamp() + L"] [" + sevNames[static_cast<int>(sev)] + L"] " + msg;

    std::lock_guard<std::mutex> lk(_mutex);
    WriteLine(logLine);
}

//--------------------------------------------------------------
//  Log rot  
//--------------------------------------------------------------
void Logger::RotateLogIfNeeded()
{
    if (_logFilePath.empty()) return;

    const uint64_t size = FileSizeBytes(_logFilePath);
    
    if (size < _rotationSizeMB * 1024ULL * 1024ULL) return;

    SYSTEMTIME st; GetLocalTime(&st);

    wchar_t rotated[MAX_PATH];
    swprintf_s(rotated, L"%s_%04d%02d%02d_%02d%02d%02d.log",
                _logFilePath.c_str(),
                st.wYear, st.wMonth, st.wDay,
                st.wHour, st.wMinute, st.wSecond);

    MoveFileExW(_logFilePath.c_str(), rotated, MOVEFILE_COPY_ALLOWED);
    
    CleanupOldLogs();
}

void Logger::CleanupOldLogs()
{
    if (_logFilePath.empty()) return;

    const std::wstring logDir = FilePathSource(_logFilePath);
    const std::wstring activeLog = FileNameOnly(_logFilePath);
    const std::wstring allLogs = logDir + L"\\*.log";

    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileW(allLogs.c_str(), &fd);
    
    if (hFind == INVALID_HANDLE_VALUE) return;

    std::vector<std::wstring> archivedLog;

    do
    {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            continue;

        if (fd.cFileName != activeLog)
            archivedLog.push_back(logDir + L"\\" + fd.cFileName);
    } 
    while (FindNextFileW(hFind, &fd));
    FindClose(hFind);

    if (archivedLog.size() <= _maxArchivedLogs) return;

    // oldest first!
    std::sort(archivedLog.begin(), archivedLog.end());
    
    const size_t removeCnt = archivedLog.size() - _maxArchivedLogs;
    
    for (size_t i = 0; i < removeCnt; ++i)
        DeleteFileW(archivedLog[i].c_str());
}

//extern "C"
//{
//    POWERPROF_API void LogInfo(const wchar_t* fmt, ...)
//    {
//        va_list ap; va_start(ap, fmt);
//        Logger::Instance().LogV(LogSeverity::Info, fmt, ap);
//        va_end(ap);
//    }
//    POWERPROF_API void LogWarn(const wchar_t* fmt, ...)
//    {
//        va_list ap; va_start(ap, fmt);
//        Logger::Instance().LogV(LogSeverity::Warn, fmt, ap);
//        va_end(ap);
//    }
//    POWERPROF_API void LogError(const wchar_t* fmt, ...)
//    {
//        va_list ap; va_start(ap, fmt);
//        Logger::Instance().LogV(LogSeverity::Error, fmt, ap);
//        va_end(ap);
//    }
//    POWERPROF_API void LogDebug(const wchar_t* fmt, ...)
//    {
//        va_list ap; va_start(ap, fmt);
//        Logger::Instance().LogV(LogSeverity::Debug, fmt, ap);
//        va_end(ap);
//    }
//
//    // one-time initialisation
//    POWERPROF_API void InitLogging(const wchar_t* path)
//    {
//        powerprof::Logger::Instance().SetLogFilePath(path);
//    }
//
//    POWERPROF_API void SetLogRotationSize(std::size_t mb)
//    {
//        powerprof::Logger::Instance().SetRotationSizeMB(mb);
//    }
//
//    POWERPROF_API void SetMaxArchivedLogs(std::size_t count)
//    {
//        powerprof::Logger::Instance().SetMaxArchivedLogs(count);
//    }
//
//} 
// extern "C"
