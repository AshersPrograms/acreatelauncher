#ifndef DESKTOPENTRY_H
#define DESKTOPENTRY_H

#include <QByteArray>
#include <QStringList>

struct DesktopEntry
{
    QString name;
    QString comment;
    QString workingDirectory;
    QString icon;
    QStringList command;
    QStringList toggleOptions;
    bool useAtoggle = false;
    bool terminal = false;
    bool startupNotify = false;

    QByteArray serialize() const;
};

bool parseCommand(const QString &text, QStringList &arguments);
QString quoteCommandArgument(const QString &argument);

#endif
