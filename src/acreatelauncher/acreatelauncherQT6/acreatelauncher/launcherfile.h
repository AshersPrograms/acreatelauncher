#ifndef LAUNCHERFILE_H
#define LAUNCHERFILE_H

#include <QByteArray>
#include <QString>

#include <optional>

struct DesktopEntry;

enum class LauncherType { Application, Link, Directory };

struct LauncherFields
{
    LauncherType type = LauncherType::Application;
    QString name;
    QString comment;
    QString command;
    QString workingDirectory;
    QString icon;
    QString url;
    bool terminal = false;
    bool startupNotify = false;
};

class LauncherFile
{
public:
    bool load(const QString &path, QString &error);

    bool isLoaded() const { return !m_contents.isEmpty(); }
    QByteArray originalContents() const { return m_contents; }
    const LauncherFields &fields() const { return m_fields; }

    QByteArray serialize(const LauncherFields &fields, const DesktopEntry &application,
                         const std::optional<QString> &rawExec = std::nullopt) const;

private:
    QByteArray m_contents;
    LauncherFields m_fields;
};

QString launcherFileName(const QString &name, LauncherType type);
bool saveLauncherFile(const QString &path, const QByteArray &contents, bool executable, QString &error,
                      const QByteArray *expectedContents = nullptr, bool replaceExisting = true);

#endif
