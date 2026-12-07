#include "TelemetryChartWidget.h"
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>

TelemetryChartWidget::TelemetryChartWidget(const SystemMonitor* monitor, QWidget* parent)
    : QWidget(parent)
    , m_monitor(monitor) {
    setAttribute(Qt::WA_OpaquePaintEvent);
}

void TelemetryChartWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    // Card background
    p.fillRect(rect(), QColor(11, 16, 28));

    const QRectF cardRect = QRectF(rect()).adjusted(1, 1, -1, -1);
    p.setPen(QPen(QColor(51, 65, 85, 160), 1.0));
    p.setBrush(QColor(15, 23, 42));
    p.drawRoundedRect(cardRect, 10.0, 10.0);

    if (!m_monitor) return;
    const SystemSnapshot& snap = m_monitor->latest();

    // Header
    QFont titleFont = font();
    titleFont.setPointSize(11);
    titleFont.setBold(true);
    p.setFont(titleFont);
    p.setPen(QColor(241, 245, 249));
    p.drawText(QRectF(16, 14, width() - 32, 22),
               Qt::AlignLeft | Qt::AlignVCenter,
               QString::fromUtf8("Windows 原生硬件监控 (Win32 API)"));

    QFont subFont = font();
    subFont.setPointSize(8);
    p.setFont(subFont);
    p.setPen(QColor(148, 163, 184));
    const uint64_t hrs = snap.uptimeSeconds / 3600ULL;
    const uint64_t mins = (snap.uptimeSeconds % 3600ULL) / 60ULL;
    p.drawText(QRectF(16, 36, width() - 32, 16),
               Qt::AlignLeft | Qt::AlignVCenter,
               QString::fromUtf8("逻辑核心: %1 核  |  已运行: %2h %3m")
                   .arg(snap.logicalCores)
                   .arg(hrs)
                   .arg(mins));

    // CPU Chart
    const double pad = 16.0;
    const double graphW = width() - pad * 2.0;
    const double graphH = 128.0;

    const QRectF cpuRect(pad, 62.0, graphW, graphH);
    drawGraphBox(p,
                 cpuRect,
                 QString::fromUtf8("CPU 实时负载"),
                 QString("%1%").arg(snap.cpuPercent, 0, 'f', 1),
                 m_monitor->cpuHistory(),
                 QColor(34, 211, 238));

    // RAM Chart
    const QRectF ramRect(pad, 204.0, graphW, graphH);
    drawGraphBox(p,
                 ramRect,
                 QString::fromUtf8("物理内存占用"),
                 QString("%1 / %2 GB (%3%)")
                     .arg(snap.ramUsedGB, 0, 'f', 1)
                     .arg(snap.ramTotalGB, 0, 'f', 1)
                     .arg(snap.ramPercent, 0, 'f', 0),
                 m_monitor->ramHistory(),
                 QColor(168, 85, 247));

    // Disk usage gauges
    double y = 348.0;
    QFont sectionFont = font();
    sectionFont.setPointSize(9);
    sectionFont.setBold(true);
    p.setFont(sectionFont);
    p.setPen(QColor(203, 213, 225));
    p.drawText(QRectF(pad, y, graphW, 18),
               Qt::AlignLeft | Qt::AlignVCenter,
               QString::fromUtf8("本地磁盘容量"));
    y += 24.0;

    QFont diskFont = font();
    diskFont.setPointSize(8);
    p.setFont(diskFont);

    for (const DiskUsageInfo& d : snap.disks) {
        if (y + 38.0 > height() - 10.0) break;

        p.setPen(QColor(226, 232, 240));
        p.drawText(QRectF(pad, y, graphW, 16),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QString::fromUtf8("磁盘 %1").arg(d.drive));

        p.setPen(QColor(148, 163, 184));
        p.drawText(QRectF(pad, y, graphW, 16),
                   Qt::AlignRight | Qt::AlignVCenter,
                   QString("%1 / %2 GB (%3%)")
                       .arg(d.usedGB, 0, 'f', 1)
                       .arg(d.totalGB, 0, 'f', 1)
                       .arg(d.usedPercent, 0, 'f', 0));

        const QRectF barBg(pad, y + 19.0, graphW, 8.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(30, 41, 59));
        p.drawRoundedRect(barBg, 4.0, 4.0);

        const double fillW = std::max(6.0, graphW * std::min(1.0, d.usedPercent / 100.0));
        QLinearGradient barGrad(barBg.left(), 0, barBg.right(), 0);
        barGrad.setColorAt(0.0, QColor(16, 185, 129));
        barGrad.setColorAt(1.0, QColor(34, 211, 238));
        p.setBrush(barGrad);
        p.drawRoundedRect(QRectF(barBg.left(), barBg.top(), fillW, barBg.height()), 4.0, 4.0);

        y += 36.0;
    }
}

void TelemetryChartWidget::drawGraphBox(QPainter& p,
                                        const QRectF& rect,
                                        const QString& title,
                                        const QString& valueText,
                                        const QVector<double>& series,
                                        const QColor& strokeColor) {
    p.setPen(QPen(QColor(51, 65, 85, 180), 1.0));
    p.setBrush(QColor(9, 13, 24));
    p.drawRoundedRect(rect, 8.0, 8.0);

    // Title & Current Value
    QFont labelFont = font();
    labelFont.setPointSize(9);
    labelFont.setBold(true);
    p.setFont(labelFont);
    p.setPen(QColor(226, 232, 240));
    p.drawText(rect.adjusted(10, 6, -10, 0), Qt::AlignLeft | Qt::AlignTop, title);

    p.setPen(strokeColor);
    p.drawText(rect.adjusted(10, 6, -10, 0), Qt::AlignRight | Qt::AlignTop, valueText);

    const QRectF plot = rect.adjusted(10, 28, -10, -10);

    // Subtle horizontal grid lines
    p.setPen(QPen(QColor(51, 65, 85, 90), 1.0, Qt::DotLine));
    for (int i = 1; i <= 3; ++i) {
        const double gy = plot.top() + (plot.height() * i) / 4.0;
        p.drawLine(QPointF(plot.left(), gy), QPointF(plot.right(), gy));
    }

    if (series.size() < 2) return;

    QPainterPath linePath;
    const int n = series.size();
    for (int i = 0; i < n; ++i) {
        const double norm = std::max(0.0, std::min(1.0, series[i] / 100.0));
        const double x = plot.left() + (plot.width() * i) / static_cast<double>(n - 1);
        const double y = plot.bottom() - norm * plot.height();
        if (i == 0) {
            linePath.moveTo(x, y);
        } else {
            linePath.lineTo(x, y);
        }
    }

    QPainterPath fillPath = linePath;
    fillPath.lineTo(plot.right(), plot.bottom());
    fillPath.lineTo(plot.left(), plot.bottom());
    fillPath.closeSubpath();

    QLinearGradient grad(0, plot.top(), 0, plot.bottom());
    QColor topCol = strokeColor;
    topCol.setAlpha(95);
    QColor botCol = strokeColor;
    botCol.setAlpha(6);
    grad.setColorAt(0.0, topCol);
    grad.setColorAt(1.0, botCol);

    p.fillPath(fillPath, grad);
    p.setPen(QPen(strokeColor, 1.8));
    p.drawPath(linePath);
}
