#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include <memory>

namespace Ui { class MainWindow; }

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void findCommand();
    void findWorkingDirectory();
    void findIcon();
    void findWindowTitle();
    void showHelp();
    void createLauncher();

    std::unique_ptr<Ui::MainWindow> ui;
};

#endif
