// SPDX-License-Identifier: GPL-2.0-only
#include "atoggle.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QProcessEnvironment>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QTextStream>
#include <QThread>
#include <QUuid>
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <utility>

namespace {

struct Group {
    Processes main;
    Processes dialogs;
    Processes sandboxChildren;

    Processes owners() const
    {
        Processes result = main;
        result.insert(dialogs);
        result.insert(sandboxChildren);
        return result;
    }
};

struct WindowOwner {
    Window window;
    Process process;
};

QString withoutDeletedSuffix(QString executable)
{
    const QString suffix = QStringLiteral(" (deleted)");
    if (executable.endsWith(suffix))
        executable.chop(suffix.size());
    return executable;
}

QString findYad(const Target &target)
{
    return target.conky || !target.flatpakApp.isEmpty()
        ? QString() : QFileInfo(QStandardPaths::findExecutable("yad")).canonicalFilePath();
}

bool tracksLaunchSession(const Target &target)
{
    return !target.conky && target.flatpakApp.isEmpty() && target.synergyBackends().isEmpty();
}

QList<Group> findRunning(const Target &target, State &state)
{
    const auto snapshot = processes();
    const auto sessions = state.groups(snapshot);
    QMap<pid_t, pid_t> sessionGroups;
    for (auto session = sessions.cbegin(); session != sessions.cend(); ++session) {
        for (const Process &process : *session)
            sessionGroups.insert(process.pid, session.key());
    }

    const auto backends = target.synergyBackends();
    const bool flatpak = !target.flatpakApp.isEmpty();
    const bool tracksSession = tracksLaunchSession(target);
    const auto sandboxRoots = flatpak ? flatpakPids(target) : QSet<pid_t>();
    QMap<pid_t, QString> executables;
    QMap<pid_t, Group> groups;
    QSet<pid_t> roots;
    for (const Process &process : snapshot) {
        const QString executable = executableOf(process);
        executables.insert(process.pid, executable);
        // A launch token and session identify workers after a wrapper hands off.
        if ((tracksSession && sessionGroups.contains(process.pid)) || matchesTarget(process, target, executable)
            || backends.contains(withoutDeletedSuffix(executable)) || sandboxRoots.contains(process.pid)) {
            roots.insert(process.pid);
            Group &group = groups[sessionGroups.value(process.pid, process.pid)];
            group.main.insert(process.pid, process);
            if (flatpak) {
                for (const Process &candidate : snapshot) {
                    if (descendsFrom(candidate, {process.pid}, snapshot))
                        group.sandboxChildren.insert(candidate.pid, candidate);
                }
            }
        }
    }

    const QString yad = findYad(target);
    if (!yad.isEmpty()) {
        for (const Process &process : snapshot) {
            if (executables.value(process.pid) != yad || roots.contains(process.pid))
                continue;
            const auto session = sessionGroups.constFind(process.pid);
            if (session != sessionGroups.cend()) {
                groups[*session].dialogs.insert(process.pid, process);
                continue;
            }
            for (Group &group : groups) {
                const auto mainPids = group.main.keys();
                if (descendsFrom(process, {mainPids.begin(), mainPids.end()}, snapshot)) {
                    group.dialogs.insert(process.pid, process);
                    break;
                }
            }
        }
    }
    return groups.values();
}

Processes ownersOf(const QList<Group> &groups)
{
    Processes owners;
    for (const Group &group : groups)
        owners.insert(group.owners());
    return owners;
}

void raiseRunning(const QList<Group> &groups, const QString &title, bool flatpak, const Options &options)
{
    QList<Window> listed;
    try {
        listed = checkedWindows(windows(flatpak), ownersOf(groups));
    } catch (const ToggleError &error) {
        checkInterrupted();
        options.log(QStringLiteral("application is running; window list unavailable (%1)").arg(error.message));
        return;
    }
    const auto selected = titledWindows(listed, title);
    if (selected.isEmpty()) {
        options.log(QStringLiteral("application is running; no matching window to bring forward"));
        return;
    }
    if (selected.size() > 1)
        throw ToggleError{QStringLiteral("multiple verified windows match; use -s with a unique title")};
    const auto &window = selected.first();
    options.log(QStringLiteral("bringing window %1 (%2) to the front").arg(window.id, quote(window.title)));
    runTool({"wmctrl", "-i", "-a", window.id});
}

std::optional<WindowOwner> chooseRunning(QList<Group> &groups, const QString &title,
                                          bool flatpak, const Options &options)
{
    const Processes owners = ownersOf(groups);
    if (title.isEmpty() || owners.isEmpty())
        return std::nullopt;
    const auto listed = checkedWindows(windows(flatpak), owners);
    const auto selected = titledWindows(listed, title);
    options.log(QStringLiteral("title %1 matched %2 window(s)").arg(quote(title)).arg(selected.size()));
    if (selected.isEmpty()) {
        if (listed.isEmpty()) {
            throw ToggleError{QStringLiteral("target process exists, but its window title could not be verified: %1")
                                  .arg(quote(title))};
        }
        groups.clear();
        return std::nullopt;
    }
    if (selected.size() > 1)
        throw ToggleError{QStringLiteral("multiple verified windows match %1").arg(quote(title))};
    const Window window = selected.first();
    for (const Group &group : std::as_const(groups)) {
        const Processes groupOwners = group.owners();
        if (!groupOwners.contains(window.pid))
            continue;
        const Group chosen = group;
        groups = {chosen};
        // Two windows can share an owner. In that case close only the selected window.
        for (const Window &other : listed) {
            if (other.id != window.id && groupOwners.contains(other.pid))
                return WindowOwner{window, groupOwners.value(window.pid)};
        }
        break;
    }
    return std::nullopt;
}

bool hasWindow(const QList<Window> &listed, const Window &target)
{
    return std::any_of(listed.cbegin(), listed.cend(), [&target](const Window &window) {
        return window.id == target.id && window.pid == target.pid;
    });
}

void stop(const QList<Group> &groups, const std::optional<WindowOwner> &windowOnly,
          bool direct, bool flatpak, const Options &options)
{
    const auto listed = !direct && !qEnvironmentVariableIsEmpty("DISPLAY") ? windows(flatpak) : QList<Window>();
    QMap<QString, WindowOwner> closing;
    Processes graphical;
    Processes background;
    if (windowOnly) {
        if (hasWindow(listed, windowOnly->window) && sameProcess(windowOnly->process))
            closing.insert(windowOnly->window.id, *windowOnly);
    } else {
        for (const Group &group : groups) {
            const auto owners = group.owners();
            const auto verified = checkedWindows(listed, owners);
            Processes stoppable = group.main;
            stoppable.insert(group.dialogs);
            if (!verified.isEmpty()) {
                for (const Window &window : verified)
                    closing.insert(window.id, {window, owners.value(window.pid)});
                graphical.insert(stoppable);
            } else {
                if (!direct && std::any_of(stoppable.cbegin(), stoppable.cend(), displayIsUnobservable))
                    throw ToggleError{QStringLiteral("cannot verify windows on the target application's display")};
                background.insert(stoppable);
            }
        }
    }

    for (const auto &entry : std::as_const(closing)) {
        if (sameProcess(entry.process)) {
            options.log(QStringLiteral("requesting close of window %1 (%2)")
                            .arg(entry.window.id, quote(entry.window.title)));
            runTool({"wmctrl", "-i", "-c", entry.window.id});
        }
    }
    for (const Process &process : std::as_const(background)) {
        options.log(QStringLiteral("sending SIGTERM to verified background PID %1").arg(process.pid));
        terminateProcess(process);
    }

    Processes pending = graphical;
    pending.insert(background);
    QElapsedTimer deadline;
    deadline.start();
    while (true) {
        checkInterrupted();
        QStringList remaining;
        for (const Process &process : std::as_const(pending)) {
            if (sameProcess(process))
                remaining.append(QString::number(process.pid));
        }
        QList<Window> waiting;
        for (const auto &entry : std::as_const(closing)) {
            if (sameProcess(entry.process))
                waiting.append(entry.window);
        }
        bool windowOpen = false;
        if (!waiting.isEmpty()) {
            const auto open = windows(flatpak);
            windowOpen = std::any_of(waiting.cbegin(), waiting.cend(), [&open](const Window &window) {
                return hasWindow(open, window);
            });
        }
        if (remaining.isEmpty() && !windowOpen)
            return;
        if (deadline.hasExpired(2000)) {
            if (!closing.isEmpty()) {
                throw ToggleError{QStringLiteral(
                    "the application has not exited after a close request; check for a save prompt or a background instance")};
            }
            throw ToggleError{QStringLiteral("target did not stop after SIGTERM (PIDs: %1)")
                                  .arg(remaining.join(QStringLiteral(", ")))};
        }
        QThread::msleep(pollInterval);
    }
}

void stopSynergy(const QList<Group> &groups, const QSet<QString> &backendPaths, const Options &options)
{
    // Stop the frontend first so it cannot restart a backend during shutdown.
    Group frontend;
    for (const Group &group : groups) {
        for (const Process &process : group.main) {
            if (!backendPaths.contains(withoutDeletedSuffix(executableOf(process))))
                frontend.main.insert(process.pid, process);
        }
    }
    stop({frontend}, std::nullopt, true, false, options);

    Group backends;
    for (const Process &process : processes()) {
        if (backendPaths.contains(withoutDeletedSuffix(executableOf(process))))
            backends.main.insert(process.pid, process);
    }
    stop({backends}, std::nullopt, true, false, options);
}

void setConkyAutostart(bool enabled)
{
    checkInterrupted();
    const QString config = qEnvironmentVariable("XDG_CONFIG_HOME");
    const QFileInfo path(QDir(config.isEmpty() ? QDir::homePath() + QStringLiteral("/.config") : config)
                             .filePath(QStringLiteral("autostart/conky.desktop")));
    if (!path.isFile())
        return;

    const QString destination = path.canonicalFilePath();
    const QByteArray content = readFile(destination);
    if (content.isNull())
        throw ToggleError{QStringLiteral("could not read %1").arg(destination)};
    const QByteArray setting = enabled ? "Hidden=false" : "Hidden=true";
    auto lines = content.split('\n');
    qsizetype section = -1;
    qsizetype existing = -1;
    for (qsizetype index = 0; index < lines.size(); ++index) {
        const auto trimmed = lines[index].trimmed();
        if (trimmed.startsWith('[')) {
            if (section >= 0)
                break;
            if (trimmed == "[Desktop Entry]")
                section = index;
        } else if (section >= 0 && trimmed.startsWith("Hidden=")) {
            existing = index;
            break;
        }
    }
    if (section < 0)
        throw ToggleError{QStringLiteral("%1 has no [Desktop Entry] section").arg(destination)};
    if (existing >= 0) {
        const QByteArray suffix = lines[existing].endsWith('\r') ? "\r" : "";
        lines[existing] = setting + suffix;
    } else {
        const bool crlf = lines[section].endsWith('\r');
        lines.insert(section + 1, setting + (crlf ? "\r" : ""));
        if (section + 2 == lines.size())
            lines.append(QByteArray());
    }
    const QByteArray updated = lines.join('\n');
    if (updated == content)
        return;

    QSaveFile file(destination);
    if (!file.open(QIODevice::WriteOnly) || file.write(updated) != updated.size() || !file.commit())
        throw ToggleError{QStringLiteral("%1: %2").arg(destination, file.errorString())};
}

QStringList launchCommand(const Target &target)
{
    if (!target.conky)
        return target.arguments;
    if (!target.conkyStartup.isEmpty())
        return {QStringLiteral("/bin/sh"), target.conkyStartup};
    if (target.executable.isEmpty())
        throw ToggleError{QStringLiteral("Conky is missing and no ~/.conky/conky-startup.sh exists")};
    return {target.executable};
}

using CStringList = QList<QByteArray>;

QList<char *> pointersTo(CStringList &strings)
{
    QList<char *> pointers;
    pointers.reserve(strings.size() + 1);
    for (auto &value : strings)
        pointers.append(value.data());
    pointers.append(nullptr);
    return pointers;
}

pid_t spawn(const QStringList &command, const QString &token, int logFile)
{
    checkInterrupted();
    CStringList argv;
    for (const QString &argument : command)
        argv.append(QFile::encodeName(argument));
    auto arguments = pointersTo(argv);
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QString::fromLatin1(launchVariable), token);
    CStringList envp;
    for (const QString &entry : environment.toStringList())
        envp.append(QFile::encodeName(entry));
    auto variables = pointersTo(envp);
    char *const *const argvData = arguments.constData();
    char *const *const envData = variables.constData();
    const char *const program = argvData[0];

    // Keep the real child PID and exit status, with an independent Linux session.
    const pid_t child = ::fork();
    if (child < 0)
        throw ToggleError{QStringLiteral("could not launch %1: %2")
                              .arg(command.first(), QString::fromLocal8Bit(std::strerror(errno)))};
    if (child == 0) {
        const int null = ::open("/dev/null", O_RDWR);
        if (::setsid() < 0 || null < 0 || ::dup2(null, STDIN_FILENO) < 0 ||
            ::dup2(null, STDOUT_FILENO) < 0 || ::dup2(logFile < 0 ? null : logFile, STDERR_FILENO) < 0) {
            _exit(126);
        }
        if (null > STDERR_FILENO)
            ::close(null);
        if (logFile > STDERR_FILENO)
            ::close(logFile);
        ::execve(program, argvData, envData);
        _exit(errno == ENOENT ? 127 : 126);
    }
    return child;
}

void checkLaunch(pid_t child, const QString &program, const QString &logPath, const Options &options)
{
    int status = 0;
    if (::waitpid(child, &status, WNOHANG) != child || (WIFEXITED(status) && WEXITSTATUS(status) == 0))
        return;
    if (!logPath.isEmpty()) {
        QFile log(logPath);
        if (log.open(QIODevice::ReadOnly) && log.seek(qMax<qint64>(0, log.size() - 4096))) {
            const QString excerpt = QString::fromLocal8Bit(log.read(4096)).trimmed();
            if (!excerpt.isEmpty())
                options.log(QStringLiteral("application stderr:\n%1").arg(excerpt));
        }
    }
    const int exitStatus = WIFEXITED(status) ? WEXITSTATUS(status) : -WTERMSIG(status);
    throw ToggleError{QStringLiteral("%1 exited with status %2").arg(program).arg(exitStatus)};
}

Processes launchOwners(pid_t session, const QMap<pid_t, Processes> &sessions, const Processes &snapshot,
                       const Target &target, const QString &yad, const QSet<pid_t> &previousFlatpak)
{
    Processes owners;
    const bool tracksSession = tracksLaunchSession(target);
    for (const Process &process : sessions.value(session)) {
        const QString executable = executableOf(process);
        if (tracksSession || (!yad.isEmpty() && executable == yad) || matchesTarget(process, target, executable))
            owners.insert(process.pid, process);
    }
    if (!target.flatpakApp.isEmpty()) {
        const auto roots = flatpakPids(target) - previousFlatpak;
        for (const Process &process : snapshot) {
            if (roots.contains(process.pid) || descendsFrom(process, roots, snapshot))
                owners.insert(process.pid, process);
        }
    }
    return owners;
}

void start(const Target &target, const Options &options, State &state)
{
    const QStringList command = launchCommand(target);
    const bool placement = !options.placement.isEmpty();
    const bool flatpak = !target.flatpakApp.isEmpty();
    QSet<QString> previousWindows;
    if (placement) {
        for (const Window &window : windows())
            previousWindows.insert(window.id);
    }
    const auto previousFlatpak = flatpak && placement ? flatpakPids(target) : QSet<pid_t>();
    options.log(QStringLiteral("launching %1").arg(quotedCommand(command)));
    const QString token = QString::fromLatin1(QUuid::createUuid().toRfc4122().toHex());
    QTemporaryFile log(QDir(state.directory()).filePath(QStringLiteral("startup-XXXXXX.log")));
    if (options.debug) {
        if (!log.open())
            throw ToggleError{QStringLiteral("could not create a startup log: %1").arg(log.errorString())};
        log.setAutoRemove(false);
        options.log(QStringLiteral("application stderr log: %1").arg(log.fileName()));
    }
    const QString logPath = log.fileName();
    const auto child = spawn(command, token, log.handle());
    log.close();

    const QString yad = findYad(target);
    const QString title = options.placementTitle.isEmpty() ? options.title : options.placementTitle;
    QElapsedTimer timer;
    timer.start();
    try {
        while (true) {
            checkInterrupted();
            checkLaunch(child, command.first(), logPath, options);
            const auto snapshot = processes();
            // The token is inherited when a wrapper hands off to a child and exits.
            state.record(child, token);
            const auto sessions = state.groups(snapshot);
            qsizetype count = 0;
            if (placement) {
                const auto owners = launchOwners(child, sessions, snapshot, target, yad, previousFlatpak);
                QList<Window> fresh;
                for (const Window &window : windows(flatpak)) {
                    if (!previousWindows.contains(window.id))
                        fresh.append(window);
                }
                const auto candidates = titledWindows(checkedWindows(fresh, owners), title);
                count = candidates.size();
                if (count == 1) {
                    const Window &window = candidates.first();
                    options.log(QStringLiteral("placing window %1 (%2)").arg(window.id, quote(window.title)));
                    placeWindow(window, options);
                    break;
                }
            }
            if (timer.hasExpired(placement ? 4000 : 200)) {
                if (placement) {
                    if (count > 1)
                        throw ToggleError{QStringLiteral("multiple windows belong to the launch; use -s with a unique title")};
                    throw ToggleError{QStringLiteral("launched the command, but no matching new window could be verified")};
                }
                break;
            }
            QThread::msleep(pollInterval);
        }
    } catch (const ToggleError &) {
        state.save();
        throw;
    }
    state.save();
    if (target.conky)
        setConkyAutostart(true);
}

} // namespace

int showStatus(const Target &target, const QString &title)
{
    State state(target);
    state.load();
    const auto groups = findRunning(target, state);
    QTextStream output(stdout);
    output << "Target: " << quotedCommand(target.arguments) << '\n';
    if (groups.isEmpty()) {
        output << "State: absent\n";
        return 1;
    }

    const auto owners = ownersOf(groups);
    QStringList pids;
    for (const Process &process : owners)
        pids.append(QString::number(process.pid));
    output << "State: running\nPIDs: " << pids.join(QStringLiteral(", ")) << '\n';
    for (const Process &process : owners) {
        const QString executable = executableOf(process);
        output << "  " << process.pid << ": "
               << (executable.isEmpty() ? QStringLiteral("(executable unavailable)") : executable) << '\n';
    }

    QList<Window> listed;
    try {
        if (!qEnvironmentVariableIsEmpty("DISPLAY"))
            listed = checkedWindows(windows(!target.flatpakApp.isEmpty()), owners);
    } catch (const ToggleError &error) {
        checkInterrupted();
        if (!title.isEmpty())
            throw;
        output << "Windows unavailable (" << error.message << ")\n";
        return 0;
    }
    for (const auto &window : std::as_const(listed))
        output << "Window " << window.id << " (PID " << window.pid << "): " << quote(window.title) << '\n';
    const auto selected = titledWindows(listed, title);
    if (selected.size() == 1) {
        output << "Selected window: " << selected.first().id << ' ' << quote(selected.first().title) << '\n';
    } else if (selected.size() > 1) {
        if (!title.isEmpty())
            throw ToggleError{QStringLiteral("multiple verified windows match %1").arg(quote(title))};
        output << "Multiple verified windows; use -s to select one.\n";
    } else if (!title.isEmpty()) {
        if (listed.isEmpty()) {
            throw ToggleError{QStringLiteral("target process exists, but its window title could not be verified: %1")
                                  .arg(quote(title))};
        }
        output << "No verified windows match " << quote(title) << ".\n";
    } else {
        output << "No verified X11 windows.\n";
    }
    return 0;
}

int toggle(const Target &target, const Options &options)
{
    State state(target);
    state.lock();
    if (options.mode != u'N') {
        auto groups = findRunning(target, state);
        options.log(QStringLiteral("found %1 verified process group(s)").arg(groups.size()));
        const bool flatpak = !target.flatpakApp.isEmpty();
        if (options.mode == u'n' && !groups.isEmpty()) {
            raiseRunning(groups, options.placementTitle.isEmpty() ? options.title : options.placementTitle,
                         flatpak, options);
            return 0;
        }
        const QString title = options.stopTitle();
        const auto selectedWindow = chooseRunning(groups, title, flatpak, options);
        if (!groups.isEmpty()) {
            const auto backends = target.synergyBackends();
            if (!backends.isEmpty() && title.isEmpty())
                stopSynergy(groups, backends, options);
            else
                stop(groups, selectedWindow, target.conky, flatpak, options);
            state.groups(processes());
            state.save();
            if (target.conky)
                setConkyAutostart(false);
            return 1;
        }
        if (options.mode == u'k') {
            state.save();
            return 0;
        }
    }
    start(target, options, state);
    return 0;
}
