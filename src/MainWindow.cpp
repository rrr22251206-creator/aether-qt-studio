#include "MainWindow.h"
#include "ParticleCanvasWidget.h"
#include "SystemMonitor.h"
#include "TelemetryChartWidget.h"

#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle(QString::fromUtf8("AetherQt Studio — Windows 原生 C++/Qt5 硬件监控与粒子物理工作台"));
    resize(1220, 740);

    m_monitor = new SystemMonitor(this);
    buildUi();

    // 60 FPS native physics loop
    m_frameTimer = new QTimer(this);
    connect(m_frameTimer, &QTimer::timeout, this, [this]() {
        m_canvasWidget->stepSimulation(1.0f / 60.0f);
    });
    m_frameTimer->start(16);

    // 1 Hz Win32 hardware telemetry sampler
    m_telemetryTimer = new QTimer(this);
    connect(m_telemetryTimer, &QTimer::timeout, this, [this]() {
        m_monitor->sample();
        m_telemetryWidget->update();
    });
    m_telemetryTimer->start(750);
}

void MainWindow::buildUi() {
    auto* central = new QWidget(this);
    setCentralWidget(central);

    auto* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(12, 12, 12, 12);
    rootLayout->setSpacing(12);

    // 1. Left column: Win32 Real-time Telemetry Dashboard
    m_telemetryWidget = new TelemetryChartWidget(m_monitor, central);
    m_telemetryWidget->setFixedWidth(310);
    rootLayout->addWidget(m_telemetryWidget);

    // 2. Center stage: Native C++ Particle Physics Canvas
    m_canvasWidget = new ParticleCanvasWidget(central);
    rootLayout->addWidget(m_canvasWidget, 1);

    // 3. Right column: Qt Controls Studio Panel
    auto* controlCard = new QFrame(central);
    controlCard->setObjectName("controlCard");
    controlCard->setFixedWidth(260);

    auto* panelLayout = new QVBoxLayout(controlCard);
    panelLayout->setContentsMargins(16, 16, 16, 16);
    panelLayout->setSpacing(12);

    auto* titleLabel = new QLabel(QString::fromUtf8("物理控制台 Controls"), controlCard);
    titleLabel->setObjectName("panelTitle");
    panelLayout->addWidget(titleLabel);

    // Preset Mode ComboBox
    panelLayout->addWidget(new QLabel(QString::fromUtf8("物理场模式 Preset:"), controlCard));
    auto* presetCombo = new QComboBox(controlCard);
    presetCombo->addItem(QString::fromUtf8("星系引力旋涡 (Orbital Vortex)"));
    presetCombo->addItem(QString::fromUtf8("双核轨道共振 (Dual Attractors)"));
    presetCombo->addItem(QString::fromUtf8("重力粒子喷泉 (Gravity Fountain)"));
    connect(presetCombo, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int idx) {
                m_canvasWidget->setPresetMode(static_cast<ParticleCanvasWidget::PresetMode>(idx));
            });
    panelLayout->addWidget(presetCombo);

    // Color Theme ComboBox
    panelLayout->addWidget(new QLabel(QString::fromUtf8("色彩主题 Palette:"), controlCard));
    auto* themeCombo = new QComboBox(controlCard);
    themeCombo->addItem(QString::fromUtf8("赛博青紫 (Cyber Cyan)"));
    themeCombo->addItem(QString::fromUtf8("日冕金焰 (Solar Flare)"));
    themeCombo->addItem(QString::fromUtf8("翡翠矩阵 (Emerald Matrix)"));
    connect(themeCombo, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int idx) {
                m_canvasWidget->setThemeMode(static_cast<ParticleCanvasWidget::ThemeMode>(idx));
            });
    panelLayout->addWidget(themeCombo);

    // Particle Count Slider
    auto* countLabel = new QLabel(QString::fromUtf8("粒子数量: 2400"), controlCard);
    panelLayout->addWidget(countLabel);
    auto* countSlider = new QSlider(Qt::Horizontal, controlCard);
    countSlider->setRange(400, 5500);
    countSlider->setSingleStep(100);
    countSlider->setValue(2400);
    connect(countSlider, &QSlider::valueChanged, this, [this, countLabel](int val) {
        countLabel->setText(QString::fromUtf8("粒子数量: %1").arg(val));
        m_canvasWidget->setParticleCount(val);
    });
    panelLayout->addWidget(countSlider);

    // Gravity Slider
    auto* gravLabel = new QLabel(QString::fromUtf8("引力场强度: 240"), controlCard);
    panelLayout->addWidget(gravLabel);
    auto* gravSlider = new QSlider(Qt::Horizontal, controlCard);
    gravSlider->setRange(40, 600);
    gravSlider->setValue(240);
    connect(gravSlider, &QSlider::valueChanged, this, [this, gravLabel](int val) {
        gravLabel->setText(QString::fromUtf8("引力场强度: %1").arg(val));
        m_canvasWidget->setGravityStrength(static_cast<float>(val));
    });
    panelLayout->addWidget(gravSlider);

    // Damping Slider
    auto* dampLabel = new QLabel(QString::fromUtf8("速度留存 (阻尼): 98.8%"), controlCard);
    panelLayout->addWidget(dampLabel);
    auto* dampSlider = new QSlider(Qt::Horizontal, controlCard);
    dampSlider->setRange(920, 999);
    dampSlider->setValue(988);
    connect(dampSlider, &QSlider::valueChanged, this, [this, dampLabel](int val) {
        const float d = static_cast<float>(val) / 1000.0f;
        dampLabel->setText(QString::fromUtf8("速度留存 (阻尼): %1%").arg(d * 100.0f, 0, 'f', 1));
        m_canvasWidget->setDamping(d);
    });
    panelLayout->addWidget(dampSlider);

    panelLayout->addSpacing(8);

    // Action Buttons
    m_pauseBtn = new QPushButton(QString::fromUtf8("暂停模拟 (Pause)"), controlCard);
    connect(m_pauseBtn, &QPushButton::clicked, this, [this]() {
        const bool next = !m_canvasWidget->isPaused();
        m_canvasWidget->setPaused(next);
        m_pauseBtn->setText(next ? QString::fromUtf8("继续运行 (Resume)")
                                 : QString::fromUtf8("暂停模拟 (Pause)"));
    });
    panelLayout->addWidget(m_pauseBtn);

    auto* blastBtn = new QPushButton(QString::fromUtf8("中心超新星爆发 (Blast)"), controlCard);
    connect(blastBtn, &QPushButton::clicked, this, [this]() {
        m_canvasWidget->triggerShockwave(
            QPointF(m_canvasWidget->width() * 0.5, m_canvasWidget->height() * 0.5));
    });
    panelLayout->addWidget(blastBtn);

    auto* resetBtn = new QPushButton(QString::fromUtf8("重置粒子场 (Reset)"), controlCard);
    connect(resetBtn, &QPushButton::clicked, this, [this]() {
        m_canvasWidget->resetParticles();
    });
    panelLayout->addWidget(resetBtn);

    panelLayout->addStretch(1);

    auto* footerLabel = new QLabel(
        QString::fromUtf8("编译环境:\nQt 5.9.9 Widgets + C++14\nWin32 Native System API"),
        controlCard);
    footerLabel->setObjectName("footerInfo");
    panelLayout->addWidget(footerLabel);

    rootLayout->addWidget(controlCard);
}
