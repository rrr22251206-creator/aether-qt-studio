#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "SystemMonitor.h"
#include <windows.h>
#include <algorithm>

namespace {
uint64_t fileTimeToUInt64(const FILETIME& ft) {
    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    return static_cast<uint64_t>(uli.QuadPart);
}
} // namespace

SystemMonitor::SystemMonitor(QObject* parent)
    : QObject(parent)
    , m_cpuHistory(kHistoryLen, 0.0)
    , m_ramHistory(kHistoryLen, 0.0) {
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    m_logicalCores = std::max(1, static_cast<int>(sysInfo.dwNumberOfProcessors));
    sample();
}

void SystemMonitor::sample() {
    SystemSnapshot snap;
    snap.logicalCores = m_logicalCores;
    snap.uptimeSeconds = static_cast<uint64_t>(GetTickCount64() / 1000ULL);
    snap.cpuPercent = sampleCpuPercent();
    sampleMemory(snap);
    sampleDisks(snap);

    m_latest = snap;

    if (m_cpuHistory.size() >= kHistoryLen) {
        m_cpuHistory.removeFirst();
    }
    m_cpuHistory.append(snap.cpuPercent);

    if (m_ramHistory.size() >= kHistoryLen) {
        m_ramHistory.removeFirst();
    }
    m_ramHistory.append(snap.ramPercent);
}

double SystemMonitor::sampleCpuPercent() {
    FILETIME idleFt, kernelFt, userFt;
    if (!GetSystemTimes(&idleFt, &kernelFt, &userFt)) {
        return 0.0;
    }

    const uint64_t idle = fileTimeToUInt64(idleFt);
    const uint64_t kernel = fileTimeToUInt64(kernelFt);
    const uint64_t user = fileTimeToUInt64(userFt);

    if (!m_hasPrevCpu) {
        m_prevIdle = idle;
        m_prevKernel = kernel;
        m_prevUser = user;
        m_hasPrevCpu = true;
        return 0.0;
    }

    const uint64_t idleDiff = idle - m_prevIdle;
    const uint64_t totalSys = (kernel - m_prevKernel) + (user - m_prevUser);

    m_prevIdle = idle;
    m_prevKernel = kernel;
    m_prevUser = user;

    if (totalSys == 0) {
        return m_latest.cpuPercent;
    }

    const double busy = static_cast<double>(totalSys > idleDiff ? (totalSys - idleDiff) : 0ULL);
    const double pct = (busy / static_cast<double>(totalSys)) * 100.0;
    return std::max(0.0, std::min(100.0, pct));
}

void SystemMonitor::sampleMemory(SystemSnapshot& snap) {
    MEMORYSTATUSEX mem;
    mem.dwLength = sizeof(MEMORYSTATUSEX);
    if (GlobalMemoryStatusEx(&mem)) {
        constexpr double kBytesPerGB = 1024.0 * 1024.0 * 1024.0;
        snap.ramTotalGB = static_cast<double>(mem.ullTotalPhys) / kBytesPerGB;
        const double availGB = static_cast<double>(mem.ullAvailPhys) / kBytesPerGB;
        snap.ramUsedGB = std::max(0.0, snap.ramTotalGB - availGB);
        snap.ramPercent = snap.ramTotalGB > 0.0 ? (snap.ramUsedGB / snap.ramTotalGB) * 100.0 : 0.0;
    }
}

void SystemMonitor::sampleDisks(SystemSnapshot& snap) {
    const wchar_t* drives[] = { L"C:\\", L"D:\\" };
    constexpr double kBytesPerGB = 1024.0 * 1024.0 * 1024.0;

    for (const wchar_t* drv : drives) {
        ULARGE_INTEGER freeAvail, totalBytes, totalFree;
        if (GetDiskFreeSpaceExW(drv, &freeAvail, &totalBytes, &totalFree) && totalBytes.QuadPart > 0) {
            DiskUsageInfo info;
            info.drive = QString::fromWCharArray(drv, 2);
            info.totalGB = static_cast<double>(totalBytes.QuadPart) / kBytesPerGB;
            const double freeGB = static_cast<double>(totalFree.QuadPart) / kBytesPerGB;
            info.usedGB = std::max(0.0, info.totalGB - freeGB);
            info.usedPercent = (info.usedGB / info.totalGB) * 100.0;
            snap.disks.append(info);
        }
    }
}
