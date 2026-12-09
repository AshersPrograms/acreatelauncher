#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QDebug>
#include <QMessageBox>
#include <QFile>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_checkBox_toggle_clicked(bool checked);

    void on_checkBox_One_Instance_clicked(bool checked);

    void on_checkBox_Turn_Off_clicked(bool checked);

    void on_checkBox_OnTop_clicked(bool checked);

    void on_checkBox_BelowOthers_clicked(bool checked);

    void on_checkBox_Minimized_clicked(bool checked);

    void on_checkBox_fullscreen_clicked(bool checked);

    void on_checkBox_sticky_clicked(bool checked);

    void on_pushButton_Create_clicked();

    void on_checkBox_yad_interface_clicked(bool checked);

private:
    Ui::MainWindow *ui;

    QString Program_Atoggle="atoggle";

};
#endif // MAINWINDOW_H
