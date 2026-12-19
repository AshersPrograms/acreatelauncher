#ifndef DESKTOPENTRY_H
#define DESKTOPENTRY_H

#include <QByteArray>
#include <QStringList>
#include <optional>

struct ToggleCommand
{
    QString executable;
    QStringList command;
    QStringList targetOptions;
    QString mode;
    QStringList placementOptions;
    QStringList additionalOptions;
    bool informational = false;
};

struct DesktopEntry
{
    QString name;
    QString comment;
    QString workingDirectory;
    QString icon;
    QStringList command;
    QStringList toggleOptions;
    QStringList additionalToggleOptions;
    QString toggleExecutable = QStringLiteral("/usr/bin/atoggle");
    std::optional<QStringList> toggleTargetOptions;
    bool additionalToggleOptionsUseDesktopSyntax = false;
    bool commandUsesDesktopSyntax = false;
    bool useAtoggle = false;
    bool terminal = false;
    bool startupNotify = false;

    QString execValue() const;
    QByteArray serialize() const;
};

QString escapeDesktopValue(QString value);
QString unescapeDesktopValue(QStringView value);
bool parseCommand(const QString &text, QStringList &arguments);
std::optional<ToggleCommand> parseToggleCommand(const QStringList &command, const QString &workingDirectory);
bool unwrapToggleCommand(QStringList &command, const QString &workingDirectory);
QString quoteCommandArgument(const QString &argument);

#endif
