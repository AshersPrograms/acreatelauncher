#ifndef LAUNCHERINVOCATION_H
#define LAUNCHERINVOCATION_H

#include "launcherfile.h"

#include <QStringList>

#include <optional>

struct LauncherInvocation
{
    enum class Mode { Standalone, Create, Edit, Help, Version };

    Mode mode = Mode::Standalone;
    LauncherType type = LauncherType::Application;
    QString path;
    std::optional<QString> name;
    std::optional<QString> comment;
    std::optional<QString> command;
    std::optional<QString> url;
    std::optional<QString> icon;
    bool printSavedUri = false;
    QString display;
    quint64 parentWindow = 0;
};

bool parseLauncherInvocation(const QStringList &arguments, LauncherInvocation &invocation, QString &error);
QString launcherInvocationHelp(const QString &program);

#endif
