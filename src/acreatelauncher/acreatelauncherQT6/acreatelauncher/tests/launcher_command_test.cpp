#include "applicationcatalog.h"
#include "desktopentry.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <algorithm>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTemporaryDir data;
    if (!data.isValid() || !QDir(data.path()).mkdir(QStringLiteral("applications"))) {
        qCritical("Could not create the test application directory.");
        return 1;
    }
    qputenv("XDG_DATA_HOME", data.path().toUtf8());

    const QString desktopId = QStringLiteral("launcher-command-test.desktop");
    const QByteArray source = "[Desktop Entry]\nType=Application\nName=Asher's Free Pictures\n"
                              "Exec=atoggle -p \"ashersfreepictures\"\n";
    QFile fixture(data.filePath(QStringLiteral("applications/") + desktopId));
    if (!fixture.open(QIODevice::WriteOnly) || fixture.write(source) != source.size()) {
        qCritical("Could not write the test desktop entry.");
        return 1;
    }
    fixture.close();

    const auto applications = loadApplicationCatalog();
    const auto imported = std::find_if(applications.cbegin(), applications.cend(),
                                       [&desktopId](const ApplicationItem &item) { return item.desktopId == desktopId; });
    if (imported == applications.cend() || imported->command != QStringLiteral("ashersfreepictures")) {
        qCritical("Autofill should extract ashersfreepictures from the installed toggle command.");
        return 1;
    }

    DesktopEntry entry;
    entry.name = imported->name;
    entry.command = {imported->command};
    if (!entry.serialize().contains("\nExec=ashersfreepictures\n")) {
        qCritical("A plain shortcut should run ashersfreepictures directly.");
        return 1;
    }

    entry.useAtoggle = true;
    entry.command = {QStringLiteral("atoggle2"), QStringLiteral("-p"), QStringLiteral("atoggle -p ashersfreepictures")};
    if (!unwrapToggleCommand(entry.command, {}) ||
        !entry.serialize().contains("\nExec=/usr/bin/atoggle -p ashersfreepictures\n")) {
        qCritical("A toggle shortcut should wrap ashersfreepictures once with /usr/bin/atoggle.");
        return 1;
    }
    return 0;
}
