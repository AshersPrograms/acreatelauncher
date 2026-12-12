#include "desktopentry.h"

#include <QRegularExpression>

namespace {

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

QString quoteExecArgument(QString argument)
{
    static const QRegularExpression reserved(QStringLiteral("[ \\t\\r\\n\"'\\\\><~|&;$*?#()`]"));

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

} // namespace

bool parseCommand(const QString &text, QStringList &arguments)
{
    QStringList parsed;
    QString argument;
    QChar quote;
    bool started = false;

    if (text.contains(QChar::Null)) {
        return false;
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
                return false;
            }
            const QChar next = text[i + 1];
            if (next == u'\n') {
                ++i;
                continue;
            }
            if (quote.isNull() || QStringLiteral("\\\"`$").contains(next)) {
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
        return false;
    }
    if (started) {
        parsed.append(argument);
    }
    if (parsed.isEmpty() || parsed.first().isEmpty()) {
        return false;
    }

    arguments = parsed;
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

QByteArray DesktopEntry::serialize() const
{
    QStringList arguments = command;
    if (useAtoggle) {
        // atoggle2 splits the entire command it receives as its -p argument.
        QStringList quotedCommand;
        for (const QString &argument : command) {
            quotedCommand.append(quoteCommandArgument(argument));
        }
        arguments = {QStringLiteral("atoggle2")};
        arguments += toggleOptions;
        arguments += {QStringLiteral("-p"), quotedCommand.join(u' ')};
    }

    for (QString &argument : arguments) {
        argument = quoteExecArgument(argument);
    }

    QString entry = QStringLiteral("[Desktop Entry]\nVersion=1.0\nType=Application\n");
    entry += QStringLiteral("Name=") + escapeDesktopValue(name) + u'\n';
    if (!comment.isEmpty()) {
        entry += QStringLiteral("Comment=") + escapeDesktopValue(comment) + u'\n';
    }
    // The desktop entry reader decodes string escapes before parsing Exec arguments.
    entry += QStringLiteral("Exec=") + escapeDesktopValue(arguments.join(u' ')) + u'\n';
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
