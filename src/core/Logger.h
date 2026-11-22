#pragma once

#include <string>
#include <mutex>

namespace sd {

enum class LogLevel {
    Info,
    Warning,
    Error
};

class Logger {
public:
    // M-12: al superar este tamaño, streamdeck.log se renombra a streamdeck.log.1
    static constexpr unsigned long long kMaxLogBytes = 1024ULL * 1024ULL;

    static Logger& Instance();

    void Init(const std::wstring& logFilePath);
    void Log(LogLevel level, const std::string& message);
    void LogW(LogLevel level, const std::wstring& message);

    void Info(const std::string& msg) { Log(LogLevel::Info, msg); }
    void Warn(const std::string& msg) { Log(LogLevel::Warning, msg); }
    void Error(const std::string& msg) { Log(LogLevel::Error, msg); }

private:
    Logger() = default;
    void RotateIfNeeded(); // M-12 (llamar con m_mutex adquirido)
    std::wstring m_logPath;
    std::mutex m_mutex;
    bool m_initialized = false;
};

} // namespace sd
