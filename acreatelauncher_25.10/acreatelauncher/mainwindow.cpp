#include "mainwindow.h"
#include "./ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
}

MainWindow::~MainWindow()
{
    delete ui;
}


void MainWindow::on_checkBox_toggle_clicked(bool checked)
{
    if(checked){
        ui->checkBox_One_Instance->setChecked(false);
        ui->checkBox_Turn_Off->setChecked(false);
    }
}

void MainWindow::on_checkBox_One_Instance_clicked(bool checked)
{
    if(checked){
        ui->checkBox_toggle->setChecked(false);
        ui->checkBox_Turn_Off->setChecked(false);
    }
}

void MainWindow::on_checkBox_Turn_Off_clicked(bool checked)
{
    if(checked){
        ui->checkBox_toggle->setChecked(false);
        ui->checkBox_One_Instance->setChecked(false);
        ui->checkBox_OnTop->setChecked(false);
        ui->checkBox_BelowOthers->setChecked(false);
        ui->checkBox_Minimized->setChecked(false);
        ui->checkBox_fullscreen->setChecked(false);
        ui->checkBox_sticky->setChecked(false);
    }
}

void MainWindow::on_checkBox_OnTop_clicked(bool checked)
{
    if(checked){
        ui->checkBox_BelowOthers->setChecked(false);
        ui->checkBox_Turn_Off->setChecked(false);
        if (!ui->checkBox_toggle->isChecked() && !ui->checkBox_One_Instance->isChecked()){
            ui->checkBox_toggle->setChecked(true);
        }
    }
}

void MainWindow::on_checkBox_BelowOthers_clicked(bool checked)
{
    if(checked){
        ui->checkBox_OnTop->setChecked(false);
        ui->checkBox_Turn_Off->setChecked(false);
        if (!ui->checkBox_toggle->isChecked() && !ui->checkBox_One_Instance->isChecked()){
            ui->checkBox_toggle->setChecked(true);
        }    }
}

void MainWindow::on_checkBox_Minimized_clicked(bool checked)
{
    if(checked){
        ui->checkBox_fullscreen->setChecked(false);
        ui->checkBox_Turn_Off->setChecked(false);
        if (!ui->checkBox_toggle->isChecked() && !ui->checkBox_One_Instance->isChecked()){
            ui->checkBox_toggle->setChecked(true);
        }
    }
}

void MainWindow::on_checkBox_fullscreen_clicked(bool checked)
{
    if(checked){
        ui->checkBox_Minimized->setChecked(false);
        ui->checkBox_Turn_Off->setChecked(false);
        if (!ui->checkBox_toggle->isChecked() && !ui->checkBox_One_Instance->isChecked()){
            ui->checkBox_toggle->setChecked(true);
        }
    }
}

void MainWindow::on_checkBox_sticky_clicked(bool checked)
{
    if(checked){
        ui->checkBox_Turn_Off->setChecked(false);
        if (!ui->checkBox_toggle->isChecked() && !ui->checkBox_One_Instance->isChecked()){
            ui->checkBox_toggle->setChecked(true);
        }
    }
}

void MainWindow::on_pushButton_Create_clicked()
{
    QString ProperName = ui->lineEdit_ProperName->text();
    QString Command = ui->lineEdit_Command->text();
    QString Comment = ui->lineEdit_Comment->text();
    QString WorkingDirectory = ui->lineEdit_Working_Directory->text();
    QString IconsLocation = ui->lineEdit_Icons_Location->text();
    bool UseStartNotification=0;
    bool RunInTerminal=0;
    bool UseToggle=0;

    // QString Program_Atoggle="/usr/bin/atoggle" # Global variable
    QString AtoggleOutput = Program_Atoggle + " ";
    // if(ui->radioButton_map2monitor_1->isChecked()) Map2Monitor = 0;
    if(ui->checkBox_Use_Startup_Notification->isChecked()) UseStartNotification=1;
    if(ui->checkBox_Run_In_Terminal->isChecked()) RunInTerminal=1;




    // now create a file and
    // the atoggle stuff you need.
    if(ui->checkBox_OnTop->isChecked()){
        AtoggleOutput += "-O ";
    }
    if(ui->checkBox_BelowOthers->isChecked()){
        AtoggleOutput += "-B ";
    }
    if(ui->checkBox_Minimized->isChecked()){
        AtoggleOutput += "-H ";
    }
    if(ui->checkBox_fullscreen->isChecked()){
        AtoggleOutput += "-F ";
    }
    if(ui->checkBox_sticky->isChecked()){
        AtoggleOutput += "-Y ";
    }
    if(ui->checkBox_toggle->isChecked()){ // this is normal and
        AtoggleOutput += "";
        UseToggle = 1;
    }
    if(ui->checkBox_One_Instance->isChecked()){
        AtoggleOutput += "-n ";
        UseToggle = 1;
    }
    if(ui->checkBox_Turn_Off->isChecked()){
        AtoggleOutput += "-k ";
        UseToggle = 1;
    }
    qDebug() << "ProperName: " << ProperName;
    qDebug() << "Command: " << Command;
    qDebug() << "Comment: " << Comment;
    qDebug() << "WorkingDirectory: " << WorkingDirectory;
    qDebug() << "IconsLocation: " << IconsLocation;
    qDebug() << "UseStartNotification: " << UseStartNotification;
    qDebug() << "RunInTerminal: " << RunInTerminal;
    qDebug() << "AtoggleOutput is: " << AtoggleOutput;
    AtoggleOutput = AtoggleOutput + " &";
    //system(AtoggleOutput.toLocal8Bit());

}


