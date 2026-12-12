#include "mainwindow.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("acreatelauncher_qt6"));
    app.setApplicationDisplayName(QStringLiteral("A Create Launcher"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/acreatelauncher.png")));

    MainWindow window;
    window.show();
    return app.exec();
}
