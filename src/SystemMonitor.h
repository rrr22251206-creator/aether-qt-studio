#ifndef SYSTEMMONITOR_H
#define SYSTEMMONITOR_H

#include <QObject>
#include <QString>
#include <QVector>
#include <cstdint>

struct DiskUsageInfo {
    QString drive;
    double totalGB = 0.0;
    double usedGB = 0.0;
    double usedPercent = 0.0;
};

struct SystemSnapshot {
    double cpuPercent = 0.0;
    double ramPercent = 0.0;
    double ramUsedGB = 0.0;
    double ramTotalGB = 0.0;
    int logicalCores = 1;
    uint64_t uptimeSeconds = 0;
    QVector<DiskUsageInfo> disks;
};

class SystemMonitor : public QObject {
    Q_OBJECT
public:
    explicit SystemMonitor(QObject* parent = nullptr);

    void sample();

    const SystemSnapshot& latest() const { return m_latest; }
    const QVector<double>& cpuHistory() const { return m_cpuHistory; }
    const QVector<double>& ramHistory() const { return m_ramHistory; }

private:
    double sampleCpuPercent();
    void sampleMemory(SystemSnapshot& snap);
    void sampleDisks(SystemSnapshot& snap);

    uint64_t m_prevIdle = 0;
    uint64_t m_prevKernel = 0;
    uint64_t m_prevUser = 0;
    bool m_hasPrevCpu = false;
    int m_logicalCores = 1;

    SystemSnapshot m_latest;
    QVector<double> m_cpuHistory;
    QVector<double> m_ramHistory;
    static constexpr int kHistoryLen = 80;
};

#endif // SYSTEMMONITOR_H
