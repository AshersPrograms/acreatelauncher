// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QMap>
#include <QSet>
#include <QStringList>
#include <optional>
#include <sys/types.h>

struct ToggleError {
    QString message;
};

struct Options {
    QString command;
    QStringList arguments;
    QChar mode;
    QString title;
    QString placementTitle;
    QSet<QChar> placement;
    QSet<QString> information;
    bool debug = false;

    QString stopTitle() const;
    void log(const QString &message) const;
};

struct Target {
    QStringList arguments;
    QString executable;
    QString conkyStartup;
    QString flatpakApp;
    bool conky = false;

    static Target fromOptions(const Options &options);
    QSet<QString> synergyBackends() const;
};

struct Process {
    pid_t pid;
    pid_t parent;
    pid_t session;
    quint64 started;
};

using Processes = QMap<pid_t, Process>;
inline constexpr char launchVariable[] = "ATOGGLE_LAUNCH_TOKEN";
inline constexpr int pollInterval = 100;

QByteArray readFile(const QString &path);
QString canonicalPath(const QString &path);
QString executableOf(const Process &process);
Processes processes();
bool sameProcess(const Process &process);
bool matchesTarget(const Process &process, const Target &target, const QString &executable);
bool descendsFrom(Process process, const QSet<pid_t> &roots, const Processes &snapshot);
bool displayIsUnobservable(const Process &process);
void terminateProcess(const Process &process);
QString runTool(QStringList command);
QSet<pid_t> flatpakPids(const Target &target);
QString quote(const QString &argument);
QString quotedCommand(const QStringList &arguments);
void checkInterrupted();

class State {
public:
    explicit State(const Target &target);
    ~State();
    State(const State &) = delete;
    State &operator=(const State &) = delete;

    void lock();
    void load();
    void save() const;
    void record(pid_t session, const QString &token);
    QMap<pid_t, Processes> groups(const Processes &snapshot);
    QString directory() const { return m_directory; }

private:
    struct Launch {
        QString variant;
        QString token;
    };
    QString m_directory;
    QString m_recordPath;
    QString m_lockPath;
    QString m_variant;
    QString m_boot;
    bool m_anyArguments;
    int m_lock = -1;
    QMap<pid_t, Launch> m_launches;
};

struct Window {
    QString id;
    pid_t pid;
    QString title;
};

QList<Window> windows(bool flatpak = false);
QList<Window> titledWindows(const QList<Window> &candidates, const QString &title);
QList<Window> checkedWindows(const QList<Window> &candidates, const Processes &owners);
void placeWindow(const Window &window, const Options &options);

int showStatus(const Target &target, const QString &title);
int toggle(const Target &target, const Options &options);
