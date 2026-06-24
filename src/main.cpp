#include <QApplication>
#include <QTimer>
#include <QPixmap>
#include <QDebug>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    app.setApplicationName("CS2 Demoo");
    app.setApplicationVersion("1.0.0");
    
    MainWindow window;
    window.show();
    
    bool takeScreenshot = false;
    for (int i = 1; i < argc; ++i) {
        if (QString(argv[i]) == "--screenshot") {
            takeScreenshot = true;
            break;
        }
    }
    
    if (takeScreenshot) {
        QTimer::singleShot(3000, [&window]() {
            QPixmap pixmap = window.grab();
            QString path = "/home/useryay/Projects/scrap/src_code/src/qt_app/build/screenshot.png";
            if (pixmap.save(path)) {
                qDebug() << "Auto-screenshot saved to" << path;
            } else {
                qDebug() << "Failed to save auto-screenshot to" << path;
            }
            QCoreApplication::quit();
        });
    }
    
    return app.exec();
}
