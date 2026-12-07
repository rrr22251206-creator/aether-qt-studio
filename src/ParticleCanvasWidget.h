#ifndef PARTICLECANVASWIDGET_H
#define PARTICLECANVASWIDGET_H

#include <QImage>
#include <QPointF>
#include <QVector>
#include <QWidget>
#include <cstdint>
#include <random>

struct NativeParticle {
    float x;
    float y;
    float vx;
    float vy;
    uint8_t group;
};

class ParticleCanvasWidget : public QWidget {
    Q_OBJECT
public:
    enum PresetMode {
        OrbitalVortex = 0,
        DualAttractors = 1,
        GravityFountain = 2
    };

    enum ThemeMode {
        CyberCyan = 0,
        SolarFlare = 1,
        EmeraldMatrix = 2
    };

    explicit ParticleCanvasWidget(QWidget* parent = nullptr);

    void stepSimulation(float dt);

    void setParticleCount(int count);
    int particleCount() const { return m_particles.size(); }

    void setGravityStrength(float strength) { m_gravity = strength; }
    void setDamping(float damping) { m_damping = damping; }
    void setPresetMode(PresetMode mode);
    void setThemeMode(ThemeMode theme);
    void setPaused(bool paused) { m_paused = paused; }
    bool isPaused() const { return m_paused; }

    void resetParticles();
    void triggerShockwave(const QPointF& center);

    double lastStepMicroseconds() const { return m_stepUsEma; }
    int currentFps() const { return m_fps; }

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    void ensureCanvasBuffer();
    void fadeCanvasBuffer();
    void plotParticle(int px, int py, uint32_t argb);
    uint32_t colorForParticle(const NativeParticle& pt) const;

    QVector<NativeParticle> m_particles;
    QImage m_buffer;
    std::mt19937 m_rng;

    PresetMode m_preset = OrbitalVortex;
    ThemeMode m_theme = CyberCyan;

    int m_targetCount = 2400;
    float m_gravity = 240.0f;
    float m_damping = 0.988f;
    float m_time = 0.0f;
    bool m_paused = false;

    bool m_mouseDown = false;
    Qt::MouseButton m_mouseBtn = Qt::NoButton;
    QPointF m_mousePos;
    float m_cursorRadius = 210.0f;

    double m_stepUsEma = 0.0;
    int m_fps = 60;
    int m_frameCounter = 0;
    qint64 m_lastFpsTickMs = 0;
};

#endif // PARTICLECANVASWIDGET_H
