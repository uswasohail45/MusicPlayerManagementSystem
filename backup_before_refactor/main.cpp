#include "mainwindow.h"

#include <QApplication>
#include <QFont>
#include <QGuiApplication>
#include <QRect>
#include <QScreen>

/**
 * @brief Entry point of the MusicFlow desktop application.
 */
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Set application metadata and clean modern desktop font
    app.setApplicationName("MusicFlow");
    app.setFont(QFont("Segoe UI", 10));

    // Create main window and ensure it fits comfortably within the screen height
    MainWindow window;
    QScreen *primaryScreen = QGuiApplication::primaryScreen();
    if (primaryScreen != nullptr) {
        QRect available = primaryScreen->availableGeometry();
        int targetWidth = 1160;
        int targetHeight = 700;

        if (targetWidth > available.width() - 40) {
            targetWidth = available.width() - 40;
        }
        if (targetHeight > available.height() - 60) {
            targetHeight = available.height() - 60;
        }

        window.resize(targetWidth, targetHeight);
        window.move(
            available.x() + (available.width() - targetWidth) / 2,
            available.y() + (available.height() - targetHeight) / 2);
    }

    window.show();

    return app.exec();
}
