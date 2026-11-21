#pragma once

#include <windows.h>
#include <cstdint>

namespace sd::utils {

class SystemStats {
public:
    static SystemStats& Instance() {
        static SystemStats instance;
        return instance;
    }

    void Update() {
        UpdateCpu();
        UpdateRam();
    }

    int GetCpuUsagePercent() const { return m_cpuPercent; }
    int GetRamUsagePercent() const { return m_ramPercent; }
    int GetRamUsedMB() const { return m_ramUsedMB; }

private:
    SystemStats() {
        Update();
    }

    void UpdateCpu() {
        FILETIME idleTime, kernelTime, userTime;
        if (!GetSystemTimes(&idleTime, &kernelTime, &userTime)) return;

        uint64_t idle = FileTimeToUint64(idleTime);
        uint64_t kernel = FileTimeToUint64(kernelTime);
        uint64_t user = FileTimeToUint64(userTime);

        if (m_prevKernel > 0 || m_prevUser > 0) {
            uint64_t totalDelta = (kernel - m_prevKernel) + (user - m_prevUser);
            uint64_t idleDelta = idle - m_prevIdle;

            if (totalDelta > 0 && totalDelta >= idleDelta) {
                uint64_t usedDelta = totalDelta - idleDelta;
                m_cpuPercent = static_cast<int>((usedDelta * 100) / totalDelta);
                if (m_cpuPercent > 100) m_cpuPercent = 100;
                if (m_cpuPercent < 0) m_cpuPercent = 0;
            }
        }

        m_prevIdle = idle;
        m_prevKernel = kernel;
        m_prevUser = user;
    }

    void UpdateRam() {
        MEMORYSTATUSEX mem{};
        mem.dwLength = sizeof(mem);
        if (GlobalMemoryStatusEx(&mem)) {
            m_ramPercent = static_cast<int>(mem.dwMemoryLoad);
            uint64_t totalMB = mem.ullTotalPhys / (1024 * 1024);
            uint64_t availMB = mem.ullAvailPhys / (1024 * 1024);
            m_ramUsedMB = static_cast<int>(totalMB - availMB);
        }
    }

    static uint64_t FileTimeToUint64(const FILETIME& ft) {
        return (static_cast<uint64_t>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
    }

    uint64_t m_prevIdle = 0;
    uint64_t m_prevKernel = 0;
    uint64_t m_prevUser = 0;
    int m_cpuPercent = 5;
    int m_ramPercent = 40;
    int m_ramUsedMB = 0;
};

} // namespace sd::utils
