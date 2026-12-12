#include "mainwindow.h"

#include <QApplication>
#include <QFileInfo>
#include <QIcon>
#include <QMessageBox>
#include <QTextStream>
#include <QUrl>
#include <QWindow>

#include <memory>

int main(int argc, char *argv[])
{
    QStringList arguments;
    for (int i = 0; i < argc; ++i)
        arguments.append(QString::fromLocal8Bit(argv[i]));

    LauncherInvocation invocation;
    QString error;
    if (!parseLauncherInvocation(arguments, invocation, error)) {
        QTextStream(stderr) << "acreatelauncher_qt6: " << error << Qt::endl;
        return 2;
    }
    if (invocation.mode == LauncherInvocation::Mode::Help) {
        QTextStream(stdout) << launcherInvocationHelp(arguments.value(0)) << Qt::flush;
        return 0;
    }
    if (invocation.mode == LauncherInvocation::Mode::Version) {
        QTextStream(stdout) << "A Create Launcher " << ACREATE_LAUNCHER_VERSION << Qt::endl;
        return 0;
    }
    if (!invocation.display.isEmpty()) {
        qputenv("DISPLAY", invocation.display.toLocal8Bit());
        if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
            qputenv("QT_QPA_PLATFORM", "xcb");
    }

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("acreatelauncher_qt6"));
    app.setApplicationDisplayName(QStringLiteral("A Create Launcher"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/acreatelauncher.png")));

    LauncherFile document;
    if (invocation.mode == LauncherInvocation::Mode::Edit) {
        const QString canonicalPath = QFileInfo(invocation.path).canonicalFilePath();
        if (!canonicalPath.isEmpty())
            invocation.path = canonicalPath;
        if (!document.load(invocation.path, error)) {
            QTextStream(stderr) << "acreatelauncher_qt6: " << error << Qt::endl;
            QMessageBox message(QMessageBox::Warning, QObject::tr("Could not open launcher"), error);
            message.setTextFormat(Qt::PlainText);
            message.exec();
            return 1;
        }
    }

    std::unique_ptr<QWindow> parentWindow;
    MainWindow window(invocation, document);
    if (invocation.parentWindow && app.platformName() == QStringLiteral("xcb")) {
        parentWindow.reset(QWindow::fromWinId(WId(invocation.parentWindow)));
        if (parentWindow) {
            window.winId();
            window.windowHandle()->setTransientParent(parentWindow.get());
        }
    }
    window.show();
    const int result = app.exec();
    if (invocation.printSavedUri && !window.savedPath().isEmpty())
        QTextStream(stdout) << QUrl::fromLocalFile(window.savedPath()).toEncoded() << Qt::endl;
    return result;
}
