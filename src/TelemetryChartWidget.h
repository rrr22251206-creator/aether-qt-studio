#ifndef TELEMETRYCHARTWIDGET_H
#define TELEMETRYCHARTWIDGET_H

#include <QWidget>
#include "SystemMonitor.h"

class TelemetryChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit TelemetryChartWidget(const SystemMonitor* monitor, QWidget* parent = nullptr);

    QSize minimumSizeHint() const override { return QSize(280, 420); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void drawGraphBox(QPainter& p,
                      const QRectF& rect,
                      const QString& title,
                      const QString& valueText,
                      const QVector<double>& series,
                      const QColor& strokeColor);

    const SystemMonitor* m_monitor;
};

#endif // TELEMETRYCHARTWIDGET_H
