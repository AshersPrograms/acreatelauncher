#include "applicationcatalog.h"

#include "desktopentry.h"

#include <QCollator>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>
#include <utility>

namespace {

QString withoutEncoding(QString locale)
{
    const qsizetype encoding = locale.indexOf(u'.');
    if (encoding != -1) {
        const qsizetype modifier = locale.indexOf(u'@', encoding);
        locale.remove(encoding, (modifier == -1 ? locale.size() : modifier) - encoding);
    }
    return locale;
}

QStringList messageLocales()
{
    QString locale = qEnvironmentVariable("LC_ALL");
    if (locale.isEmpty())
        locale = qEnvironmentVariable("LC_MESSAGES");
    if (locale.isEmpty())
        locale = qEnvironmentVariable("LANG");
    if (locale.isEmpty())
        return {};

    locale = withoutEncoding(locale);
    const QString countryLocale = locale.section(u'@', 0, 0);
    const QString language = countryLocale.section(u'_', 0, 0);
    const QString modifier = locale.sliced(countryLocale.size());
    QStringList variants{locale, countryLocale, language + modifier, language};
    variants.removeDuplicates();
    return variants;
}

QHash<QString, QString> readDesktopEntry(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};

    const QString contents = QString::fromUtf8(file.readAll());
    QHash<QString, QString> values;
    bool inDesktopEntry = false;
    for (QStringView line : QStringView(contents).tokenize(u'\n')) {
        line = line.trimmed();
        if (line.startsWith(u'[')) {
            if (inDesktopEntry)
                break;
            inDesktopEntry = line == u"[Desktop Entry]";
            continue;
        }
        if (!inDesktopEntry || line.startsWith(u'#'))
            continue;

        const qsizetype separator = line.indexOf(u'=');
        if (separator < 1)
            continue;
        QStringView key = line.first(separator).trimmed();
        QString normalized = key.toString();
        const qsizetype bracket = key.indexOf(u'[');
        if (bracket >= 0 && key.endsWith(u']')) {
            const QString locale = withoutEncoding(key.sliced(bracket + 1, key.size() - bracket - 2).toString());
            normalized = key.first(bracket).toString() + u'[' + locale + u']';
        }
        values.insert(normalized, unescapeDesktopValue(line.sliced(separator + 1).trimmed()));
    }
    return values;
}

QString localizedValue(const QHash<QString, QString> &values, const QString &key, const QStringList &locales)
{
    for (const QString &locale : locales) {
        const auto translation = values.constFind(key + u'[' + locale + u']');
        if (translation != values.constEnd())
            return translation.value();
    }
    return values.value(key);
}

void removeEmptyFlatpakForwarding(QStringList &arguments)
{
    if (QFileInfo(arguments.value(0)).fileName() != QStringLiteral("flatpak") ||
        arguments.value(1) != QStringLiteral("run")) {
        return;
    }
    const QString forwarding = QStringLiteral("--file-forwarding");
    const qsizetype flag = arguments.indexOf(forwarding, 2);
    if (flag < 0)
        return;

    const QString marker = QStringLiteral("@@");
    const QString uriMarker = QStringLiteral("@@u");
    for (qsizetype i = flag + 1; i < arguments.size();) {
        if (arguments[i] != marker && arguments[i] != uriMarker) {
            ++i;
            continue;
        }
        const qsizetype closing = arguments.indexOf(marker, i + 1);
        if (closing < 0)
            return;
        if (closing == i + 1)
            arguments.remove(i, 2);
        else
            i = closing + 1;
    }
    if (arguments.indexOf(marker, flag + 1) < 0)
        arguments.removeAt(flag);
}

QStringList expandDesktopExec(const QString &exec, const QString &name, const QString &icon, const QString &path)
{
    QStringList words;
    if (!parseCommand(exec, words))
        return {};

    QStringList arguments;
    for (const QString &word : words) {
        if (word == QStringLiteral("%i")) {
            if (!icon.isEmpty())
                arguments << QStringLiteral("--icon") << icon;
            continue;
        }

        QString argument;
        for (qsizetype i = 0; i < word.size(); ++i) {
            if (word[i] != u'%') {
                argument += word[i];
                continue;
            }
            if (++i == word.size())
                return {};

            const QChar code = word[i];
            if (code == u'%')
                argument += u'%';
            else if (code == u'c')
                argument += name;
            else if (code == u'k')
                argument += path;
            else if (!QStringView(u"fFuUdDnNvm").contains(code))
                return {};
        }
        if (!argument.isEmpty() || word.isEmpty())
            arguments.append(argument);
    }
    if (arguments.isEmpty() || arguments.first().isEmpty())
        return {};

    return arguments;
}

QStringList applicationDataDirectories()
{
    QStringList locations = QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
    const QString userData = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    // Flatpak exports may be missing from XDG_DATA_DIRS outside a login session.
    const QString flatpakUser = qEnvironmentVariable("FLATPAK_USER_DIR", QDir(userData).filePath(QStringLiteral("flatpak")));
    const QString flatpakSystem = qEnvironmentVariable("FLATPAK_SYSTEM_DIR", QStringLiteral("/var/lib/flatpak"));
    for (const QString &installation : {flatpakUser, flatpakSystem}) {
        if (QDir(installation).isAbsolute())
            locations << QDir(installation).filePath(QStringLiteral("exports/share"));
    }
    locations << QStringLiteral("/usr/share");
    locations.removeDuplicates();
    return locations;
}

} // namespace

QStringList applicationCommandFromDesktopExec(const QString &exec, const QString &name, const QString &icon,
                                               const QString &path, const QString &workingDirectory)
{
    auto arguments = expandDesktopExec(exec, name, icon, path);
    unwrapToggleCommand(arguments, workingDirectory);
    removeEmptyFlatpakForwarding(arguments);
    return arguments;
}

QList<ApplicationItem> loadApplicationCatalog()
{
    QList<ApplicationItem> items;
    QSet<QString> seenDesktopIds;
    const QStringList locales = messageLocales();
    const auto isTrue = [](const QHash<QString, QString> &values, const QString &key) {
        return values.value(key) == QStringLiteral("true");
    };

    for (const QString &location : applicationDataDirectories()) {
        const QDir directory(QDir(location).filePath(QStringLiteral("applications")));
        QDirIterator files(directory.path(), {QStringLiteral("*.desktop")}, QDir::Files | QDir::Readable,
                           QDirIterator::Subdirectories);
        while (files.hasNext()) {
            const QString path = files.next();
            const QString desktopId = directory.relativeFilePath(path).replace(u'/', u'-');
            if (seenDesktopIds.contains(desktopId))
                continue;
            seenDesktopIds.insert(desktopId);

            const auto values = readDesktopEntry(path);
            if (values.value(QStringLiteral("Type"), QStringLiteral("Application")) != QStringLiteral("Application") ||
                isTrue(values, QStringLiteral("Hidden")) || isTrue(values, QStringLiteral("NoDisplay"))) {
                continue;
            }

            ApplicationItem item;
            item.desktopId = desktopId;
            item.name = localizedValue(values, QStringLiteral("Name"), locales);
            item.comment = localizedValue(values, QStringLiteral("Comment"), locales);
            item.icon = localizedValue(values, QStringLiteral("Icon"), locales);
            item.workingDirectory = values.value(QStringLiteral("Path"));
            item.terminal = isTrue(values, QStringLiteral("Terminal"));
            item.startupNotify = isTrue(values, QStringLiteral("StartupNotify")) ||
                                 isTrue(values, QStringLiteral("X-KDE-StartupNotify"));
            auto command = applicationCommandFromDesktopExec(values.value(QStringLiteral("Exec")), item.name,
                                                             item.icon, path, item.workingDirectory);
            for (QString &argument : command)
                argument = quoteCommandArgument(argument);
            item.command = command.join(u' ');
            if (!item.name.isEmpty() && !item.command.isEmpty())
                items.append(std::move(item));
        }
    }

    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(items.begin(), items.end(), [&collator](const ApplicationItem &first, const ApplicationItem &second) {
        const int order = collator.compare(first.name, second.name);
        return order == 0 ? first.desktopId < second.desktopId : order < 0;
    });
    return items;
}
