#include "core/Logger.h"
#include "utils/StringUtils.h"
#include <fstream>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <windows.h>

namespace sd {

Logger& Logger::Instance() {
    static Logger instance;
    return instance;
}

void Logger::Init(const std::wstring& logFilePath) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_logPath = logFilePath;
    m_initialized = true;
}

void Logger::Log(LogLevel level, const std::string& message) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_initialized) return;

    RotateIfNeeded();
    std::ofstream file(m_logPath.c_str(), std::ios::app | std::ios::binary);
    if (!file.is_open()) return;

    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    std::tm buf{};
    localtime_s(&buf, &in_time_t);

    const char* levelStr = "INFO";
    if (level == LogLevel::Warning) levelStr = "WARN";
    else if (level == LogLevel::Error) levelStr = "ERROR";

    file << "[" << std::put_time(&buf, "%Y-%m-%d %H:%M:%S") << "] "
         << "[" << levelStr << "] "
         << message << "\r\n";
}

void Logger::RotateIfNeeded() {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (!GetFileAttributesExW(m_logPath.c_str(), GetFileExInfoStandard, &data)) return;
    unsigned long long size = (static_cast<unsigned long long>(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
    if (size < kMaxLogBytes) return;

    // Conservar como máximo un archivo anterior (streamdeck.log.1)
    std::wstring backup = m_logPath + L".1";
    MoveFileExW(m_logPath.c_str(), backup.c_str(), MOVEFILE_REPLACE_EXISTING);
}

void Logger::LogW(LogLevel level, const std::wstring& message) {
    Log(level, utils::WideToUtf8(message));
}

} // namespace sd
