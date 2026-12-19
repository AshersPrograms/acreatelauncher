#include "launcherfile.h"

#include "desktopentry.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSaveFile>
#include <QStringDecoder>
#include <QTemporaryFile>

namespace {

QString fileError(const char *message)
{
    return QCoreApplication::translate("LauncherFile", message);
}

QByteArrayList messageLocales()
{
    QByteArray locale = qgetenv("LC_ALL");
    if (locale.isEmpty())
        locale = qgetenv("LC_MESSAGES");
    if (locale.isEmpty())
        locale = qgetenv("LANG");
    if (locale == "C" || locale.startsWith("C.") || locale == "POSIX")
        return {};

    QByteArrayList candidates;
    for (QByteArray language : qgetenv("LANGUAGE").split(':') + QByteArrayList{locale}) {
        if (language.isEmpty())
            continue;
        const qsizetype modifierOffset = language.indexOf('@');
        const QByteArray modifier = modifierOffset < 0 ? QByteArray() : language.mid(modifierOffset);
        const QByteArray regional = language.first(modifierOffset < 0 ? language.size() : modifierOffset).split('.').first();
        const QByteArray base = regional.split('_').first();
        for (const QByteArray &candidate : {regional + modifier, regional, base + modifier, base}) {
            if (!candidate.isEmpty() && !candidates.contains(candidate))
                candidates.append(candidate);
        }
    }
    return candidates;
}

// Index the editable group without normalizing other groups, comments, or line endings.
class DesktopGroup
{
public:
    explicit DesktopGroup(const QByteArray &contents)
        : lines(contents.split('\n')), locales(messageLocales()), crlf(contents.contains("\r\n"))
    {
        bool inGroup = false;
        groupEnd = lines.size();
        for (qsizetype index = 0; index < lines.size(); ++index) {
            QByteArrayView line(lines.at(index));
            if (index == 0 && line.startsWith("\xef\xbb\xbf"))
                line = line.sliced(3);
            line = line.trimmed();
            if (line.startsWith('[') && line.endsWith(']')) {
                if (found && line == "[Desktop Entry]") {
                    found = false;
                    return;
                }
                if (inGroup)
                    groupEnd = index;
                inGroup = line == "[Desktop Entry]";
                found = found || inGroup;
                continue;
            }
            if (!inGroup || line.startsWith('#'))
                continue;
            const qsizetype separator = line.indexOf('=');
            if (separator > 0)
                positions.insert(line.first(separator).trimmed().toByteArray(), index);
        }
        while (groupEnd > 0 && lines.at(groupEnd - 1).trimmed().isEmpty())
            --groupEnd;
    }

    bool valid() const { return found; }

    QByteArray localizedKey(const QByteArray &base) const
    {
        for (const auto &locale : locales) {
            const QByteArray candidate = base + '[' + locale + ']';
            if (positions.contains(candidate))
                return candidate;
        }
        return base;
    }

    QString rawValue(const QByteArray &key) const
    {
        const auto position = positions.constFind(key);
        if (position == positions.constEnd())
            return {};
        const QByteArray &line = lines.at(position.value());
        QByteArrayView value(line);
        if (value.endsWith('\r'))
            value.chop(1);
        return QString::fromUtf8(value.sliced(value.indexOf('=') + 1));
    }

    QString textValue(const QByteArray &key) const
    {
        return unescapeDesktopValue(QStringView(rawValue(key)).trimmed());
    }

    void setValue(const QByteArray &key, const QString &value)
    {
        const auto position = positions.constFind(key);
        if (position != positions.constEnd()) {
            QByteArray &line = lines[position.value()];
            const bool originalCrlf = line.endsWith('\r');
            line.truncate(line.indexOf('=') + 1);
            line += value.toUtf8();
            if (originalCrlf)
                line += '\r';
        } else {
            additions.append(key + '=' + value.toUtf8() + (crlf ? "\r" : ""));
        }
    }

    QByteArray render()
    {
        for (const auto &line : additions)
            lines.insert(groupEnd++, line);
        return lines.join('\n');
    }

private:
    QByteArrayList lines;
    QByteArrayList locales;
    QByteArrayList additions;
    QHash<QByteArray, qsizetype> positions;
    qsizetype groupEnd = 0;
    bool crlf;
    bool found = false;
};

std::optional<LauncherType> typeFromValue(const QString &value, const QString &path)
{
    if (value == QStringLiteral("Directory") || (value.isEmpty() && path.endsWith(QStringLiteral(".directory"))))
        return LauncherType::Directory;
    if (value == QStringLiteral("Link"))
        return LauncherType::Link;
    if (value == QStringLiteral("Application") || value.isEmpty())
        return LauncherType::Application;
    return std::nullopt;
}

QByteArray typeValue(LauncherType type)
{
    switch (type) {
    case LauncherType::Application:
        return "Application";
    case LauncherType::Link:
        return "Link";
    case LauncherType::Directory:
        return "Directory";
    }
    Q_UNREACHABLE();
}

bool fileContents(const QString &path, QByteArray &bytes, QString &error)
{
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
        bytes = file.readAll();
        if (file.error() == QFileDevice::NoError)
            return true;
    }
    error = file.errorString();
    return false;
}

bool writeNewFile(const QFileInfo &destination, const QByteArray &contents, bool executable, QString &error)
{
    QTemporaryFile file(QDir(destination.absolutePath()).filePath(QStringLiteral(".launcher.XXXXXX")));
    if (!file.open() || file.write(contents) != contents.size()
        || (executable && !file.setPermissions(file.permissions() | QFileDevice::ExeOwner))
        || !file.flush()) {
        error = file.errorString();
        return false;
    }

    file.close();
    if (!file.rename(destination.absoluteFilePath())) {
        error = file.errorString();
        return false;
    }
    file.setAutoRemove(false);
    return true;
}

} // namespace

bool LauncherFile::load(const QString &path, QString &error)
{
    QByteArray contents;
    if (!QFileInfo(path).isFile()) {
        error = fileError("Choose a regular desktop entry file.");
        return false;
    }
    if (!fileContents(path, contents, error))
        return false;

    QStringDecoder decoder(QStringDecoder::Utf8);
    const QString decoded = decoder(contents);
    const DesktopGroup group(contents);
    if (decoder.hasError() || decoded.contains(QChar::Null) || !group.valid()) {
        error = fileError("The file does not contain a valid UTF-8 Desktop Entry group.");
        return false;
    }

    const auto type = typeFromValue(group.textValue("Type"), path);
    if (!type) {
        error = fileError("This desktop entry type is not supported.");
        return false;
    }

    m_fields = {};
    m_fields.type = *type;
    m_fields.name = group.textValue(group.localizedKey("Name"));
    m_fields.comment = group.textValue(group.localizedKey("Comment"));
    m_fields.icon = group.textValue(group.localizedKey("Icon"));
    if (*type == LauncherType::Application) {
        m_fields.command = group.rawValue("Exec");
        m_fields.workingDirectory = group.textValue("Path");
        m_fields.terminal = group.textValue("Terminal") == QStringLiteral("true");
        m_fields.startupNotify = group.textValue("StartupNotify") == QStringLiteral("true");
    } else if (*type == LauncherType::Link) {
        m_fields.url = group.textValue("URL");
    }
    m_contents = contents;
    error.clear();
    return true;
}

QByteArray LauncherFile::serialize(const LauncherFields &fields, const DesktopEntry &application,
                                   const std::optional<QString> &rawExec) const
{
    const bool editing = isLoaded();
    if ((editing && fields.type != m_fields.type)
        || (rawExec && (application.useAtoggle || rawExec->contains(u'\r')
                        || rawExec->contains(u'\n') || rawExec->contains(QChar::Null)))) {
        return {};
    }

    DesktopGroup group(editing ? m_contents : "[Desktop Entry]\nVersion=1.0\nType=" + typeValue(fields.type) + '\n');
    const auto setText = [&](const QByteArray &key, const QString &value, const QString &original) {
        if (editing ? value != original : !value.isEmpty())
            group.setValue(key, escapeDesktopValue(value));
    };
    const auto setBoolean = [&](const QByteArray &key, bool value, bool original) {
        if (!editing || value != original)
            group.setValue(key, value ? QStringLiteral("true") : QStringLiteral("false"));
    };

    setText(group.localizedKey("Name"), fields.name, m_fields.name);
    setText(group.localizedKey("Comment"), fields.comment, m_fields.comment);
    if (fields.type == LauncherType::Application
        && (!editing || fields.command != m_fields.command || !application.command.isEmpty() || application.useAtoggle
            || (rawExec && *rawExec != m_fields.command))) {
        group.setValue("Exec", rawExec ? *rawExec : application.execValue());
        if (application.useAtoggle && group.textValue("DBusActivatable") == QStringLiteral("true"))
            group.setValue("DBusActivatable", QStringLiteral("false"));
    }
    setText(group.localizedKey("Icon"), fields.icon, m_fields.icon);
    if (fields.type == LauncherType::Application) {
        setText("Path", fields.workingDirectory, m_fields.workingDirectory);
        setBoolean("Terminal", fields.terminal, m_fields.terminal);
        setBoolean("StartupNotify", fields.startupNotify, m_fields.startupNotify);
    } else if (fields.type == LauncherType::Link) {
        setText("URL", fields.url, m_fields.url);
    }
    return group.render();
}

QString launcherFileName(const QString &name, LauncherType type)
{
    QString stem = name.trimmed();
    for (QChar &character : stem) {
        if (character == u'/' || character == u'.' || character.category() == QChar::Other_Control)
            character = u'_';
    }
    if (stem.isEmpty())
        stem = QStringLiteral("launcher");
    return stem + (type == LauncherType::Directory ? QStringLiteral(".directory") : QStringLiteral(".desktop"));
}

bool saveLauncherFile(const QString &path, const QByteArray &contents, bool executable, QString &error,
                      const QByteArray *expectedContents, bool replaceExisting)
{
    error.clear();
    const QFileInfo destination(path);
    const bool exists = destination.exists();
    if (destination.isSymLink() || (exists && !destination.isFile())) {
        error = fileError("The destination must be a regular file.");
        return false;
    }
    if (!replaceExisting)
        return writeNewFile(destination, contents, executable, error);

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(contents) != contents.size()
        || (executable && !file.setPermissions(file.permissions() | QFileDevice::ExeOwner))) {
        error = file.errorString();
        return false;
    }

    if (expectedContents) {
        QByteArray current;
        const QFileInfo currentInfo(path);
        if (currentInfo.isSymLink() || !currentInfo.isFile() || !fileContents(path, current, error)
            || current != *expectedContents) {
            error = fileError("The launcher changed on disk. Reopen it before saving.");
            return false;
        }
    }
    if (!file.commit()) {
        error = file.errorString();
        return false;
    }
    return true;
}
