#include "launcherinvocation.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QUrl>

#include <limits>

namespace {

QString translated(const char *message)
{
    return QCoreApplication::translate("LauncherInvocation", message);
}

void configureParser(QCommandLineParser &parser)
{
    parser.setApplicationDescription(translated("Create or edit application launchers and links."));
    parser.addPositionalArgument(QStringLiteral("file-or-folder"),
                                 translated("A local file or destination folder."),
                                 QStringLiteral("[FILE|FOLDER]"));
    parser.addOptions({
        {{QStringLiteral("h"), QStringLiteral("help"), QStringLiteral("help-all"), QStringLiteral("help-gtk")},
         translated("Show available options.")},
        {{QStringLiteral("V"), QStringLiteral("version")}, translated("Show version information.")},
        {{QStringLiteral("c"), QStringLiteral("create-new")}, translated("Create a new desktop entry.")},
        {{QStringLiteral("t"), QStringLiteral("type")}, translated("Create an Application, Link, or Directory entry."),
         QStringLiteral("type")},
        {QStringLiteral("name"), translated("Preset the launcher name."), QStringLiteral("name")},
        {QStringLiteral("comment"), translated("Preset the launcher comment."), QStringLiteral("text")},
        {QStringLiteral("command"), translated("Preset the application command."), QStringLiteral("command")},
        {QStringLiteral("url"), translated("Preset the link URL."), QStringLiteral("url")},
        {QStringLiteral("icon"), translated("Preset the icon name or path."), QStringLiteral("icon")},
        {QStringLiteral("print-saved-uri"), translated("Print the saved file URI on success.")},
        {QStringLiteral("display"), translated("Use this X11 display."), QStringLiteral("display")},
        {QStringLiteral("xid"), translated("Use this X11 parent window."), QStringLiteral("window-id")}
    });
}

QString localPath(const QString &argument)
{
    const QUrl uri(argument, QUrl::StrictMode);
    if (argument.startsWith(QStringLiteral("file:"), Qt::CaseInsensitive)) {
        if (!uri.isValid() || !uri.isLocalFile() || uri.hasQuery() || uri.hasFragment() ||
            !uri.userInfo().isEmpty() || uri.port() != -1 ||
            (!uri.host().isEmpty() && uri.host().compare(QStringLiteral("localhost"), Qt::CaseInsensitive) != 0)) {
            return {};
        }
        const QString path = uri.path(QUrl::FullyDecoded);
        return QDir::isAbsolutePath(path) && !path.contains(QChar::Null) ? path : QString{};
    }
    if (argument.isEmpty() || argument.contains(QChar::Null) || !uri.scheme().isEmpty())
        return {};
    return QFileInfo(argument).absoluteFilePath();
}

std::optional<QString> preset(const QCommandLineParser &parser, const QString &option)
{
    if (parser.isSet(option))
        return parser.value(option);
    return std::nullopt;
}

} // namespace

bool parseLauncherInvocation(const QStringList &arguments, LauncherInvocation &invocation, QString &error)
{
    LauncherInvocation parsed;
    error.clear();
    QCommandLineParser parser;
    configureParser(parser);
    if (!parser.parse(arguments)) {
        error = parser.errorText();
        return false;
    }
    if (parser.isSet(QStringLiteral("help"))) {
        parsed.mode = LauncherInvocation::Mode::Help;
        invocation = parsed;
        return true;
    }
    if (parser.isSet(QStringLiteral("version"))) {
        parsed.mode = LauncherInvocation::Mode::Version;
        invocation = parsed;
        return true;
    }

    parsed.display = parser.value(QStringLiteral("display"));
    if (parser.isSet(QStringLiteral("xid"))) {
        const QString xid = parser.value(QStringLiteral("xid"));
        bool valid = false;
        parsed.parentWindow = xid.toULongLong(&valid, 0);
        if (!valid || xid.startsWith(u'-') || parsed.parentWindow > std::numeric_limits<quint32>::max()) {
            error = translated("Invalid X11 window ID: %1").arg(xid);
            return false;
        }
    }

    const QStringList positional = parser.positionalArguments();
    const bool create = parser.isSet(QStringLiteral("create-new"));
    parsed.printSavedUri = parser.isSet(QStringLiteral("print-saved-uri"));
    parsed.name = preset(parser, QStringLiteral("name"));
    parsed.comment = preset(parser, QStringLiteral("comment"));
    parsed.command = preset(parser, QStringLiteral("command"));
    parsed.url = preset(parser, QStringLiteral("url"));
    parsed.icon = preset(parser, QStringLiteral("icon"));
    const bool hasType = parser.isSet(QStringLiteral("type"));
    const QString type = parser.value(QStringLiteral("type"));
    if (type == QStringLiteral("Link")) {
        parsed.type = LauncherType::Link;
    } else if (type == QStringLiteral("Directory")) {
        parsed.type = LauncherType::Directory;
    } else if (!type.isEmpty() && type != QStringLiteral("Application")) {
        error = translated("Unsupported desktop entry type: %1").arg(type);
        return false;
    }

    if (positional.size() > 1) {
        error = translated("Specify only one file or folder.");
        return false;
    }
    if (positional.isEmpty()) {
        if (create || hasType || parsed.printSavedUri || parsed.name || parsed.comment || parsed.command ||
            parsed.url || parsed.icon) {
            error = translated("Specify a file or folder to create or edit a desktop entry.");
            return false;
        }
        invocation = parsed;
        return true;
    }

    parsed.path = localPath(positional.first());
    if (parsed.path.isEmpty()) {
        error = translated("Use a local file or folder: %1").arg(positional.first());
        return false;
    }

    const QFileInfo target(parsed.path);
    if (create) {
        parsed.mode = LauncherInvocation::Mode::Create;
    } else if (target.isFile()) {
        parsed.mode = LauncherInvocation::Mode::Edit;
    } else if (!target.exists() && !hasType && target.suffix() == QStringLiteral("desktop")) {
        parsed.mode = LauncherInvocation::Mode::Create;
    } else if (!target.exists() && !hasType && target.suffix() == QStringLiteral("directory")) {
        parsed.mode = LauncherInvocation::Mode::Create;
        parsed.type = LauncherType::Directory;
    } else {
        error = translated("Could not find an existing desktop entry at %1.").arg(parsed.path);
        return false;
    }
    invocation = parsed;
    return true;
}

QString launcherInvocationHelp(const QString &program)
{
    QCommandLineParser parser;
    configureParser(parser);
    return parser.helpText().replace(QStringLiteral("<executable_name>"), program);
}
