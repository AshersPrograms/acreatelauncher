#include "mainwindow.h"

#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QGroupBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QUrl>

namespace {

bool expect(bool condition, const char *message)
{
    if (!condition)
        qCritical("%s", message);
    return condition;
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
}

bool writeFile(const QString &path, const QByteArray &contents)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
}

std::optional<ToggleCommand> readToggle(const QString &path)
{
    LauncherFile document;
    QString error;
    QStringList arguments;
    if (!document.load(path, error) || !parseCommand(unescapeDesktopValue(document.fields().command), arguments))
        return std::nullopt;
    return parseToggleCommand(arguments, document.fields().workingDirectory);
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QTemporaryDir directory;
    if (!expect(directory.isValid(), "Could not create test directory."))
        return 1;
    const QString path = directory.filePath(QStringLiteral("panel launcher.desktop"));
    const QByteArray source = "[Desktop Entry]\nType=Application\nName=Game Hub\n"
                              "Exec=/usr/bin/atoggle -nOY -p \"elnisig --open %U\" -a \"--name 'Two words'\" -S \"Game Hub 100%%\" -d\n"
                              "Comment=Original\n";
    LauncherInvocation invocation;
    QString error;
    if (!expect(writeFile(path, source), "Could not write launcher fixture.")
        || !expect(parseLauncherInvocation({QStringLiteral("launcher"), QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded)},
                                          invocation, error), "Could not resolve launcher file URI."))
        return 1;

    LauncherFile document;
    if (!expect(document.load(path, error), "Could not load launcher fixture."))
        return 1;
    const auto original = readToggle(path);
    if (!expect(original.has_value(), "Could not parse atoggle fixture."))
        return 1;

    {
        MainWindow window(invocation, document);
        const auto check = [&window](const char *name) { return window.findChild<QCheckBox *>(name)->isChecked(); };
        if (!expect(check("checkBox_One_Instance") && check("checkBox_OnTop") && check("checkBox_sticky")
                    && !check("checkBox_toggle") && !check("checkBox_Turn_Off") && !check("checkBox_Always_Launch")
                    && !check("checkBox_BelowOthers") && !check("checkBox_Minimized") && !check("checkBox_fullscreen"),
                    "The dialog did not restore the active click and placement options.")
            || !expect(window.findChild<QLineEdit *>("lineEdit_Command")->text() == QStringLiteral("elnisig --open %U --name 'Two words'"),
                       "The dialog did not restore the target command and arguments.")
            || !expect(window.findChild<QLineEdit *>("lineEdit_Additional_Toggle_Options")->text() == QStringLiteral("-S 'Game Hub 100%' -d"),
                       "The dialog did not restore extra atoggle options."))
            return 1;

        window.findChild<QLineEdit *>("lineEdit_Comment")->setText(QStringLiteral("Edited"));
        window.findChild<QPushButton *>("pushButton_Create")->click();
        QByteArray expected = source;
        expected.replace("Comment=Original", "Comment=Edited");
        if (!expect(window.savedPath() == path && readFile(path) == expected,
                    "Saving an unrelated edit changed the original atoggle command."))
            return 1;
    }

    if (!expect(document.load(path, error), "Could not reload the edited launcher."))
        return 1;
    {
        MainWindow window(invocation, document);
        window.findChild<QCheckBox *>("checkBox_Always_Launch")->click();
        window.findChild<QCheckBox *>("checkBox_BelowOthers")->click();
        window.findChild<QCheckBox *>("checkBox_fullscreen")->click();
        window.findChild<QPushButton *>("pushButton_Create")->click();
        const auto changed = readToggle(path);
        if (!expect(window.savedPath() == path && changed && changed->mode == QStringLiteral("-N")
                    && changed->placementOptions == QStringList({QStringLiteral("-B"), QStringLiteral("-F"), QStringLiteral("-Y")})
                    && changed->targetOptions == original->targetOptions && changed->additionalOptions == original->additionalOptions
                    && changed->executable == original->executable,
                    "Editing the checkboxes changed other atoggle options or the target arguments."))
            return 1;
    }

    if (!expect(document.load(path, error), "Could not reload the updated options."))
        return 1;
    {
        MainWindow window(invocation, document);
        window.findChild<QCheckBox *>("checkBox_Always_Launch")->click();
        window.findChild<QCheckBox *>("checkBox_BelowOthers")->click();
        window.findChild<QCheckBox *>("checkBox_fullscreen")->click();
        window.findChild<QCheckBox *>("checkBox_sticky")->click();
        window.findChild<QLineEdit *>("lineEdit_Additional_Toggle_Options")->clear();
        window.findChild<QPushButton *>("pushButton_Create")->click();
        if (!expect(window.savedPath() == path && readFile(path).contains("Exec=elnisig --open %U --name \"Two words\"\n"),
                    "Clearing the atoggle options did not restore the direct application command."))
            return 1;
    }

    for (const auto &fixture : QList<QPair<QByteArray, const char *>>{
             {"atoggle -O -p app", "checkBox_toggle"},
             {"atoggle -k -p app", "checkBox_Turn_Off"},
             {"atoggle -N -p app", "checkBox_Always_Launch"},
             {"atoggle", "checkBox_toggle"}}) {
        if (!expect(writeFile(path, "[Desktop Entry]\nType=Application\nName=Application\nExec=" + fixture.first + '\n')
                    && document.load(path, error), "Could not load mode fixture."))
            return 1;
        MainWindow window(invocation, document);
        if (!expect(window.findChild<QCheckBox *>(fixture.second)->isChecked(), "A click mode was not restored."))
            return 1;
    }

    const QString romDirectory = directory.filePath(QStringLiteral("Game ROMs"));
    if (!expect(QDir().mkdir(romDirectory), "Could not create a path containing spaces."))
        return 1;
    const QByteArray panelSource = "[Desktop Entry]\nType=Application\nName=Game Hub\nExec=atoggle -OHY -p elnisig -a \""
                                   + romDirectory.toUtf8() + "\" -S \"Game Hub\"\n";
    if (!expect(writeFile(path, panelSource) && document.load(path, error), "Could not load a panel launcher."))
        return 1;
    {
        MainWindow window(invocation, document);
        if (!expect(window.findChild<QCheckBox *>("checkBox_toggle")->isChecked()
                    && window.findChild<QCheckBox *>("checkBox_OnTop")->isChecked()
                    && window.findChild<QCheckBox *>("checkBox_Minimized")->isChecked()
                    && window.findChild<QCheckBox *>("checkBox_sticky")->isChecked()
                    && window.findChild<QLineEdit *>("lineEdit_Command")->text() == QStringLiteral("elnisig ") + quoteCommandArgument(romDirectory),
                    "The dialog did not preserve a panel launcher's existing path argument."))
            return 1;
    }

    if (!expect(writeFile(path, "[Desktop Entry]\nType=Application\nName=Application\nExec=editor atoggle -O\n")
                && document.load(path, error), "Could not load a plain launcher."))
        return 1;
    {
        MainWindow window(invocation, document);
        if (!expect(!window.findChild<QCheckBox *>("checkBox_toggle")->isChecked()
                    && !window.findChild<QCheckBox *>("checkBox_OnTop")->isChecked()
                    && window.findChild<QLineEdit *>("lineEdit_Command")->text() == QStringLiteral("editor atoggle -O"),
                    "An application argument was mistaken for the atoggle executable."))
            return 1;
    }
    return 0;
}
