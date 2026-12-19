#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "launcherfile.h"
#include "launcherinvocation.h"
#include "desktopentry.h"

#include <QMainWindow>

#include <memory>

namespace Ui { class MainWindow; }

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    MainWindow(const LauncherInvocation &invocation, const LauncherFile &document, QWidget *parent = nullptr);
    ~MainWindow() override;

    QString savedPath() const;

private:
    QString destinationPath(const QString &name) const;
    bool configureToggleOptions(DesktopEntry &entry) const;
    void loadToggleOptions();
    void setupApplicationCompletion();
    void findCommand();
    void findWorkingDirectory();
    void findIcon();
    void showHelp();
    void createLauncher();

    std::unique_ptr<Ui::MainWindow> ui;
    LauncherInvocation invocation;
    LauncherFile document;
    LauncherType type;
    bool commandUsesDesktopSyntax;
    std::optional<ToggleCommand> loadedToggle;
    QString loadedToggleCommandText;
    QStringList loadedToggleOptions;
    QStringList loadedAdditionalOptions;
    QString savedFile;
};

#endif
