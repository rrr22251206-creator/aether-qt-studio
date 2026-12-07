#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QLabel;
class QPushButton;
class QTimer;
class SystemMonitor;
class TelemetryChartWidget;
class ParticleCanvasWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void buildUi();

    SystemMonitor* m_monitor = nullptr;
    TelemetryChartWidget* m_telemetryWidget = nullptr;
    ParticleCanvasWidget* m_canvasWidget = nullptr;
    QTimer* m_frameTimer = nullptr;
    QTimer* m_telemetryTimer = nullptr;

    QPushButton* m_pauseBtn = nullptr;
};

#endif // MAINWINDOW_H
