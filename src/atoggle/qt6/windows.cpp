// SPDX-License-Identifier: GPL-2.0-only
#include "atoggle.h"

#include <QLibrary>
#include <QRegularExpression>
#include <memory>
#include <utility>

namespace {

// Load X11 and X-Resource only for Flatpak window ownership checks.
struct XDisplay;
struct XClientIdSpec {
    unsigned long client;
    unsigned int mask;
};
struct XClientIdValue {
    XClientIdSpec spec;
    long length;
    void *value;
};

template <typename Function>
Function resolve(QLibrary &library, const char *name)
{
    const auto function = reinterpret_cast<Function>(library.resolve(name));
    if (!function)
        throw ToggleError{QStringLiteral("cannot verify Flatpak window ownership: %1").arg(library.errorString())};
    return function;
}

void verifyFlatpakOwners(QList<Window> &listed)
{
    QLibrary x11(QStringLiteral("libX11.so.6"));
    QLibrary xres(QStringLiteral("libXRes.so.1"));
    const auto open = resolve<XDisplay *(*)(const char *)>(x11, "XOpenDisplay");
    const auto close = resolve<int (*)(XDisplay *)>(x11, "XCloseDisplay");
    const auto version = resolve<int (*)(XDisplay *, int *, int *)>(xres, "XResQueryVersion");
    const auto query = resolve<int (*)(XDisplay *, long, XClientIdSpec *, long *, XClientIdValue **)>(
        xres, "XResQueryClientIds");
    const auto getPid = resolve<pid_t (*)(XClientIdValue *)>(xres, "XResGetClientPid");
    const auto destroy = resolve<void (*)(long, XClientIdValue *)>(xres, "XResClientIdsDestroy");

    std::unique_ptr<XDisplay, decltype(close)> display(open(nullptr), close);
    if (!display)
        throw ToggleError{QStringLiteral("cannot open the X11 display to verify Flatpak windows")};
    int major = 0;
    int minor = 0;
    if (!version(display.get(), &major, &minor) || major < 1 || (major == 1 && minor < 2))
        throw ToggleError{QStringLiteral("Flatpak window verification needs X-Resource 1.2")};

    constexpr unsigned int localClientPid = 1 << 1;
    for (Window &window : listed) {
        window.pid = 0;
        XClientIdSpec spec{window.id.toULong(nullptr, 16), localClientPid};
        long count = 0;
        XClientIdValue *ids = nullptr;
        query(display.get(), 1, &spec, &count, &ids);
        if (!ids)
            continue;
        for (long index = 0; index < count; ++index) {
            const pid_t pid = getPid(&ids[index]);
            if (pid > 0)
                window.pid = pid;
        }
        destroy(count, ids);
    }
}

} // namespace

QList<Window> windows(bool flatpak)
{
    // wmctrl -lpx columns are ID, desktop, PID, class, hostname, and title.
    static const QRegularExpression row(QStringLiteral(R"(^\s*(\S+)\s+\S+\s+(\S+)\s+\S+\s+\S+(?:\s+(.*))?$)"));
    QList<Window> result;
    const auto lines = runTool({"wmctrl", "-lpx"}).split(u'\n');
    for (const QString &line : lines) {
        const auto match = row.match(line);
        if (!match.hasMatch())
            continue;
        bool validId = false;
        bool validPid = false;
        const auto id = match.captured(1).toULong(&validId, 16);
        const auto pid = match.captured(2).toInt(&validPid);
        if (validId && validPid) {
            result.append({QStringLiteral("0x%1").arg(id, 8, 16, QChar(u'0')), pid, match.captured(3)});
        }
    }
    if (flatpak && !result.isEmpty())
        verifyFlatpakOwners(result);
    return result;
}

QList<Window> titledWindows(const QList<Window> &candidates, const QString &title)
{
    if (title.isEmpty())
        return candidates;
    const QString needle = title.trimmed().toCaseFolded();
    QList<Window> exact;
    QList<Window> partial;
    for (const Window &window : candidates) {
        const QString folded = window.title.toCaseFolded();
        if (folded.trimmed() == needle)
            exact.append(window);
        else if (folded.contains(needle))
            partial.append(window);
    }
    return exact.isEmpty() ? partial : exact;
}

QList<Window> checkedWindows(const QList<Window> &candidates, const Processes &owners)
{
    QList<Window> result;
    for (const Window &window : candidates) {
        const auto owner = owners.constFind(window.pid);
        if (owner != owners.cend() && sameProcess(*owner))
            result.append(window);
    }
    return result;
}

void placeWindow(const Window &window, const Options &options)
{
    const std::pair<QChar, QString> flags[] = {
        {u'F', "fullscreen"}, {u'Y', "sticky"}, {u'O', "above"}, {u'B', "below"}
    };
    for (const auto &[flag, state] : flags) {
        if (options.placement.contains(flag) && (flag != u'B' || !options.placement.contains(u'O')))
            runTool({"wmctrl", "-i", "-r", window.id, "-b", QStringLiteral("add,") + state});
    }
    if (options.placement.contains(u'H'))
        runTool({"xdotool", "windowminimize", window.id});
}
