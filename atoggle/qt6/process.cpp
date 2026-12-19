// SPDX-License-Identifier: GPL-2.0-only
#include "atoggle.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <cerrno>
#include <csignal>
#include <cstring>
#include <cstdlib>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

namespace {

QString systemError(int error = errno)
{
    return QString::fromLocal8Bit(std::strerror(error));
}

QString procPath(pid_t pid)
{
    return QStringLiteral("/proc/%1").arg(pid);
}

std::optional<Process> readProcess(pid_t pid)
{
    const QString path = procPath(pid);
    struct stat metadata {};
    if (::stat(QFile::encodeName(path).constData(), &metadata) < 0 || metadata.st_uid != geteuid())
        return std::nullopt;
    const QByteArray data = readFile(path + QStringLiteral("/stat"));
    const qsizetype endOfName = data.lastIndexOf(')');
    if (endOfName < 0)
        return std::nullopt;
    const auto fields = data.sliced(endOfName + 1).trimmed().split(' ');
    if (fields.size() < 20 || fields[0] == "Z" || fields[0] == "X")
        return std::nullopt;
    bool validParent = false;
    bool validSession = false;
    bool validStart = false;
    const int parent = fields[1].toInt(&validParent);
    const int session = fields[3].toInt(&validSession);
    const quint64 started = fields[19].toULongLong(&validStart);
    if (!validParent || !validSession || !validStart)
        return std::nullopt;
    return Process{pid, parent, session, started};
}

QStringList argumentsOf(const Process &process)
{
    QByteArray data = readFile(procPath(process.pid) + QStringLiteral("/cmdline"));
    if (data.isEmpty())
        return {};
    if (data.endsWith('\0'))
        data.chop(1);
    QStringList arguments;
    for (const QByteArray &argument : data.split('\0'))
        arguments.append(QFile::decodeName(argument));
    return arguments;
}

qsizetype scriptIndex(const QString &executable, const QStringList &arguments)
{
    const QString name = QFileInfo(executable).fileName();
    static const QRegularExpression python(QStringLiteral(R"(^(?:python|pypy)(?:[0-9]+(?:\.[0-9]+)?)?$)"));
    const QStringList shells{"bash", "dash", "sh", "ksh", "zsh", "ash"};
    const QStringList other{"perl", "ruby", "node", "nodejs"};
    QString allowed;
    if (shells.contains(name))
        allowed = QStringLiteral("aefhknptuvxBCEHPT");
    else if (python.match(name).hasMatch())
        allowed = QStringLiteral("bBdEiIOPqRsSuvx");
    else if (!other.contains(name))
        return -1;

    for (qsizetype index = 1; index < arguments.size(); ++index) {
        const QString &argument = arguments[index];
        if (argument == QStringLiteral("--"))
            return index + 1 < arguments.size() ? index + 1 : -1;
        if (argument == QStringLiteral("-"))
            return -1;
        if (!argument.startsWith(u'-'))
            return index;
        for (const QChar flag : QStringView(argument).sliced(1)) {
            if (!allowed.contains(flag))
                return -1;
        }
    }
    return -1;
}

// Match the Python port's state hashes so either executable can read its launch records.
QString stateString(const QString &text)
{
    const QChar delimiter = text.contains(u'\'') && !text.contains(u'"') ? u'"' : u'\'';
    QString result(delimiter);
    for (const char32_t codepoint : text.toUcs4()) {
        if (codepoint == delimiter.unicode() || codepoint == U'\\') {
            result += u'\\';
            result += QChar(codepoint);
        } else if (codepoint == U'\t') {
            result += QStringLiteral("\\t");
        } else if (codepoint == U'\r') {
            result += QStringLiteral("\\r");
        } else if (codepoint == U'\n') {
            result += QStringLiteral("\\n");
        } else if (codepoint == U' ' || (QChar::isPrint(codepoint) && !QChar::isSpace(codepoint))) {
            result += QString::fromUcs4(&codepoint, 1);
        } else {
            const QChar prefix = codepoint < 0x100 ? u'x' : codepoint < 0x10000 ? u'u' : u'U';
            const int width = codepoint < 0x100 ? 2 : codepoint < 0x10000 ? 4 : 8;
            result += QStringLiteral("\\%1%2").arg(prefix).arg(static_cast<uint>(codepoint), width, 16, QChar(u'0'));
        }
    }
    return result + delimiter;
}

QString stateTuple(const QStringList &arguments)
{
    QStringList literals;
    for (const QString &argument : arguments)
        literals.append(stateString(argument));
    return u'(' + literals.join(QStringLiteral(", ")) +
        (literals.size() == 1 ? QStringLiteral(",)") : QStringLiteral(")"));
}

QString digest(const QString &input)
{
    return QString::fromLatin1(QCryptographicHash::hash(QFile::encodeName(input), QCryptographicHash::Sha256).toHex());
}

void checkStateDirectory(const QString &directory, bool allowMissing)
{
    struct stat metadata {};
    if (::lstat(QFile::encodeName(directory).constData(), &metadata) < 0) {
        if (allowMissing && errno == ENOENT)
            return;
        throw ToggleError{QStringLiteral("%1: %2").arg(directory, systemError())};
    }
    if (!S_ISDIR(metadata.st_mode) || metadata.st_uid != geteuid())
        throw ToggleError{QStringLiteral("invalid state directory %1").arg(directory)};
}

bool hasLaunchToken(const Process &process, const QString &token)
{
    const auto entries = readFile(procPath(process.pid) + QStringLiteral("/environ")).split('\0');
    const QByteArray entry = QByteArray(launchVariable) + '=' + token.toUtf8();
    return entries.contains(entry) && sameProcess(process);
}

} // namespace

QByteArray readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    QByteArray data = file.readAll();
    if (file.error() != QFile::NoError)
        return {};
    return data.isNull() ? QByteArray("") : data;
}

QString canonicalPath(const QString &path)
{
    const QByteArray encoded = QFile::encodeName(path);
    char *resolved = ::realpath(encoded.constData(), nullptr);
    if (!resolved)
        return QFileInfo(path).absoluteFilePath();
    const QString result = QFile::decodeName(resolved);
    std::free(resolved);
    return result;
}

QString executableOf(const Process &process)
{
    const QByteArray path = QFile::encodeName(procPath(process.pid) + QStringLiteral("/exe"));
    QByteArray result(4096, Qt::Uninitialized);
    while (true) {
        const auto size = ::readlink(path.constData(), result.data(), result.size());
        if (size < 0)
            return {};
        if (size < result.size()) {
            result.truncate(size);
            return QFile::decodeName(result);
        }
        result.resize(result.size() * 2);
    }
}

Processes processes()
{
    Processes result;
    const auto entries = QDir(QStringLiteral("/proc")).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        bool valid = false;
        const int pid = entry.toInt(&valid);
        if (valid) {
            if (const auto process = readProcess(pid))
                result.insert(pid, *process);
        }
    }
    return result;
}

bool sameProcess(const Process &process)
{
    const auto current = readProcess(process.pid);
    return current && current->started == process.started;
}

bool matchesTarget(const Process &process, const Target &target, const QString &executable)
{
    if (executable.isEmpty() || !target.flatpakApp.isEmpty())
        return false;
    const auto desired = target.arguments.mid(1);
    const bool snap = QFileInfo(target.executable).fileName() == QStringLiteral("snap");
    const QString name = QFileInfo(target.arguments.first()).fileName();
    if (executable == target.executable) {
        const auto arguments = argumentsOf(process);
        if (snap && QFileInfo(arguments.value(0)).fileName() != name)
            return false;
        return desired.isEmpty() || arguments.mid(1) == desired;
    }
    const QStringList arguments = argumentsOf(process);
    const qsizetype index = scriptIndex(executable, arguments);
    if (index < 0 || arguments[index].isEmpty())
        return false;
    QString script = arguments[index];
    if (snap && QFileInfo(script).fileName() != name)
        return false;
    if (!QDir::isAbsolutePath(script))
        script = procPath(process.pid) + QStringLiteral("/cwd/") + script;
    script = canonicalPath(script);
    if (!target.conkyStartup.isEmpty() && script == target.conkyStartup)
        return true;
    return script == target.executable && (desired.isEmpty() || arguments.mid(index + 1) == desired);
}

bool descendsFrom(Process process, const QSet<pid_t> &roots, const Processes &snapshot)
{
    QSet<pid_t> visited{process.pid};
    while (true) {
        const auto parent = snapshot.constFind(process.parent);
        if (parent == snapshot.cend() || parent->started > process.started || visited.contains(parent->pid))
            return false;
        if (roots.contains(parent->pid))
            return true;
        visited.insert(parent->pid);
        process = *parent;
    }
}

bool displayIsUnobservable(const Process &process)
{
    const QByteArray data = readFile(procPath(process.pid) + QStringLiteral("/environ"));
    if (data.isNull())
        return sameProcess(process);
    static const QRegularExpression screen(QStringLiteral(R"(\.[0-9]+$)"));
    const QString display = qEnvironmentVariable("DISPLAY").remove(screen);
    for (const QByteArray &entry : data.split('\0')) {
        const qsizetype equals = entry.indexOf('=');
        if (equals < 0 || equals + 1 == entry.size())
            continue;
        const auto key = entry.first(equals);
        if (key == "WAYLAND_DISPLAY" ||
            (key == "DISPLAY" && QString::fromLocal8Bit(entry.sliced(equals + 1)).remove(screen) != display)) {
            return true;
        }
    }
    return false;
}

void terminateProcess(const Process &process)
{
    checkInterrupted();
    if (!sameProcess(process))
        return;
#if defined(SYS_pidfd_open) && defined(SYS_pidfd_send_signal)
    const int handle = ::syscall(SYS_pidfd_open, process.pid, 0);
    if (handle < 0) {
        if (errno == ESRCH)
            return;
        throw ToggleError{QStringLiteral("cannot obtain a safe process handle for PID %1: %2")
                              .arg(process.pid).arg(systemError())};
    }
    int error = 0;
    if (sameProcess(process) && ::syscall(SYS_pidfd_send_signal, handle, SIGTERM, nullptr, 0) < 0)
        error = errno;
    ::close(handle);
    if (error && error != ESRCH)
        throw ToggleError{QStringLiteral("PID %1: %2").arg(process.pid).arg(systemError(error))};
#else
    throw ToggleError{QStringLiteral("this build does not support safe process handles")};
#endif
}

QString runTool(QStringList command)
{
    checkInterrupted();
    const QString executable = command.takeFirst();
    QProcess process;
    process.start(executable, command, QIODevice::ReadOnly);
    if (!process.waitForFinished(3000)) {
        const QString error = process.errorString();
        if (process.state() != QProcess::NotRunning) {
            process.kill();
            process.waitForFinished();
        }
        checkInterrupted();
        throw ToggleError{QStringLiteral("%1: %2").arg(executable, error)};
    }
    checkInterrupted();
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode()) {
        const QString error = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
        throw ToggleError{QStringLiteral("%1: %2").arg(executable, error.isEmpty()
                  ? QStringLiteral("exited %1").arg(process.exitCode()) : error)};
    }
    return QString::fromLocal8Bit(process.readAllStandardOutput());
}

QSet<pid_t> flatpakPids(const Target &target)
{
    static const QRegularExpression whitespace(QStringLiteral("\\s+"));
    const QString output = runTool({target.executable, "ps", "--columns=application,child-pid"});
    QSet<pid_t> result;
    for (const QString &line : output.split(u'\n')) {
        const auto columns = line.split(whitespace, Qt::SkipEmptyParts);
        if (columns.size() == 2 && columns[0] == target.flatpakApp) {
            bool valid = false;
            const int pid = columns[1].toInt(&valid);
            if (valid && pid > 0)
                result.insert(pid);
        }
    }
    return result;
}

State::State(const Target &target)
    : m_anyArguments(target.arguments.size() == 1)
{
    const QString home = qEnvironmentVariable("XDG_STATE_HOME");
    m_directory = QDir(home.isEmpty() ? QDir::homePath() + QStringLiteral("/.local/state") : home)
                      .filePath(QStringLiteral("atoggle"));
    // Different Snap aliases share an executable but select different apps.
    const bool snapAlias = QFileInfo(target.executable).fileName() == QStringLiteral("snap")
        && QFileInfo(target.arguments.first()).fileName() != QStringLiteral("snap");
    const QString key = target.executable.isEmpty() || snapAlias ? target.arguments.first() : target.executable;
    const QString base = QDir(m_directory).filePath(digest(stateString(key)));
    m_recordPath = base + QStringLiteral(".json");
    m_lockPath = base + QStringLiteral(".lock");
    m_variant = digest(stateTuple(target.arguments.mid(1)));
    m_boot = QString::fromLatin1(readFile(QStringLiteral("/proc/sys/kernel/random/boot_id")).trimmed());
    if (m_boot.isEmpty())
        throw ToggleError{QStringLiteral("could not read the Linux boot ID")};
}

State::~State()
{
    if (m_lock >= 0)
        ::close(m_lock);
}

void State::lock()
{
    const QDir parent = QFileInfo(m_directory).absoluteDir();
    if (!QDir().mkpath(parent.absolutePath()))
        throw ToggleError{QStringLiteral("could not create %1").arg(parent.absolutePath())};
    if (::mkdir(QFile::encodeName(m_directory).constData(), 0700) < 0 && errno != EEXIST)
        throw ToggleError{QStringLiteral("%1: %2").arg(m_directory, systemError())};
    checkStateDirectory(m_directory, false);
    m_lock = ::open(QFile::encodeName(m_lockPath).constData(), O_WRONLY | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (m_lock < 0)
        throw ToggleError{QStringLiteral("%1: %2").arg(m_lockPath, systemError())};
    int result;
    do {
        checkInterrupted();
        result = ::flock(m_lock, LOCK_EX);
    } while (result < 0 && errno == EINTR);
    if (result < 0)
        throw ToggleError{QStringLiteral("%1: %2").arg(m_lockPath, systemError())};
    load();
}

void State::load()
{
    checkStateDirectory(m_directory, true);
    const QJsonObject state = QJsonDocument::fromJson(readFile(m_recordPath)).object();
    if (state.value("boot").toString() != m_boot)
        return;
    const QJsonObject sessions = state.value("sessions").toObject();
    for (auto entry = sessions.begin(); entry != sessions.end(); ++entry) {
        bool valid = false;
        const int session = entry.key().toInt(&valid);
        const QJsonArray data = entry.value().toArray();
        if (valid && session > 0 && data.size() == 2 && data[0].isString() && data[1].isString()) {
            const QString token = data[1].toString();
            if (!token.isEmpty())
                m_launches.insert(session, {data[0].toString(), token});
        }
    }
}

void State::save() const
{
    if (m_launches.isEmpty()) {
        if (::unlink(QFile::encodeName(m_recordPath).constData()) < 0 && errno != ENOENT)
            throw ToggleError{QStringLiteral("%1: %2").arg(m_recordPath, systemError())};
        return;
    }

    QJsonObject sessions;
    for (auto launch = m_launches.cbegin(); launch != m_launches.cend(); ++launch)
        sessions.insert(QString::number(launch.key()), QJsonArray{launch->variant, launch->token});
    const QJsonDocument document(QJsonObject{{"boot", m_boot}, {"sessions", sessions}});
    const QByteArray data = document.toJson(QJsonDocument::Compact);
    QSaveFile file(m_recordPath);
    if (!file.open(QIODevice::WriteOnly)
        || !file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner)
        || file.write(data) != data.size()
        || !file.commit()) {
        throw ToggleError{QStringLiteral("%1: %2").arg(m_recordPath, file.errorString())};
    }
}

void State::record(pid_t session, const QString &token)
{
    m_launches.insert(session, {m_variant, token});
}

QMap<pid_t, Processes> State::groups(const Processes &snapshot)
{
    QMap<pid_t, Processes> active;
    QSet<pid_t> live;
    for (const Process &process : snapshot) {
        const auto launch = m_launches.constFind(process.session);
        if (launch == m_launches.cend() || !hasLaunchToken(process, launch->token))
            continue;
        live.insert(process.session);
        if (m_anyArguments || launch->variant == m_variant)
            active[process.session].insert(process.pid, process);
    }
    for (auto launch = m_launches.begin(); launch != m_launches.end();) {
        if (live.contains(launch.key()))
            ++launch;
        else
            launch = m_launches.erase(launch);
    }
    return active;
}
