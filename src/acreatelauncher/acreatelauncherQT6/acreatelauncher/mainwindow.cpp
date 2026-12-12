#include "mainwindow.h"

#include "desktopentry.h"
#include "ui_mainwindow.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QVBoxLayout>

#include <algorithm>

namespace {

void showMessage(QWidget *parent, QMessageBox::Icon icon, const QString &title, const QString &text)
{
    QMessageBox message(icon, title, text, QMessageBox::Ok, parent);
    message.setTextFormat(Qt::PlainText);
    message.exec();
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(std::make_unique<Ui::MainWindow>())
{
    ui->setupUi(this);

    connect(ui->pushButton_Find_Command, &QPushButton::clicked, this, &MainWindow::findCommand);
    connect(ui->pushButton_Find_Working_Directory, &QPushButton::clicked,
            this, &MainWindow::findWorkingDirectory);
    connect(ui->pushButton_Find_Icons_Location, &QPushButton::clicked, this, &MainWindow::findIcon);
    connect(ui->pushButton_yad_Test, &QPushButton::clicked, this, &MainWindow::findWindowTitle);
    connect(ui->pushButton_Help, &QPushButton::clicked, this, &MainWindow::showHelp);
    connect(ui->pushButton_About, &QPushButton::clicked, this, [this] {
        QMessageBox::about(this, tr("About A Create Launcher"),
                           tr("A Create Launcher for Qt 6\n\nAshers Programs"));
    });
    connect(ui->pushButton_Quit, &QPushButton::clicked, this, &QWidget::close);
    connect(ui->pushButton_Create, &QPushButton::clicked, this, &MainWindow::createLauncher);

    const QList<QCheckBox *> modes{ui->checkBox_toggle, ui->checkBox_One_Instance, ui->checkBox_Turn_Off};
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
}

MainWindow::~MainWindow() = default;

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
    const QString path = QFileDialog::getOpenFileName(this, tr("Choose an icon"),
                                                      ui->lineEdit_Icons_Location->text(),
                                                      tr("Images (*.png *.svg *.svgz *.xpm);;All files (*)"));
    if (!path.isEmpty())
        ui->lineEdit_Icons_Location->setText(path);
}

void MainWindow::findWindowTitle()
{
    auto *process = new QProcess(this);
    auto *button = ui->pushButton_yad_Test;
    button->setEnabled(false);
    connect(process, &QProcess::errorOccurred, this, [this, button, process](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        button->setEnabled(true);
        process->deleteLater();
        showMessage(this, QMessageBox::Warning, tr("Window titles"),
                    tr("Could not start atoggle2. Install it on your PATH or enter the title directly."));
    });
    connect(process, &QProcess::finished, this, [this, button, process](int code, QProcess::ExitStatus status) {
        button->setEnabled(true);
        QStringList titles = QString::fromUtf8(process->readAllStandardOutput()).split(u'\n', Qt::SkipEmptyParts);
        const QString error = QString::fromUtf8(process->readAllStandardError()).trimmed();
        process->deleteLater();

        if (code != 0 || status != QProcess::NormalExit) {
            showMessage(this, QMessageBox::Warning, tr("Window titles"),
                        error.isEmpty() ? tr("Could not list X11 windows.") : error);
            return;
        }
        titles.removeDuplicates();
        if (titles.isEmpty()) {
            showMessage(this, QMessageBox::Information, tr("Window titles"), tr("No X11 window titles were found."));
            return;
        }

        const int current = std::max(0, int(titles.indexOf(ui->lineEdit_yad_Title_Name->text())));
        const QString title = QInputDialog::getItem(this, tr("Window titles"), tr("Open X11 windows"),
                                                    titles, current, false);
        if (!title.isEmpty())
            ui->lineEdit_yad_Title_Name->setText(title);
    });
    process->start(QStringLiteral("atoggle2"), {QStringLiteral("-D")});
}

void MainWindow::showHelp()
{
    showMessage(this, QMessageBox::Information, tr("A Create Launcher Help"),
                tr("Enter a name and a command with any arguments, for example kate \"My Notes.txt\". "
                   "Use Find to choose an executable, a working directory, or an icon. You can also enter "
                   "an icon theme name such as utilities-terminal. Use sh -c with a quoted script if "
                   "your command needs a pipe or redirection.\n\n"
                   "Toggle starts or stops the application. One Instance Only starts it or raises its "
                   "existing window. Turn Off stops it if it is running. These actions and the Start "
                   "options use atoggle2. A window title can identify the target when it has several "
                   "windows. Window placement requires X11. For an interactive terminal application, "
                   "use Run in Terminal on its own, since atoggle2 launches the application separately.\n\n"
                   "Create previews the .desktop file. Choose Save to place it on your Desktop."));
}

void MainWindow::createLauncher()
{
    const auto invalidInput = [this](QLineEdit *field, const QString &message) {
        showMessage(this, QMessageBox::Warning, tr("Check launcher details"), message);
        field->setFocus();
    };

    DesktopEntry entry;
    entry.name = ui->lineEdit_ProperName->text().trimmed();
    if (entry.name.isEmpty() || entry.name.startsWith(u'.') || entry.name.contains(u'/') ||
        std::any_of(entry.name.cbegin(), entry.name.cend(), [](QChar character) {
            return character.category() == QChar::Other_Control;
        })) {
        invalidInput(ui->lineEdit_ProperName,
                     tr("Enter a name without slashes or control characters. Begin it with a character other than a dot."));
        return;
    }
    if (!parseCommand(ui->lineEdit_Command->text(), entry.command)) {
        invalidInput(ui->lineEdit_Command, tr("Enter an executable and finish any quoted or escaped arguments."));
        return;
    }

    entry.comment = ui->lineEdit_Comment->text();
    entry.workingDirectory = ui->lineEdit_Working_Directory->text();
    if (!entry.workingDirectory.isEmpty() && !QDir::isAbsolutePath(entry.workingDirectory)) {
        invalidInput(ui->lineEdit_Working_Directory, tr("Use an absolute path for the working directory."));
        return;
    }
    entry.icon = ui->lineEdit_Icons_Location->text();
    entry.terminal = ui->checkBox_Run_In_Terminal->isChecked();
    entry.startupNotify = ui->checkBox_Use_Startup_Notification->isChecked();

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
    const QString windowTitle = ui->lineEdit_yad_Title_Name->text().trimmed();
    if (!windowTitle.isEmpty())
        entry.toggleOptions << QStringLiteral("-s") << windowTitle;

    const bool toggle = ui->checkBox_toggle->isChecked();
    if (ui->checkBox_One_Instance->isChecked())
        entry.toggleOptions.prepend(QStringLiteral("-n"));
    else if (ui->checkBox_Turn_Off->isChecked())
        entry.toggleOptions.prepend(QStringLiteral("-k"));
    else if (!toggle && !entry.toggleOptions.isEmpty())
        entry.toggleOptions.prepend(QStringLiteral("-N"));
    entry.useAtoggle = toggle || !entry.toggleOptions.isEmpty();

    if (!entry.useAtoggle && entry.command.first().contains(u'=')) {
        invalidInput(ui->lineEdit_Command, tr("The executable name or path must not contain an equals sign."));
        return;
    }

    const QString desktopPath = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    if (desktopPath.isEmpty()) {
        showMessage(this, QMessageBox::Warning, tr("Could not save launcher"), tr("Could not find your Desktop folder."));
        return;
    }
    const QString path = QDir(desktopPath).filePath(entry.name + QStringLiteral(".desktop"));
    const QByteArray contents = entry.serialize();

    QDialog preview(this);
    preview.setWindowTitle(tr("Preview launcher"));
    preview.resize(620, 300);
    QVBoxLayout layout(&preview);
    QLabel destination(tr("Save to %1").arg(QDir::toNativeSeparators(path)));
    destination.setTextFormat(Qt::PlainText);
    destination.setTextInteractionFlags(Qt::TextSelectableByMouse);
    destination.setWordWrap(true);
    QPlainTextEdit text(QString::fromUtf8(contents));
    text.setReadOnly(true);
    text.setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    QDialogButtonBox buttons(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    connect(&buttons, &QDialogButtonBox::accepted, &preview, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &preview, &QDialog::reject);
    layout.addWidget(&destination);
    layout.addWidget(&text);
    layout.addWidget(&buttons);
    if (preview.exec() != QDialog::Accepted)
        return;

    const QFileInfo existing(path);
    if (existing.isSymLink() || (existing.exists() && !existing.isFile())) {
        showMessage(this, QMessageBox::Warning, tr("Could not save launcher"),
                    tr("The destination is already used by a folder, link, or special file. Choose another name."));
        return;
    }
    if (existing.exists()) {
        QMessageBox confirm(QMessageBox::Question, tr("Replace launcher"),
                            tr("Replace the existing launcher at %1?").arg(path),
                            QMessageBox::Yes | QMessageBox::No, this);
        confirm.setTextFormat(Qt::PlainText);
        confirm.setDefaultButton(QMessageBox::No);
        if (confirm.exec() != QMessageBox::Yes)
            return;
    }
    if (!QDir().mkpath(desktopPath)) {
        showMessage(this, QMessageBox::Warning, tr("Could not save launcher"),
                    tr("Could not create the Desktop folder at %1.").arg(desktopPath));
        return;
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(contents) != contents.size() ||
        !file.setPermissions(file.permissions() | QFileDevice::ExeOwner) || !file.commit()) {
        showMessage(this, QMessageBox::Warning, tr("Could not save launcher"),
                    tr("Could not save %1.\n%2").arg(path, file.errorString()));
        return;
    }
    showMessage(this, QMessageBox::Information, tr("Launcher created"), tr("Saved %1").arg(path));
}
