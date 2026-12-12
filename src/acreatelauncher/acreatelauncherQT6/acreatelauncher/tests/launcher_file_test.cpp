#include "desktopentry.h"
#include "launcherfile.h"
#include "launcherinvocation.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QUrl>

namespace {

QByteArray readContents(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
}

bool expect(bool condition, const QString &message)
{
    if (!condition)
        qCritical("%s", qPrintable(message));
    return condition;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTemporaryDir directory;
    if (!expect(directory.isValid() && QDir(directory.path()).mkdir(QStringLiteral("Local # Test")),
                "Could not create the test directory."))
        return 1;

    const QString path = directory.filePath(QStringLiteral("Local # Test/org.test.Writer.desktop"));
    const QByteArray source = "# Original comment\n[Desktop Entry]\nType=Application\nName=Writer\nName[fr]=Edition\n"
                              "Comment=Original note\nExec=writer --open %U\nDBusActivatable=true\n"
                              "Categories=Office;\nActions=Browse;\nX-Custom=true\n\n"
                              "[Desktop Action Browse]\nName=Browse\nExec=writer --browse\n";
    QString error;
    if (!expect(saveLauncherFile(path, source, true, error, nullptr, false), error)
        || !expect(!saveLauncherFile(path, "replacement", true, error, nullptr, false)
                    && readContents(path) == source, "A new launcher clobbered an existing file."))
        return 1;

    const auto uri = QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded);
    LauncherInvocation invocation;
    if (!expect(parseLauncherInvocation({QStringLiteral("launcher"), QStringLiteral("--print-saved-uri"), uri},
                                       invocation, error), error)
        || !expect(invocation.mode == LauncherInvocation::Mode::Edit && invocation.path == path
                    && invocation.printSavedUri, "The encoded file URI did not resolve to the existing launcher."))
        return 1;

    qputenv("LC_ALL", "fr_CA.UTF-8");
    qputenv("LANGUAGE", "fr_CA:fr");
    LauncherFile document;
    if (!expect(document.load(invocation.path, error), error)
        || !expect(document.fields().name == QStringLiteral("Edition")
                    && document.serialize(document.fields(), {}) == source,
                   "Opening and saving an unchanged localized launcher altered its contents."))
        return 1;

    auto fields = document.fields();
    fields.comment = QStringLiteral("Edited note");
    QByteArray expected = source;
    expected.replace("Comment=Original note", "Comment=Edited note");
    const auto edited = document.serialize(fields, {});
    if (!expect(edited == expected, "Editing the comment altered Exec, actions, translations, or other metadata.")
        || !expect(!saveLauncherFile(path, edited, true, error, &edited) && readContents(path) == source,
                   "Saving a stale edit replaced the file.")
        || !expect(saveLauncherFile(path, edited, false, error, &source), error)
        || !expect(readContents(path) == edited && QFileInfo(path).isExecutable(),
                   "The edit did not preserve the launcher's executable permission."))
        return 1;

    DesktopEntry managed;
    managed.command = {QStringLiteral("writer")};
    managed.useAtoggle = true;
    const auto toggled = document.serialize(fields, managed);
    return expect(toggled.contains("Exec=/usr/bin/atoggle -p writer\nDBusActivatable=false\n"),
                  "D-Bus activation would bypass the selected atoggle command.") ? 0 : 1;
}
