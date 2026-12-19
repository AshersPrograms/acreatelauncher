#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "launcherfile.h"
#include "launcherinvocation.h"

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
    void configureToggleOptions(DesktopEntry &entry) const;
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
    QString savedFile;
};

#endif
