#include "ParticleCanvasWidget.h"
#include <QDateTime>
#include <QElapsedTimer>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

ParticleCanvasWidget::ParticleCanvasWidget(QWidget* parent)
    : QWidget(parent)
    , m_rng(1337u) {
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMouseTracking(true);
    setMinimumSize(540, 480);
    m_lastFpsTickMs = QDateTime::currentMSecsSinceEpoch();
    resetParticles();
}

void ParticleCanvasWidget::setParticleCount(int count) {
    m_targetCount = std::max(200, std::min(6000, count));
    const int cur = m_particles.size();
    if (m_targetCount == cur) return;

    if (m_targetCount < cur) {
        m_particles.resize(m_targetCount);
        return;
    }

    const float w = static_cast<float>(std::max(100, width()));
    const float h = static_cast<float>(std::max(100, height()));
    std::uniform_real_distribution<float> rx(20.0f, w - 20.0f);
    std::uniform_real_distribution<float> ry(20.0f, h - 20.0f);
    std::uniform_real_distribution<float> rv(-35.0f, 35.0f);

    m_particles.reserve(m_targetCount);
    for (int i = cur; i < m_targetCount; ++i) {
        NativeParticle pt;
        pt.x = rx(m_rng);
        pt.y = ry(m_rng);
        pt.vx = rv(m_rng);
        pt.vy = rv(m_rng);
        pt.group = static_cast<uint8_t>(i % 4);
        m_particles.append(pt);
    }
}

void ParticleCanvasWidget::setPresetMode(PresetMode mode) {
    m_preset = mode;
    resetParticles();
}

void ParticleCanvasWidget::setThemeMode(ThemeMode theme) {
    m_theme = theme;
    if (!m_buffer.isNull()) {
        m_buffer.fill(0xFF060913u);
    }
}

void ParticleCanvasWidget::resetParticles() {
    m_particles.clear();
    m_particles.reserve(m_targetCount);

    const float w = static_cast<float>(std::max(400, width()));
    const float h = static_cast<float>(std::max(360, height()));
    const float cx = w * 0.5f;
    const float cy = h * 0.5f;
    const float maxR = std::min(w, h) * 0.40f;

    std::uniform_real_distribution<float> u01(0.0f, 1.0f);

    for (int i = 0; i < m_targetCount; ++i) {
        NativeParticle pt;
        const float angle = u01(m_rng) * 6.2831853f;
        const float r = 18.0f + std::sqrt(u01(m_rng)) * maxR;
        pt.x = cx + std::cos(angle) * r;
        pt.y = cy + std::sin(angle) * r;

        const float speed = 42.0f + (1.0f - r / (maxR + 20.0f)) * 75.0f;
        pt.vx = -std::sin(angle) * speed;
        pt.vy = std::cos(angle) * speed;
        pt.group = static_cast<uint8_t>(i % 4);
        m_particles.append(pt);
    }

    if (!m_buffer.isNull()) {
        m_buffer.fill(0xFF060913u);
    }
}

void ParticleCanvasWidget::triggerShockwave(const QPointF& center) {
    const float sx = static_cast<float>(center.x());
    const float sy = static_cast<float>(center.y());
    const float rad = m_cursorRadius * 1.4f;
    const float radSq = rad * rad;

    for (int i = 0; i < m_particles.size(); ++i) {
        NativeParticle& pt = m_particles[i];
        const float dx = pt.x - sx;
        const float dy = pt.y - sy;
        const float d2 = dx * dx + dy * dy;
        if (d2 > 1.0f && d2 < radSq) {
            const float d = std::sqrt(d2);
            const float impulse = (1.0f - d / rad) * 320.0f;
            pt.vx += (dx / d) * impulse;
            pt.vy += (dy / d) * impulse;
        }
    }
}

void ParticleCanvasWidget::stepSimulation(float dt) {
    ensureCanvasBuffer();

    // FPS tracking
    ++m_frameCounter;
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (nowMs - m_lastFpsTickMs >= 500) {
        m_fps = static_cast<int>((m_frameCounter * 1000LL) / std::max<qint64>(1, nowMs - m_lastFpsTickMs));
        m_frameCounter = 0;
        m_lastFpsTickMs = nowMs;
    }

    if (m_paused) {
        update();
        return;
    }

    QElapsedTimer timer;
    timer.start();

    m_time += dt;
    fadeCanvasBuffer();

    const float w = static_cast<float>(m_buffer.width());
    const float h = static_cast<float>(m_buffer.height());
    const float cx = w * 0.5f;
    const float cy = h * 0.5f;
    const float G = m_gravity;
    const float damp = m_damping;

    const float mx = static_cast<float>(m_mousePos.x());
    const float my = static_cast<float>(m_mousePos.y());
    const float cursorR2 = m_cursorRadius * m_cursorRadius;

    // Dual attractor orbiting centers for DualAttractors mode
    const float orbitR = std::min(w, h) * 0.22f;
    const float a1x = cx + std::cos(m_time * 0.9f) * orbitR;
    const float a1y = cy + std::sin(m_time * 0.9f) * orbitR * 0.65f;
    const float a2x = cx - std::cos(m_time * 0.9f) * orbitR;
    const float a2y = cy - std::sin(m_time * 0.9f) * orbitR * 0.65f;

    const int n = m_particles.size();
    for (int i = 0; i < n; ++i) {
        NativeParticle& pt = m_particles[i];
        float ax = 0.0f;
        float ay = 0.0f;

        if (m_preset == OrbitalVortex) {
            const float dx = cx - pt.x;
            const float dy = cy - pt.y;
            const float dist = std::sqrt(dx * dx + dy * dy + 180.0f);
            const float pull = (G * 1.45f) / dist;
            // Radial attraction + gentle tangential swirl
            ax += (dx / dist) * pull - (dy / dist) * (pull * 0.24f);
            ay += (dy / dist) * pull + (dx / dist) * (pull * 0.24f);
        } else if (m_preset == DualAttractors) {
            const float dx1 = a1x - pt.x;
            const float dy1 = a1y - pt.y;
            const float d1 = std::sqrt(dx1 * dx1 + dy1 * dy1 + 220.0f);
            const float dx2 = a2x - pt.x;
            const float dy2 = a2y - pt.y;
            const float d2 = std::sqrt(dx2 * dx2 + dy2 * dy2 + 220.0f);

            ax += (dx1 / d1) * (G * 1.15f / d1) * 26.0f + (dx2 / d2) * (G * 1.15f / d2) * 26.0f;
            ay += (dy1 / d1) * (G * 1.15f / d1) * 26.0f + (dy2 / d2) * (G * 1.15f / d2) * 26.0f;
        } else {
            // GravityFountain
            ay += G * 0.72f;
            if (pt.y > h - 10.0f) {
                pt.x = cx + (static_cast<float>((i % 41) - 20)) * 2.2f;
                pt.y = h - 14.0f;
                const float spread = static_cast<float>((i % 97) - 48) * 2.1f;
                pt.vx = spread;
                pt.vy = -240.0f - static_cast<float>(i % 130);
            }
        }

        // Interactive cursor force
        if (m_mouseDown && m_mouseBtn == Qt::LeftButton) {
            const float dx = mx - pt.x;
            const float dy = my - pt.y;
            const float d2 = dx * dx + dy * dy;
            if (d2 > 4.0f && d2 < cursorR2) {
                const float d = std::sqrt(d2);
                const float strength = (1.0f - d / m_cursorRadius) * (G * 3.4f);
                ax += (dx / d) * strength - (dy / d) * (strength * 0.38f);
                ay += (dy / d) * strength + (dx / d) * (strength * 0.38f);
            }
        }

        pt.vx = (pt.vx + ax * dt) * damp;
        pt.vy = (pt.vy + ay * dt) * damp;
        pt.x += pt.vx * dt;
        pt.y += pt.vy * dt;

        // Soft elastic boundary bounce
        if (pt.x < 3.0f) {
            pt.x = 3.0f;
            pt.vx = std::abs(pt.vx) * 0.75f;
        } else if (pt.x > w - 4.0f) {
            pt.x = w - 4.0f;
            pt.vx = -std::abs(pt.vx) * 0.75f;
        }

        if (pt.y < 3.0f) {
            pt.y = 3.0f;
            pt.vy = std::abs(pt.vy) * 0.75f;
        } else if (pt.y > h - 4.0f && m_preset != GravityFountain) {
            pt.y = h - 4.0f;
            pt.vy = -std::abs(pt.vy) * 0.75f;
        }

        plotParticle(static_cast<int>(pt.x), static_cast<int>(pt.y), colorForParticle(pt));
    }

    const double stepUs = static_cast<double>(timer.nsecsElapsed()) / 1000.0;
    m_stepUsEma = (m_stepUsEma <= 0.0) ? stepUs : (m_stepUsEma * 0.88 + stepUs * 0.12);

    update();
}

void ParticleCanvasWidget::ensureCanvasBuffer() {
    const int w = std::max(64, width());
    const int h = std::max(64, height());
    if (m_buffer.width() != w || m_buffer.height() != h) {
        m_buffer = QImage(w, h, QImage::Format_ARGB32_Premultiplied);
        m_buffer.fill(0xFF060913u);
    }
}

void ParticleCanvasWidget::fadeCanvasBuffer() {
    // Fast direct scanline decay toward deep space #060913
    const int w = m_buffer.width();
    const int h = m_buffer.height();
    for (int y = 0; y < h; ++y) {
        uint32_t* row = reinterpret_cast<uint32_t*>(m_buffer.scanLine(y));
        for (int x = 0; x < w; ++x) {
            const uint32_t c = row[x];
            const uint32_t r = (((c >> 16) & 0xFFu) * 218u + 6u * 38u) >> 8;
            const uint32_t g = (((c >> 8) & 0xFFu) * 218u + 9u * 38u) >> 8;
            const uint32_t b = ((c & 0xFFu) * 222u + 19u * 34u) >> 8;
            row[x] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
    }
}

void ParticleCanvasWidget::plotParticle(int px, int py, uint32_t argb) {
    const int w = m_buffer.width();
    const int h = m_buffer.height();
    if (px < 1 || px >= w - 2 || py < 1 || py >= h - 2) return;

    const uint32_t pr = (argb >> 16) & 0xFFu;
    const uint32_t pg = (argb >> 8) & 0xFFu;
    const uint32_t pb = argb & 0xFFu;

    // Additive 2x2 glowing core for smooth crisp luminance
    for (int dy = 0; dy <= 1; ++dy) {
        uint32_t* row = reinterpret_cast<uint32_t*>(m_buffer.scanLine(py + dy));
        for (int dx = 0; dx <= 1; ++dx) {
            const uint32_t dst = row[px + dx];
            const uint32_t r = std::min(255u, ((dst >> 16) & 0xFFu) + pr);
            const uint32_t g = std::min(255u, ((dst >> 8) & 0xFFu) + pg);
            const uint32_t b = std::min(255u, (dst & 0xFFu) + pb);
            row[px + dx] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
    }
}

uint32_t ParticleCanvasWidget::colorForParticle(const NativeParticle& pt) const {
    const float spd = std::min(1.0f, std::sqrt(pt.vx * pt.vx + pt.vy * pt.vy) / 260.0f);
    uint32_t r = 34, g = 211, b = 238;

    if (m_theme == CyberCyan) {
        static const uint32_t base[4][3] = {
            { 34, 211, 238 },
            { 168, 85, 247 },
            { 244, 63, 94 },
            { 56, 189, 248 }
        };
        const auto& c = base[pt.group & 3];
        r = static_cast<uint32_t>(c[0] * 0.72f + spd * 80.0f);
        g = static_cast<uint32_t>(c[1] * 0.72f + spd * 80.0f);
        b = static_cast<uint32_t>(c[2] * 0.72f + spd * 80.0f);
    } else if (m_theme == SolarFlare) {
        static const uint32_t base[4][3] = {
            { 249, 115, 22 },
            { 250, 204, 21 },
            { 239, 68, 68 },
            { 253, 224, 71 }
        };
        const auto& c = base[pt.group & 3];
        r = static_cast<uint32_t>(c[0] * 0.75f + spd * 70.0f);
        g = static_cast<uint32_t>(c[1] * 0.75f + spd * 70.0f);
        b = static_cast<uint32_t>(c[2] * 0.75f + spd * 70.0f);
    } else {
        static const uint32_t base[4][3] = {
            { 16, 185, 129 },
            { 45, 212, 191 },
            { 163, 230, 53 },
            { 56, 189, 248 }
        };
        const auto& c = base[pt.group & 3];
        r = static_cast<uint32_t>(c[0] * 0.75f + spd * 70.0f);
        g = static_cast<uint32_t>(c[1] * 0.75f + spd * 70.0f);
        b = static_cast<uint32_t>(c[2] * 0.75f + spd * 70.0f);
    }

    return 0xFF000000u | (std::min(255u, r) << 16) | (std::min(255u, g) << 8) | std::min(255u, b);
}

void ParticleCanvasWidget::paintEvent(QPaintEvent* /*event*/) {
    ensureCanvasBuffer();
    QPainter p(this);
    p.drawImage(0, 0, m_buffer);

    p.setRenderHint(QPainter::Antialiasing, true);

    // Subtle border
    p.setPen(QPen(QColor(51, 65, 85, 180), 1.0));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 8.0, 8.0);

    // Cursor vortex field ring when dragging
    if (m_mouseDown && m_mouseBtn == Qt::LeftButton) {
        p.setPen(QPen(QColor(34, 211, 238, 150), 1.5, Qt::DashLine));
        p.drawEllipse(m_mousePos, m_cursorRadius, m_cursorRadius);
    }

    // Top-left native C++ performance HUD pill
    const QRectF hudRect(14, 14, 345, 34);
    p.setPen(QPen(QColor(56, 189, 248, 110), 1.0));
    p.setBrush(QColor(11, 16, 30, 210));
    p.drawRoundedRect(hudRect, 8.0, 8.0);

    QFont hudFont = font();
    hudFont.setPointSize(9);
    hudFont.setBold(true);
    p.setFont(hudFont);
    p.setPen(QColor(226, 232, 240));

    const QString hudText = QString::fromUtf8("FPS: %1   |   粒子: %2   |   C++ 物理耗时: %3 μs")
                                .arg(m_fps)
                                .arg(m_particles.size())
                                .arg(m_stepUsEma, 0, 'f', 0);
    p.drawText(hudRect.adjusted(12, 0, -12, 0), Qt::AlignVCenter | Qt::AlignLeft, hudText);

    // Bottom hint pill
    QFont hintFont = font();
    hintFont.setPointSize(8);
    p.setFont(hintFont);
    p.setPen(QColor(148, 163, 184, 210));
    p.drawText(QRectF(16, height() - 26, width() - 32, 18),
               Qt::AlignLeft | Qt::AlignVCenter,
               QString::fromUtf8("左键拖拽: 引力漩涡吸引  |  右键点击: 超新星冲击波  |  滚轮: 调整作用半径"));
}

void ParticleCanvasWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    ensureCanvasBuffer();
}

void ParticleCanvasWidget::mousePressEvent(QMouseEvent* event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    m_mousePos = event->position();
#else
    m_mousePos = event->localPos();
#endif
    if (event->button() == Qt::RightButton) {
        triggerShockwave(m_mousePos);
    } else if (event->button() == Qt::LeftButton) {
        m_mouseDown = true;
        m_mouseBtn = Qt::LeftButton;
    }
}

void ParticleCanvasWidget::mouseMoveEvent(QMouseEvent* event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    m_mousePos = event->position();
#else
    m_mousePos = event->localPos();
#endif
}

void ParticleCanvasWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == m_mouseBtn) {
        m_mouseDown = false;
        m_mouseBtn = Qt::NoButton;
    }
}

void ParticleCanvasWidget::wheelEvent(QWheelEvent* event) {
    const float delta = event->angleDelta().y() > 0 ? 20.0f : -20.0f;
    m_cursorRadius = std::max(70.0f, std::min(420.0f, m_cursorRadius + delta));
}
