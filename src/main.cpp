#include "MainWindow.h"
#include <QApplication>
#include <QFont>
#include <QTimer>

int main(int argc, char* argv[]) {
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif
    QApplication app(argc, argv);

    QFont appFont(QString::fromUtf8("Microsoft YaHei UI"), 9);
    app.setFont(appFont);

    app.setStyleSheet(QString::fromUtf8(R"(
        QMainWindow, QWidget {
            background-color: #0b101c;
            color: #e2e8f0;
        }
        QFrame#controlCard {
            background-color: #0f172a;
            border: 1px solid #334155;
            border-radius: 10px;
        }
        QLabel {
            background: transparent;
            color: #cbd5e1;
        }
        QLabel#panelTitle {
            font-size: 14px;
            font-weight: bold;
            color: #f8fafc;
            padding-bottom: 4px;
        }
        QLabel#footerInfo {
            font-size: 11px;
            color: #64748b;
            line-height: 1.4;
        }
        QComboBox {
            background-color: #1e293b;
            border: 1px solid #334155;
            border-radius: 6px;
            padding: 6px 10px;
            color: #f1f5f9;
        }
        QComboBox:hover {
            border-color: #22d3ee;
        }
        QComboBox QAbstractItemView {
            background-color: #1e293b;
            color: #f1f5f9;
            selection-background-color: #0e7490;
        }
        QPushButton {
            background-color: #1e293b;
            border: 1px solid #334155;
            border-radius: 7px;
            padding: 8px 12px;
            color: #f1f5f9;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #0e7490;
            border-color: #22d3ee;
        }
        QPushButton:pressed {
            background-color: #155e75;
        }
        QSlider::groove:horizontal {
            height: 6px;
            background: #1e293b;
            border-radius: 3px;
        }
        QSlider::sub-page:horizontal {
            background: #22d3ee;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: #f8fafc;
            border: 2px solid #22d3ee;
            width: 14px;
            margin: -5px 0;
            border-radius: 8px;
        }
    )"));

    MainWindow window;
    window.show();

    // Optional automated smoke-test mode for CI / terminal verification
    if (app.arguments().contains(QStringLiteral("--smoke-test"))) {
        QTimer::singleShot(450, &app, &QCoreApplication::quit);
    }

    return app.exec();
}
