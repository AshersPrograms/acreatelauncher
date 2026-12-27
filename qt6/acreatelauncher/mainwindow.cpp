// Filename: mainwindow.cpp
// Additional Authors: OpenAI Codex (GPT-6)
// Additional Credits: OpenAI Codex (GPT-6) - protected launcher save dialog
// Last_Modified: 2026-12-26
#include "mainwindow.h"
#include <QCheckBox>
#include <QSettings>
#include <QPushButton>

#include "applicationcatalog.h"
#include "desktopentry.h"
#include "iconcompletion.h"
#include "ui_mainwindow.h"

#include <QCompleter>
#include <QCryptographicHash>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QIcon>
#include <QMessageBox>
#include <QProcess>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>

namespace {

constexpr int ApplicationSearchRole = Qt::UserRole + 1;
constexpr int ApplicationIndexRole = Qt::UserRole + 2;
const QString trustAttribute = QStringLiteral("metadata::xfce-exe-checksum");

class ApplicationCompleter : public QCompleter
{
public:
    using QCompleter::QCompleter;

    QString pathFromIndex(const QModelIndex &index) const override
    {
        return index.data(Qt::DisplayRole).toString();
    }
};

void showMessage(QWidget *parent, QMessageBox::Icon icon, const QString &title, const QString &text)
{
    QMessageBox message(icon, title, text, QMessageBox::Ok, parent);
    message.setTextFormat(Qt::PlainText);
    message.exec();
}

QByteArray gioOutput(const QStringList &arguments)
{
    QProcess gio;
    gio.start(QStringLiteral("gio"), arguments, QIODevice::ReadOnly);
    if (!gio.waitForFinished(1500)) {
        if (gio.state() != QProcess::NotRunning) {
            gio.kill();
            gio.waitForFinished(500);
        }
        return {};
    }
    if (gio.exitStatus() != QProcess::NormalExit || gio.exitCode() != 0)
        return {};
    return gio.readAllStandardOutput();
}

QByteArray launcherChecksum(const QByteArray &contents)
{
    return QCryptographicHash::hash(contents, QCryptographicHash::Sha256).toHex();
}

bool isTrustedLauncher(const QString &uri, const QByteArray &contents)
{
    const QByteArray attribute = trustAttribute.toUtf8() + ": " + launcherChecksum(contents);
    const QByteArray attributes = gioOutput({QStringLiteral("info"), QStringLiteral("-a"), trustAttribute, uri});
    for (const QByteArray &line : attributes.split('\n')) {
        if (line.trimmed() == attribute)
            return true;
    }
    return false;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : MainWindow(LauncherInvocation{}, LauncherFile{}, parent)
{
}

MainWindow::MainWindow(const LauncherInvocation &request, const LauncherFile &loadedDocument, QWidget *parent)
    : QMainWindow(parent), ui(std::make_unique<Ui::MainWindow>()), invocation(request), document(loadedDocument),
      type(document.isLoaded() ? document.fields().type : invocation.type),
      commandUsesDesktopSyntax(invocation.mode != LauncherInvocation::Mode::Standalone)
{
    ui->setupUi(this);
    const bool application = type == LauncherType::Application;
    const bool link = type == LauncherType::Link;
    if (application)
        setupApplicationCompletion();
    installIconCompletion(ui->lineEdit_Icons_Location);

    const auto &fields = document.fields();
    ui->lineEdit_ProperName->setText(invocation.name.value_or(fields.name));
    ui->lineEdit_Comment->setText(invocation.comment.value_or(fields.comment));
    ui->lineEdit_Command->setText(link ? invocation.url.value_or(fields.url) : invocation.command.value_or(fields.command));
    ui->lineEdit_Working_Directory->setText(fields.workingDirectory);
    ui->lineEdit_Icons_Location->setText(invocation.icon.value_or(fields.icon));
    ui->checkBox_Run_In_Terminal->setChecked(fields.terminal);
    ui->checkBox_Use_Startup_Notification->setChecked(fields.startupNotify);

    if (invocation.mode != LauncherInvocation::Mode::Standalone) {
        ui->pushButton_Quit->setText(tr("Cancel"));
        if (document.isLoaded())
            ui->pushButton_Create->setText(tr("Save"));
        if (link)
            setWindowTitle(document.isLoaded() ? tr("Edit URL Link") : tr("Create URL Link"));
        else if (!application)
            setWindowTitle(document.isLoaded() ? tr("Edit Directory Entry") : tr("Create Directory Entry"));
        else
            setWindowTitle(document.isLoaded() ? tr("Edit Launcher") : tr("Create Launcher"));
    }
    if (link)
        ui->label_Command->setText(tr("&URL"));
    if (!application) {
        ui->lineEdit_ProperName->setPlaceholderText({});
        ui->label_Command->setVisible(link);
        ui->lineEdit_Command->setVisible(link);
        ui->label_WorkingDirectory->hide();
        ui->lineEdit_Working_Directory->hide();
        ui->pushButton_Find_Command->hide();
        ui->pushButton_Find_Working_Directory->hide();
        ui->groupBox_Run_Time_Options->hide();
        ui->groupBox_Toggle_Options->hide();
        ui->groupBox_Start_Options->hide();
        ui->additionalToggleOptions->hide();
    }

    connect(ui->pushButton_Find_Command, &QPushButton::clicked, this, &MainWindow::findCommand);
    connect(ui->pushButton_Find_Working_Directory, &QPushButton::clicked,
            this, &MainWindow::findWorkingDirectory);
    connect(ui->pushButton_Find_Icons_Location, &QPushButton::clicked, this, &MainWindow::findIcon);
    connect(ui->pushButton_Help, &QPushButton::clicked, this, &MainWindow::showHelp);
    connect(ui->pushButton_About, &QPushButton::clicked, this, [this] {
        QMessageBox::about(this, tr("About A Create Launcher"),
                           tr("A Create Launcher for Qt 6\n\nAshers Programs"));
    });
    connect(ui->pushButton_Quit, &QPushButton::clicked, this, &QWidget::close);
    connect(ui->pushButton_Create, &QPushButton::clicked, this, &MainWindow::createLauncher);

    const QList<QCheckBox *> modes{ui->checkBox_toggle, ui->checkBox_One_Instance, ui->checkBox_Turn_Off,
                                   ui->checkBox_Always_Launch};
    for (auto *selected : modes) {
        connect(selected, &QCheckBox::clicked, this, [modes, selected](bool checked) {
            if (checked) {
                for (auto *mode : modes) {
                    if (mode != selected)
                        mode->setChecked(false);
                }
            }
        });
    }

    const auto exclude = [this](QCheckBox *first, QCheckBox *second) {
        connect(first, &QCheckBox::clicked, this, [second](bool checked) {
            if (checked)
                second->setChecked(false);
        });
        connect(second, &QCheckBox::clicked, this, [first](bool checked) {
            if (checked)
                first->setChecked(false);
        });
    };
    exclude(ui->checkBox_OnTop, ui->checkBox_BelowOthers);
    exclude(ui->checkBox_Minimized, ui->checkBox_fullscreen);

    connect(ui->checkBox_Turn_Off, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked) {
            for (auto *placement : ui->groupBox_Start_Options->findChildren<QCheckBox *>())
                placement->setChecked(false);
        }
        ui->groupBox_Start_Options->setEnabled(!checked);
    });

    if (application)
        loadToggleOptions();
}

MainWindow::~MainWindow() = default;

QString MainWindow::savedPath() const
{
    return savedFile;
}

void MainWindow::setupApplicationCompletion()
{
    const auto applications = loadApplicationCatalog();
    auto *completer = new ApplicationCompleter(ui->lineEdit_ProperName);
    auto *model = new QStandardItemModel(completer);
    for (qsizetype index = 0; index < applications.size(); ++index) {
        const auto &application = applications.at(index);
        const QIcon icon = QDir::isAbsolutePath(application.icon) ? QIcon(application.icon)
                                                                 : QIcon::fromTheme(application.icon);
        auto *item = new QStandardItem(icon, application.name);
        item->setData(application.name + u'\n' + application.comment, ApplicationSearchRole);
        item->setData(index, ApplicationIndexRole);
        item->setToolTip(application.comment.isEmpty() ? application.desktopId
                            : application.comment + u'\n' + application.desktopId);
        model->appendRow(item);
    }

    completer->setModel(model);
    completer->setCompletionRole(ApplicationSearchRole);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setFilterMode(Qt::MatchContains);
    ui->lineEdit_ProperName->setCompleter(completer);
    connect(completer, qOverload<const QModelIndex &>(&QCompleter::activated), this,
            [this, applications](const QModelIndex &index) {
        const auto &application = applications.at(index.data(ApplicationIndexRole).toLongLong());
        ui->lineEdit_ProperName->setText(application.name);
        ui->lineEdit_Comment->setText(application.comment);
        ui->lineEdit_Command->setText(application.command);
        commandUsesDesktopSyntax = false;
        ui->lineEdit_Working_Directory->setText(application.workingDirectory);
        ui->lineEdit_Icons_Location->setText(application.icon);
        ui->checkBox_Run_In_Terminal->setChecked(application.terminal);
        ui->checkBox_Use_Startup_Notification->setChecked(application.startupNotify);
    });
}

void MainWindow::findCommand()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Choose an executable"),
                                                      QStringLiteral("/usr/bin"));
    if (path.isEmpty())
        return;
    if (!QFileInfo(path).isExecutable()) {
        showMessage(this, QMessageBox::Warning, tr("Choose an executable"),
                    tr("The selected file is not executable."));
        return;
    }
    commandUsesDesktopSyntax = false;
    ui->lineEdit_Command->setText(quoteCommandArgument(path));
}

void MainWindow::findWorkingDirectory()
{
    const QString path = QFileDialog::getExistingDirectory(this, tr("Choose a working directory"),
                                                          ui->lineEdit_Working_Directory->text());
    if (!path.isEmpty())
        ui->lineEdit_Working_Directory->setText(path);
}

void MainWindow::findIcon()
{
    const QFileInfo current(resolveIconPath(ui->lineEdit_Icons_Location->text()));
    const QString start = current.isAbsolute() && current.exists()
        ? current.absoluteFilePath() : QStringLiteral("/usr/share/pixmaps");
    const QString filter = tr("Images (%1);;All files (*)").arg(iconImageNameFilters().join(u' '));
    const QString path = QFileDialog::getOpenFileName(this, tr("Choose an icon"), start, filter);
    if (!path.isEmpty())
        ui->lineEdit_Icons_Location->setText(path);
}

void MainWindow::showHelp()
{
    if (type != LauncherType::Application) {
        showMessage(this, QMessageBox::Information, tr("A Create Launcher Help"),
                    type == LauncherType::Link ? tr("Enter a name and an absolute URL. Choose an icon if needed.")
                                               : tr("Enter a name and optionally choose an icon for the directory entry."));
        return;
    }
    showMessage(this, QMessageBox::Information, tr("A Create Launcher Help"),
                tr("Start typing in Name and choose an installed application to fill in its launcher details. "
                   "For a custom launcher, enter your own name and command, for example kate \"My Notes.txt\". "
                   "Use sh -c with a quoted script if your command needs a pipe or redirection.\n\n"
                   "In Icon, type a name to search /usr/share/pixmaps, enter a path to browse its folders, "
                   "or use Find to pick an image. You can also enter a theme icon name such as utilities-terminal.\n\n"
                   "Toggle starts or stops the application. One Instance Only starts it or raises its "
                   "existing window. Turn Off stops it if it is running. These actions and the Start "
                   "options use atoggle. Window placement requires X11. For an interactive terminal application, "
                   "use Run in Terminal on its own, since atoggle launches the application separately.\n\n"
                   "Choose Create to save a new launcher, or Save when editing an existing one."));
}

QString MainWindow::destinationPath(const QString &name) const
{
    if (invocation.mode == LauncherInvocation::Mode::Standalone) {
        const QString desktop = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
        return desktop.isEmpty() ? QString() : QDir(desktop).filePath(name + QStringLiteral(".desktop"));
    }
    if (document.isLoaded() || !QFileInfo(invocation.path).isDir())
        return invocation.path;

    const QDir directory(invocation.path);
    const QFileInfo filename(launcherFileName(name, type));
    QString path = directory.filePath(filename.fileName());
    for (int number = 1; QFileInfo::exists(path) || QFileInfo(path).isSymLink(); ++number) {
        path = directory.filePath(filename.completeBaseName() + QString::number(number) + u'.' + filename.suffix());
    }
    return path;
}

void MainWindow::loadToggleOptions()
{
    const QString command = unescapeDesktopValue(ui->lineEdit_Command->text());
    const QString workingDirectory = ui->lineEdit_Working_Directory->text();
    QStringList arguments;
    if (!parseCommand(command, arguments))
        return;

    loadedToggle = parseToggleCommand(arguments, workingDirectory);
    if (!loadedToggle)
        return;

    const ToggleCommand &displayed = *loadedToggle;
    ui->checkBox_toggle->setChecked(displayed.mode.isEmpty() && !displayed.informational);
    ui->checkBox_One_Instance->setChecked(displayed.mode == QStringLiteral("-n"));
    ui->checkBox_Turn_Off->setChecked(displayed.mode == QStringLiteral("-k"));
    ui->checkBox_Always_Launch->setChecked(displayed.mode == QStringLiteral("-N"));
    ui->checkBox_OnTop->setChecked(displayed.placementOptions.contains(QStringLiteral("-O")));
    ui->checkBox_BelowOthers->setChecked(displayed.placementOptions.contains(QStringLiteral("-B")));
    ui->checkBox_Minimized->setChecked(displayed.placementOptions.contains(QStringLiteral("-H")));
    ui->checkBox_fullscreen->setChecked(displayed.placementOptions.contains(QStringLiteral("-F")));
    ui->checkBox_sticky->setChecked(displayed.placementOptions.contains(QStringLiteral("-Y")));

    QStringList target;
    for (QString argument : displayed.command) {
        argument.replace(QStringLiteral("%%"), QStringLiteral("%"));
        target.append(quoteCommandArgument(argument));
    }
    loadedToggleCommandText = target.join(u' ');
    ui->lineEdit_Command->setText(loadedToggleCommandText);
    commandUsesDesktopSyntax = false;

    QStringList additional;
    for (QString argument : displayed.additionalOptions) {
        argument.replace(QStringLiteral("%%"), QStringLiteral("%"));
        additional.append(quoteCommandArgument(argument));
    }
    ui->lineEdit_Additional_Toggle_Options->setText(additional.join(u' '));

    DesktopEntry entry;
    configureToggleOptions(entry);
    loadedToggleOptions = entry.toggleOptions;
    loadedAdditionalOptions = entry.additionalToggleOptions;
}

bool MainWindow::configureToggleOptions(DesktopEntry &entry) const
{
    if (ui->checkBox_OnTop->isChecked())
        entry.toggleOptions << QStringLiteral("-O");
    if (ui->checkBox_BelowOthers->isChecked())
        entry.toggleOptions << QStringLiteral("-B");
    if (ui->checkBox_Minimized->isChecked())
        entry.toggleOptions << QStringLiteral("-H");
    if (ui->checkBox_fullscreen->isChecked())
        entry.toggleOptions << QStringLiteral("-F");
    if (ui->checkBox_sticky->isChecked())
        entry.toggleOptions << QStringLiteral("-Y");

    bool informational = false;
    const QString additional = ui->lineEdit_Additional_Toggle_Options->text().trimmed();
    if (!additional.isEmpty()) {
        QStringList arguments;
        if (!parseCommand(QStringLiteral("atoggle ") + additional, arguments))
            return false;
        const auto parsed = parseToggleCommand(arguments, {});
        if (!parsed || !parsed->targetOptions.isEmpty() || !parsed->mode.isEmpty() || !parsed->placementOptions.isEmpty()
            || parsed->additionalOptions.isEmpty())
            return false;
        entry.additionalToggleOptions = parsed->additionalOptions;
        informational = parsed->informational;
    }

    const bool toggle = ui->checkBox_toggle->isChecked();
    if (ui->checkBox_One_Instance->isChecked())
        entry.toggleOptions.prepend(QStringLiteral("-n"));
    else if (ui->checkBox_Turn_Off->isChecked())
        entry.toggleOptions.prepend(QStringLiteral("-k"));
    else if (ui->checkBox_Always_Launch->isChecked()
             || (!toggle && !informational && (!entry.toggleOptions.isEmpty() || !entry.additionalToggleOptions.isEmpty())))
        entry.toggleOptions.prepend(QStringLiteral("-N"));
    entry.useAtoggle = toggle || !entry.toggleOptions.isEmpty() || !entry.additionalToggleOptions.isEmpty();
    return true;
}

void MainWindow::createLauncher()
{
    const auto invalidInput = [this](QLineEdit *field, const QString &message) {
        showMessage(this, QMessageBox::Warning, tr("Check launcher details"), message);
        field->setFocus();
    };
    const bool standalone = invocation.mode == LauncherInvocation::Mode::Standalone;
    const bool editing = document.isLoaded();
    const bool application = type == LauncherType::Application;
    const auto &original = document.fields();

    LauncherFields fields;
    fields.type = type;
    fields.name = ui->lineEdit_ProperName->text();
    if (!editing || fields.name != original.name)
        fields.name = fields.name.trimmed();
    if (fields.name.trimmed().isEmpty() || std::any_of(fields.name.cbegin(), fields.name.cend(), [](QChar character) {
            return character.category() == QChar::Other_Control;
        })) {
        invalidInput(ui->lineEdit_ProperName, tr("Enter a name without control characters."));
        return;
    }
    if (standalone && (fields.name.startsWith(u'.') || fields.name.contains(u'/'))) {
        invalidInput(ui->lineEdit_ProperName, tr("Enter a name without slashes or a leading dot."));
        return;
    }
    const QString path = destinationPath(fields.name);
    if (path.isEmpty()) {
        showMessage(this, QMessageBox::Warning, tr("Could not save launcher"), tr("Could not find your Desktop folder."));
        return;
    }

    fields.comment = ui->lineEdit_Comment->text();
    fields.icon = ui->lineEdit_Icons_Location->text();
    if (!editing || fields.icon != original.icon)
        fields.icon = resolveIconPath(fields.icon);

    DesktopEntry entry;
    std::optional<QString> rawExec;
    if (application) {
        fields.command = ui->lineEdit_Command->text();
        fields.workingDirectory = ui->lineEdit_Working_Directory->text();
        fields.terminal = ui->checkBox_Run_In_Terminal->isChecked();
        fields.startupNotify = ui->checkBox_Use_Startup_Notification->isChecked();
        if ((!editing || fields.workingDirectory != original.workingDirectory) &&
            !fields.workingDirectory.isEmpty() && !QDir::isAbsolutePath(fields.workingDirectory)) {
            invalidInput(ui->lineEdit_Working_Directory, tr("Use an absolute path for the working directory."));
            return;
        }

        if (!configureToggleOptions(entry)) {
            invalidInput(ui->lineEdit_Additional_Toggle_Options,
                         tr("Enter valid additional atoggle options. Use the command and checkboxes for the application, click behavior, and start options."));
            return;
        }
        const bool sameTarget = loadedToggle && fields.command == loadedToggleCommandText && !commandUsesDesktopSyntax;
        const bool sameAdditional = loadedToggle && entry.additionalToggleOptions == loadedAdditionalOptions;
        const bool sameToggle = sameTarget && entry.useAtoggle && entry.toggleOptions == loadedToggleOptions && sameAdditional;
        const bool commandChanged = !editing || fields.command != original.command || !commandUsesDesktopSyntax || entry.useAtoggle;
        if (editing && sameToggle && !invocation.command) {
            // An unrelated edit should preserve the exact original Exec value.
            fields.command = original.command;
            entry = {};
        } else if (commandChanged) {
            const QString command = commandUsesDesktopSyntax ? unescapeDesktopValue(fields.command) : fields.command;
            if (!parseCommand(command, entry.command) || fields.command.contains(u'\r') || fields.command.contains(u'\n')) {
                invalidInput(ui->lineEdit_Command, tr("Enter an executable and finish any quoted or escaped arguments."));
                return;
            }
            if (entry.useAtoggle && commandUsesDesktopSyntax) {
                entry.command = applicationCommandFromDesktopExec(command, fields.name, fields.icon, path,
                                                                  fields.workingDirectory);
            }
            if (entry.useAtoggle && loadedToggle)
                entry.toggleExecutable = loadedToggle->executable;
            if (entry.useAtoggle && sameAdditional) {
                entry.additionalToggleOptions = loadedToggle->additionalOptions;
                entry.additionalToggleOptionsUseDesktopSyntax = true;
            }
            if (entry.useAtoggle && sameTarget) {
                entry.toggleTargetOptions = loadedToggle->targetOptions;
            } else if (entry.useAtoggle && (entry.command.isEmpty() || !unwrapToggleCommand(entry.command, fields.workingDirectory))) {
                invalidInput(ui->lineEdit_Command,
                             tr("Enter the application command on its own when using toggle or start options."));
                return;
            }
            if (!entry.useAtoggle && sameTarget) {
                entry.command = loadedToggle->command;
                entry.commandUsesDesktopSyntax = true;
            }
            if (!entry.useAtoggle && entry.command.first().contains(u'=')) {
                invalidInput(ui->lineEdit_Command, tr("The executable name or path must not contain an equals sign."));
                return;
            }
            if (commandUsesDesktopSyntax && !entry.useAtoggle)
                rawExec = fields.command;
        }
    } else if (type == LauncherType::Link) {
        fields.url = ui->lineEdit_Command->text();
        if (!editing || fields.url != original.url) {
            fields.url = fields.url.trimmed();
            const QUrl url(fields.url, QUrl::StrictMode);
            if (!url.isValid() || url.isRelative()) {
                invalidInput(ui->lineEdit_Command, tr("Enter an absolute URL such as https://example.org."));
                return;
            }
        }
    }

    const QByteArray contents = document.serialize(fields, entry, rawExec);
    if (contents.isEmpty()) {
        showMessage(this, QMessageBox::Warning, tr("Could not save launcher"), tr("Could not format the desktop entry."));
        return;
    }

    const QFileInfo existing(path);
    if (existing.isSymLink() || (existing.exists() && !existing.isFile())) {
        showMessage(this, QMessageBox::Warning, tr("Could not save launcher"),
                    tr("The destination is already used by a folder, link, or special file. Choose another name."));
        return;
    }
    const bool unique = invocation.mode == LauncherInvocation::Mode::Create && QFileInfo(invocation.path).isDir();
    const bool replaceExisting = editing || (existing.exists() && !unique);
    if (replaceExisting && !editing) {
        QMessageBox confirm(QMessageBox::Question, tr("Replace launcher"),
                            tr("Replace the existing launcher at %1?").arg(path),
                            QMessageBox::Yes | QMessageBox::No, this);
        confirm.setTextFormat(Qt::PlainText);
        confirm.setDefaultButton(QMessageBox::No);
        if (confirm.exec() != QMessageBox::Yes)
            return;
    }
    const QString directory = existing.absolutePath();
    if (standalone && !QDir().mkpath(directory)) {
        showMessage(this, QMessageBox::Warning, tr("Could not save launcher"),
                    tr("Could not create the Desktop folder at %1.").arg(directory));
        return;
    }

    const QByteArray originalContents = document.originalContents();
    const QString uri = QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded);
    const bool executable = type != LauncherType::Directory;
    const bool trust = executable && (!editing || isTrustedLauncher(uri, originalContents));
    QString error;
    if (editing && existing.isFile() && !existing.isWritable()) {
        QProcess groups;
        groups.start("/usr/bin/id", {"-Gn"});
        const bool administrator = groups.waitForFinished()
            && groups.readAllStandardOutput().trimmed().split(' ').contains("sudo");
        if (!administrator) {
            QMessageBox::information(this, tr("Permission required"),
                tr("You do not have permission to change system-wide desktop icons. "
                   "Add the launcher to your Desktop or panel and edit the copy there."));
            return;
        }

        QSettings settings;
        const QString preference = QStringLiteral("SkipSystemLauncherWarning");
        if (!settings.value(preference, false).toBool()) {
            QMessageBox warning(QMessageBox::Warning, tr("Change system-wide desktop icon"),
                tr("You are about to change how this desktop icon looks or behaves for everyone on this system. "
                   "An application update may replace your changes."),
                QMessageBox::Cancel, this);
            auto *skip = new QCheckBox(tr("Don't show again"), &warning);
            warning.setCheckBox(skip);
            auto *proceed = warning.addButton(tr("Continue"), QMessageBox::AcceptRole);
            warning.setDefaultButton(QMessageBox::Cancel);
            warning.exec();
            if (warning.clickedButton() != proceed)
                return;
            settings.setValue(preference, skip->isChecked());
        }
        QMessageBox::information(this, tr("Administrator authentication"),
            tr("Please enter the system administrator’s password in the authentication dialog to change the desktop icon system-wide."));

        // Keep the GUI unprivileged. Verify the original bytes before atomic replacement.
        QProcess writer;
        writer.start("/usr/bin/pkexec", {"/usr/bin/python3", "-I", "-S", "-c", R"PY(
import hashlib, os, stat, sys, tempfile
path, digest = sys.argv[1:]
if not path.endswith('.desktop') or not path.startswith(('/usr/share/applications/', '/usr/local/share/applications/', '/var/lib/flatpak/app/')) or os.path.realpath(path) != path:
    sys.exit('Unsupported system launcher path')
info = os.lstat(path)
if not stat.S_ISREG(info.st_mode) or info.st_uid != 0 or info.st_mode & 0o6022:
    sys.exit('Unexpected launcher ownership or permissions')
data = sys.stdin.buffer.read()
with tempfile.NamedTemporaryFile(dir=os.path.dirname(path), delete=False) as output:
    try:
        output.write(data)
        output.flush()
        os.fchown(output.fileno(), 0, info.st_gid)
        os.fchmod(output.fileno(), stat.S_IMODE(info.st_mode))
        with open(path, 'rb') as original:
            if hashlib.sha256(original.read()).hexdigest() != digest:
                sys.exit('Launcher changed. Reopen it before saving.')
        os.replace(output.name, path)
    finally:
        if os.path.exists(output.name):
            os.unlink(output.name)
)PY", existing.absoluteFilePath(), QString::fromLatin1(QCryptographicHash::hash(originalContents, QCryptographicHash::Sha256).toHex())});
        if (!writer.waitForStarted()) {
            QMessageBox::warning(this, tr("Could not start authentication"), writer.errorString());
            return;
        }
        writer.write(contents);
        writer.closeWriteChannel();
        if (!writer.waitForFinished(-1) || writer.exitStatus() != QProcess::NormalExit || writer.exitCode()) {
            if (writer.exitCode() != 126)
                showMessage(this, QMessageBox::Warning, tr("Could not save launcher"),
                            tr("Administrator access failed. You can edit a copy on your Desktop or panel.\n%1")
                                .arg(QString::fromUtf8(writer.readAllStandardError())));
            return;
        }
    } else if (!saveLauncherFile(path, contents, executable && !editing, error,
                          editing ? &originalContents : nullptr, replaceExisting)) {
        showMessage(this, QMessageBox::Warning, tr("Could not save launcher"),
                    tr("Could not save %1.\n%2").arg(path, error));
        return;
    }
    if (trust)
        gioOutput({QStringLiteral("set"), QStringLiteral("-t"), QStringLiteral("string"), uri,
                   trustAttribute, QString::fromLatin1(launcherChecksum(contents))});

    savedFile = path;
    close();
}
