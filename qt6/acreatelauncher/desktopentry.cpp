#include "desktopentry.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStringView>

#include <algorithm>
#include <optional>

QString escapeDesktopValue(QString value)
{
    static const QRegularExpression nonSpace(QStringLiteral("[^ ]"));

    value.replace(u'\\', QStringLiteral("\\\\"));
    value.replace(u'\n', QStringLiteral("\\n"));
    value.replace(u'\r', QStringLiteral("\\r"));
    value.replace(u'\t', QStringLiteral("\\t"));

    const qsizetype first = value.indexOf(nonSpace);
    if (first < 0) {
        return QStringLiteral("\\s").repeated(value.size());
    }
    const qsizetype last = value.lastIndexOf(nonSpace);
    return QStringLiteral("\\s").repeated(first) + value.sliced(first, last - first + 1)
        + QStringLiteral("\\s").repeated(value.size() - last - 1);
}

QString unescapeDesktopValue(QStringView value)
{
    QString decoded;
    decoded.reserve(value.size());
    for (qsizetype i = 0; i < value.size(); ++i) {
        if (value[i] == u'\\' && i + 1 < value.size()) {
            const qsizetype escape = QStringView(u"sntr\\").indexOf(value[i + 1]);
            if (escape >= 0) {
                decoded += QStringView(u" \n\t\r\\")[escape];
                ++i;
                continue;
            }
        }
        decoded += value[i];
    }
    return decoded;
}

namespace {

QString quoteExecArgument(QString argument, bool escapePercent = true)
{
    static const QRegularExpression reserved(QStringLiteral("[ \\t\\r\\n\"'\\\\><~|&;$*?#()`]"));

    if (escapePercent)
        argument.replace(u'%', QStringLiteral("%%"));
    if (!argument.isEmpty() && !argument.contains(reserved)) {
        return argument;
    }

    argument.replace(u'\\', QStringLiteral("\\\\"));
    argument.replace(u'"', QStringLiteral("\\\""));
    argument.replace(u'`', QStringLiteral("\\`"));
    argument.replace(u'$', QStringLiteral("\\$"));
    return u'"' + argument + u'"';
}

enum class CommandQuoting { Shell, Shlex };

std::optional<QStringList> splitCommand(const QString &text, CommandQuoting quoting = CommandQuoting::Shell)
{
    QStringList parsed;
    QString argument;
    QChar quote;
    bool started = false;

    if (text.contains(QChar::Null)) {
        return std::nullopt;
    }

    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar character = text[i];
        if (quote.isNull() && QStringLiteral(" \t\r\n").contains(character)) {
            if (started) {
                parsed.append(argument);
                argument.clear();
                started = false;
            }
            continue;
        }
        if (character == quote) {
            quote = QChar();
        } else if (quote.isNull() && (character == u'\'' || character == u'"')) {
            quote = character;
        } else if (character == u'\\' && quote != u'\'') {
            if (i + 1 == text.size()) {
                return std::nullopt;
            }
            const QChar next = text[i + 1];
            if (next == u'\n' && quoting == CommandQuoting::Shell) {
                ++i;
                continue;
            }
            const bool shellEscape = quoting == CommandQuoting::Shell && (next == u'`' || next == u'$');
            if (quote.isNull() || next == u'\\' || next == u'"' || shellEscape) {
                argument += next;
                ++i;
            } else {
                argument += character;
            }
        } else {
            argument += character;
        }
        started = true;
    }

    if (!quote.isNull()) {
        return std::nullopt;
    }
    if (started) {
        parsed.append(argument);
    }
    return parsed;
}

} // namespace

std::optional<ToggleCommand> parseToggleCommand(const QStringList &command, const QString &workingDirectory)
{
    if (QFileInfo(command.value(0)).fileName() != QStringLiteral("atoggle"))
        return std::nullopt;

    ToggleCommand result;
    result.executable = command.first();
    std::optional<QString> program;
    QStringList postArguments;
    for (qsizetype index = 1; index < command.size(); ++index) {
        const QString &option = command.at(index);
        if (option == QStringLiteral("--")) {
            if (index + 1 != command.size())
                return std::nullopt;
            break;
        }
        if (option.startsWith(QStringLiteral("--"))) {
            const QStringList informationOptions{QStringLiteral("--help"), QStringLiteral("--status"), QStringLiteral("--version")};
            const auto match = std::find_if(informationOptions.cbegin(), informationOptions.cend(), [&option](const QString &flag) {
                return flag.startsWith(option);
            });
            if (match == informationOptions.cend())
                return std::nullopt;
            result.additionalOptions.append(*match);
            result.informational = true;
            continue;
        }
        if (option.size() < 2 || !option.startsWith(u'-'))
            return std::nullopt;

        for (qsizetype position = 1; position < option.size(); ++position) {
            const QChar flag = option.at(position);
            const QString shortOption = QStringLiteral("-") + flag;
            if (QStringView(u"knN").contains(flag)) {
                if (!result.mode.isEmpty() && result.mode != shortOption)
                    return std::nullopt;
                result.mode = shortOption;
                continue;
            }
            if (QStringView(u"BFHOY").contains(flag)) {
                if (!result.placementOptions.contains(shortOption))
                    result.placementOptions.append(shortOption);
                continue;
            }
            if (QStringView(u"dDehlov").contains(flag)) {
                result.additionalOptions.append(shortOption);
                result.informational |= flag != u'd';
                continue;
            }
            if (!QStringView(u"pasS").contains(flag))
                return std::nullopt;

            QString value;
            if (position + 1 < option.size())
                value = option.sliced(position + 1);
            else if (++index < command.size())
                value = command.at(index);
            else
                return std::nullopt;

            if (flag == u'p') {
                program = value;
                result.targetOptions << shortOption << value;
            } else if (flag == u'a') {
                postArguments.append(value);
                result.targetOptions << shortOption << value;
            } else {
                if (value.trimmed().isEmpty())
                    return std::nullopt;
                result.additionalOptions << shortOption << value;
            }
            break;
        }
    }

    if (!program) {
        if (!postArguments.isEmpty())
            return std::nullopt;
        result.command = {QStringLiteral("conky")};
        return result;
    }

    const QDir directory(workingDirectory.isEmpty() ? QDir::homePath() : workingDirectory);
    auto words = splitCommand(*program, CommandQuoting::Shlex);
    if (program->contains(u'/')) {
        const QFileInfo executable(directory, *program);
        if (executable.isFile() && executable.isExecutable())
            words = QStringList{executable.absoluteFilePath()};
    }
    if (!words || words->isEmpty() || words->first().isEmpty())
        return std::nullopt;

    for (const QString &value : postArguments) {
        if (!value.isEmpty() && QFileInfo(directory, value).exists()) {
            words->append(value);
        } else {
            const auto arguments = splitCommand(value, CommandQuoting::Shlex);
            if (!arguments)
                return std::nullopt;
            *words += *arguments;
        }
    }
    result.command = *words;
    return result;
}

bool parseCommand(const QString &text, QStringList &arguments)
{
    const auto parsed = splitCommand(text);
    if (!parsed || parsed->isEmpty() || parsed->first().isEmpty())
        return false;
    arguments = *parsed;
    return true;
}

bool unwrapToggleCommand(QStringList &command, const QString &workingDirectory)
{
    QStringList target = command;
    while (!target.isEmpty()) {
        const QString executable = QFileInfo(target.first()).fileName();
        if (executable != QStringLiteral("atoggle"))
            break;

        const auto unwrapped = parseToggleCommand(target, workingDirectory);
        if (!unwrapped || unwrapped->targetOptions.isEmpty() || unwrapped->informational)
            return false;
        target = unwrapped->command;
    }
    command = target;
    return true;
}

QString quoteCommandArgument(const QString &argument)
{
    static const QRegularExpression unquoted(QStringLiteral("\\A[-a-zA-Z0-9_@%+=:,./]+\\z"));
    if (argument.contains(unquoted)) {
        return argument;
    }

    QString quoted = argument;
    quoted.replace(u'\'', QStringLiteral("'\\''"));
    return u'\'' + quoted + u'\'';
}

QString DesktopEntry::execValue() const
{
    QStringList arguments = command;
    if (useAtoggle) {
        arguments = {toggleExecutable};
        arguments += toggleOptions;
        if (!toggleTargetOptions) {
            // atoggle receives the program and its arguments together in -p.
            QStringList quotedCommand;
            for (const QString &argument : command)
                quotedCommand.append(quoteCommandArgument(argument));
            arguments += {QStringLiteral("-p"), quotedCommand.join(u' ')};
        }
    }

    for (QString &argument : arguments) {
        argument = quoteExecArgument(argument, useAtoggle || !commandUsesDesktopSyntax);
    }
    if (useAtoggle) {
        for (const QString &argument : additionalToggleOptions)
            arguments.append(quoteExecArgument(argument, !additionalToggleOptionsUseDesktopSyntax));
    }
    if (useAtoggle && toggleTargetOptions) {
        // Imported target options already contain desktop-entry field codes and percent escapes.
        for (const QString &argument : *toggleTargetOptions)
            arguments.append(quoteExecArgument(argument, false));
    }

    // Desktop entry readers decode string escapes before parsing Exec arguments.
    return escapeDesktopValue(arguments.join(u' '));
}

QByteArray DesktopEntry::serialize() const
{
    QString entry = QStringLiteral("[Desktop Entry]\nVersion=1.0\nType=Application\n");
    entry += QStringLiteral("Name=") + escapeDesktopValue(name) + u'\n';
    if (!comment.isEmpty()) {
        entry += QStringLiteral("Comment=") + escapeDesktopValue(comment) + u'\n';
    }
    entry += QStringLiteral("Exec=") + execValue() + u'\n';
    if (!icon.isEmpty()) {
        entry += QStringLiteral("Icon=") + escapeDesktopValue(icon) + u'\n';
    }
    if (!workingDirectory.isEmpty()) {
        entry += QStringLiteral("Path=") + escapeDesktopValue(workingDirectory) + u'\n';
    }
    entry += terminal ? QStringLiteral("Terminal=true\n") : QStringLiteral("Terminal=false\n");
    entry += startupNotify ? QStringLiteral("StartupNotify=true\n") : QStringLiteral("StartupNotify=false\n");
    return entry.toUtf8();
}
