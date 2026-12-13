// main.cpp - starts Orbit Control.
// Optional: OrbitControl --screenshots <folder>   saves one PNG per page (for the report).
#include <QApplication>
#include <QDir>
#include <QPalette>
#include <QScreen>
#include <QTimer>

#include "mainwindow.h"
#include "theme.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Orbit Control");
    QApplication::setStyle("Fusion");

    // light palette for anything the stylesheet does not reach
    QPalette pal;
    pal.setColor(QPalette::Window, QColor("#f4f7fc"));
    pal.setColor(QPalette::WindowText, QColor("#1e293b"));
    pal.setColor(QPalette::Base, QColor("#ffffff"));
    pal.setColor(QPalette::AlternateBase, QColor("#f8fafc"));
    pal.setColor(QPalette::Text, QColor("#1e293b"));
    pal.setColor(QPalette::Button, QColor("#ffffff"));
    pal.setColor(QPalette::ButtonText, QColor("#1e293b"));
    pal.setColor(QPalette::Highlight, QColor("#2563eb"));
    pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::ToolTipBase, QColor("#0f172a"));
    pal.setColor(QPalette::ToolTipText, Qt::white);
    pal.setColor(QPalette::PlaceholderText, QColor("#94a3b8"));
    app.setPalette(pal);
    app.setStyleSheet(appStyleSheet());

    MainWindow w;
    const QStringList args = app.arguments();
    const int at = args.indexOf("--screenshots");
    const QRect avail = w.screen() ? w.screen()->availableGeometry() : QRect(0, 0, 1920, 1080);
    if (at < 0 && (avail.width() < 1500 || avail.height() < 950)) w.showMaximized();   // laptops: use the whole screen
    else w.show();

    if (at >= 0) {
        const QString dir = args.value(at + 1, "screenshots");
        QDir().mkpath(dir);
        for (int i = 0; i < w.pageCount(); ++i) {
            QTimer::singleShot(600 + i * 700, &w, [&w, i, dir] { w.showPage(i); });
            QTimer::singleShot(600 + i * 700 + 550, &w, [&w, i, dir] {
                w.grab().save(QString("%1/page%2.png").arg(dir).arg(i + 1));
            });
        }
        QTimer::singleShot(600 + w.pageCount() * 700 + 300, &app, &QApplication::quit);
    }
    return app.exec();
}
