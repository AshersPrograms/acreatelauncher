#ifndef APPLICATIONCATALOG_H
#define APPLICATIONCATALOG_H

#include <QList>
#include <QString>
#include <QStringList>

struct ApplicationItem
{
    QString name;
    QString comment;
    QString command;
    QString icon;
    QString workingDirectory;
    QString desktopId;
    bool terminal = false;
    bool startupNotify = false;
};

QList<ApplicationItem> loadApplicationCatalog();
QStringList applicationCommandFromDesktopExec(const QString &exec, const QString &name, const QString &icon,
                                               const QString &path, const QString &workingDirectory);

#endif
