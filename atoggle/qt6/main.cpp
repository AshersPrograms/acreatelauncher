// SPDX-License-Identifier: GPL-2.0-only
// Based on atoggle by Gregory Wienands and the antiX/MX Conky toggle.
/*
 * atoggle
 * TNE - The Next Evolution in Desktop Application Interaction
 *
 * Copyright (C) 2026 Gregory Wienands
 * Ashers Programs
 * https://ashersprograms.com/
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * This program is free software. You can redistribute it
 * and/or modify it under the terms of the GNU General
 * Public License version 2 as published by the Free
 * Software Foundation.
 *
 * This program is distributed in the hope that it will
 * be useful, but WITHOUT ANY WARRANTY.
 *
 * See the LICENSE file for details.
 */
#include "atoggle.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextStream>
#include <csignal>
#include <utility>

namespace {

volatile std::sig_atomic_t interrupted = 0;

void requestInterrupt(int)
{
    interrupted = 1;
}

const char help[] = R"(Usage: atoggle [options]
With no -p option, toggle Conky and update its existing desktop autostart file.

  -p COMMAND   Executable, path, or a command with short inline arguments
  -a ARGS      An existing path or arguments using shell-style quoting
  -n           Start if absent, or bring the existing window to the front
  -N           Always launch the application
  -k           Stop the application if it is running
  -s TITLE     Select a window by title, including YAD dialogs
  -S TITLE     Legacy override for the window used for placement
  -O           Start above other windows
  -B           Start below other windows (-O takes precedence)
  -F           Start fullscreen
  -H           Start minimized
  -Y           Make the window sticky across desktops
  -D           List X11 window titles
  -d           Print diagnostics and log application startup errors
  --status     Report the verified processes and windows without changing them
  -e           Show examples
  -h           Show help
  -l           Show license
  -o           Show original authors
  -v           Show version

Exit status: 0 started, already running with -n, or no target with -k
             1 stopped, 2 error
With --status: 0 running, 1 absent, 2 error
)";

const char examples[] = R"(atoggle
atoggle -p synergy
atoggle -kp synergy
atoggle -n -O -p /usr/bin/mx-tools
atoggle -N -F -p /usr/bin/example-app
atoggle -B -Y -p "/path with spaces/example-app"
atoggle -O -p /usr/bin/examples -a '-Y' -s 'Examples'
atoggle -O -p /usr/bin/examples -a '-Y' -s yad -S 'Examples'
atoggle -p flatpak -a "run --command=Fusion com.carpeludum.KegaFusion '/home/user/My Game.bin'"
atoggle -D
atoggle --status -p /usr/bin/examples -a '-Y' -s 'Examples'
)";

QStringList splitArguments(const QString &text)
{
    QStringList result;
    QString word;
    QChar quoteCharacter;
    bool started = false;
    for (qsizetype index = 0; index < text.size(); ++index) {
        const QChar character = text[index];
        if (quoteCharacter.isNull() && QStringLiteral(" \t\n\r").contains(character)) {
            if (started) {
                result.append(word);
                word.clear();
                started = false;
            }
            continue;
        }
        started = true;
        if (character == quoteCharacter) {
            quoteCharacter = {};
        } else if (quoteCharacter.isNull() && (character == u'\'' || character == u'"')) {
            quoteCharacter = character;
        } else if (character == u'\\' && quoteCharacter != u'\'') {
            if (index + 1 == text.size())
                throw ToggleError{QStringLiteral("No escaped character")};
            const QChar next = text[index + 1];
            if (quoteCharacter.isNull() || next == u'\\' || next == u'"') {
                word += next;
                ++index;
            } else {
                word += character;
            }
        } else {
            word += character;
        }
    }
    if (!quoteCharacter.isNull())
        throw ToggleError{QStringLiteral("No closing quotation")};
    if (started)
        result.append(word);
    return result;
}

Options parseOptions(const QStringList &arguments)
{
    Options result;
    const QMap<QString, QString> longOptions{
        {"--help", "-h"}, {"--version", "-v"}, {"--status", "--status"}
    };
    for (qsizetype index = 0; index < arguments.size(); ++index) {
        const QString argument = arguments[index];
        if (argument == QStringLiteral("--") && index + 1 == arguments.size())
            break;
        if (!argument.startsWith(u'-') || argument == QStringLiteral("-"))
            throw ToggleError{QStringLiteral("unexpected positional argument %1").arg(quote(argument))};
        if (argument.startsWith(QStringLiteral("--"))) {
            QStringList matches;
            for (auto option = longOptions.cbegin(); option != longOptions.cend(); ++option) {
                if (option.key().startsWith(argument))
                    matches.append(option.value());
            }
            if (matches.size() != 1)
                throw ToggleError{QStringLiteral("option %1 not recognized").arg(argument)};
            result.information.insert(matches.first());
            continue;
        }
        for (qsizetype offset = 1; offset < argument.size(); ++offset) {
            const QChar flag = argument[offset];
            const QString option = QStringLiteral("-") + flag;
            if (QStringLiteral("pasS").contains(flag)) {
                QString value = argument.sliced(offset + 1);
                if (value.isEmpty()) {
                    if (++index == arguments.size())
                        throw ToggleError{QStringLiteral("option %1 requires an argument").arg(option)};
                    value = arguments[index];
                }
                if (flag == u'p') {
                    result.command = value.isNull() ? QStringLiteral("") : value;
                } else if (flag == u'a') {
                    result.arguments.append(value);
                } else {
                    if (value.trimmed().isEmpty())
                        throw ToggleError{QStringLiteral("%1 needs a nonempty window title").arg(option)};
                    (flag == u's' ? result.title : result.placementTitle) = value;
                }
                break;
            }
            if (QStringLiteral("knN").contains(flag)) {
                if (!result.mode.isNull() && result.mode != flag)
                    throw ToggleError{QStringLiteral("choose one of -k, -n, and -N")};
                result.mode = flag;
            } else if (QStringLiteral("BFHOY").contains(flag)) {
                result.placement.insert(flag);
            } else if (flag == u'd') {
                result.debug = true;
            } else if (QStringLiteral("Dehlov").contains(flag)) {
                result.information.insert(option);
            } else {
                throw ToggleError{QStringLiteral("option %1 not recognized").arg(option)};
            }
        }
    }
    if (result.command.isNull() && !result.arguments.isEmpty())
        throw ToggleError{QStringLiteral("-a requires -p")};
    return result;
}

QString flatpakApplication(const QStringList &arguments)
{
    const QSet<QString> takesValue{
        "--arch", "--branch", "--command", "--cwd", "--device", "--disallow",
        "--env", "--env-fd", "--filesystem", "--instance-id-fd", "--no-talk-name",
        "--own-name", "--parent-pid", "--persist", "--runtime", "--runtime-version",
        "--share", "--socket", "--system-no-talk-name", "--system-own-name",
        "--system-talk-name", "--talk-name", "--unset-env", "--unshare"
    };
    for (qsizetype index = 2; index < arguments.size(); ++index) {
        QString argument = arguments[index];
        if (argument == QStringLiteral("--")) {
            argument = arguments.value(++index);
        } else if (takesValue.contains(argument)) {
            ++index;
            continue;
        } else if (argument.startsWith(u'-')) {
            continue;
        }
        if (argument.startsWith(QStringLiteral("app/")))
            argument.remove(0, 4);
        const QString app = argument.section(u'/', 0, 0);
        const auto parts = app.split(u'.');
        if (parts.size() >= 3 && !parts.contains(QString()))
            return app;
        break;
    }
    throw ToggleError{QStringLiteral("could not identify the application ID in flatpak run")};
}

} // namespace

QString Options::stopTitle() const
{
    if (title.compare(QStringLiteral("yad"), Qt::CaseInsensitive) == 0 && !placementTitle.isEmpty())
        return placementTitle;
    return title;
}

void Options::log(const QString &message) const
{
    if (debug)
        QTextStream(stderr) << "atoggle: " << message << '\n';
}

Target Target::fromOptions(const Options &options)
{
    Target target;
    target.conky = options.command.isNull();
    if (target.conky) {
        target.arguments = {QStringLiteral("conky")};
        target.executable = QFileInfo(QStandardPaths::findExecutable("conky")).canonicalFilePath();
        const QFileInfo startup(QDir::homePath() + QStringLiteral("/.conky/conky-startup.sh"));
        if (startup.isFile())
            target.conkyStartup = startup.canonicalFilePath();
        return target;
    }

    const QFileInfo commandPath(options.command);
    const bool literal = options.command.contains(u'/') && commandPath.isFile() && commandPath.isExecutable();
    target.arguments = literal ? QStringList{options.command} : splitArguments(options.command);
    if (target.arguments.isEmpty() || target.arguments.first().isEmpty())
        throw ToggleError{QStringLiteral("-p needs an executable")};
    const QString executable = literal ? commandPath.absoluteFilePath()
                                       : QStandardPaths::findExecutable(target.arguments.first());
    if (executable.isEmpty())
        throw ToggleError{QStringLiteral("executable not found: %1").arg(target.arguments.first())};
    target.arguments.first() = executable;
    target.executable = canonicalPath(executable);
    for (const QString &arguments : options.arguments) {
        if (!arguments.isEmpty() && QFileInfo::exists(arguments))
            target.arguments.append(arguments);
        else
            target.arguments += splitArguments(arguments);
    }
    if (QFileInfo(target.executable).fileName() == QStringLiteral("flatpak")
        && target.arguments.value(1) == QStringLiteral("run")) {
        target.flatpakApp = flatpakApplication(target.arguments);
    }
    return target;
}

QSet<QString> Target::synergyBackends() const
{
    if (QFileInfo(arguments.first()).fileName() != QStringLiteral("synergy"))
        return {};
    QSet<QString> backends;
    for (const QString &directory : {QFileInfo(arguments.first()).absolutePath(),
                                     QFileInfo(executable).absolutePath()}) {
        backends.insert(canonicalPath(directory + QStringLiteral("/synergys")));
        backends.insert(canonicalPath(directory + QStringLiteral("/synergyc")));
    }
    return backends;
}

QString quote(const QString &argument)
{
    static const QRegularExpression safe(QStringLiteral("\\A[-a-zA-Z0-9_@%+=:,./]+\\z"));
    if (safe.match(argument).hasMatch())
        return argument;
    QString escaped = argument;
    escaped.replace(u'\'', QStringLiteral("'\\''"));
    return u'\'' + escaped + u'\'';
}

QString quotedCommand(const QStringList &arguments)
{
    QStringList quoted;
    for (const QString &argument : arguments)
        quoted.append(quote(argument));
    return quoted.join(u' ');
}

void checkInterrupted()
{
    if (interrupted)
        throw ToggleError{QStringLiteral("interrupted")};
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    try {
        struct sigaction handler {};
        handler.sa_handler = requestInterrupt;
        sigemptyset(&handler.sa_mask);
        if (sigaction(SIGINT, &handler, nullptr) < 0)
            throw ToggleError{QStringLiteral("could not set up SIGINT handling")};
        const Options options = parseOptions(app.arguments().mid(1));
        QTextStream output(stdout);
        for (const auto &entry : {std::pair{"-h", help}, std::pair{"-e", examples},
                                  std::pair{"-v", "atoggle " ATOGGLE_VERSION "\n"},
                                  std::pair{"-l", "GNU General Public License, version 2. https://www.gnu.org/licenses/old-licenses/gpl-2.0.html\n"},
                                  std::pair{"-o", "Gregory Wienands, Kerry, anticapitalista, secipolla, dolphin oracle, and fehlix\n"}}) {
            if (options.information.contains(QString::fromLatin1(entry.first))) {
                output << entry.second;
                return 0;
            }
        }
        if (options.information.contains(QStringLiteral("-D"))) {
            for (const Window &window : windows())
                output << window.title << '\n';
            return 0;
        }
        const Target target = Target::fromOptions(options);
        if (options.information.contains(QStringLiteral("--status"))) {
            return showStatus(target, options.placementTitle.isEmpty()
                                           ? options.stopTitle() : options.placementTitle);
        }
        return toggle(target, options);
    } catch (const ToggleError &error) {
        QTextStream(stderr) << "atoggle: " << error.message << '\n';
        return 2;
    }
}
