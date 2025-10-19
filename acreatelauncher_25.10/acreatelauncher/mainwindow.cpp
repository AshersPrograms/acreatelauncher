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
    }
}

void MainWindow::on_checkBox_OnTop_clicked(bool checked)
{
    if(checked){
        ui->checkBox_BelowOthers->setChecked(false);
    }
}

void MainWindow::on_checkBox_BelowOthers_clicked(bool checked)
{
    if(checked){
        ui->checkBox_OnTop->setChecked(false);
    }
}

void MainWindow::on_checkBox_Minimized_clicked(bool checked)
{
    if(checked){
        ui->checkBox_fullscreen->setChecked(false);
    }
}

void MainWindow::on_checkBox_fullscreen_clicked(bool checked)
{
    if(checked){
        ui->checkBox_Minimized->setChecked(false);
    }
}

void MainWindow::on_pushButton_clicked()
{
    QString ProperName = ui->lineEdit_ProperName->text();
    QString Command = ui->lineEdit_Command->text();
    QString Comment = ui->lineEdit_Comment->text();
    QString WorkingDirectory = ui->lineEdit_Working_Directory->text();
    QString IconsLocation = ui->lineEdit_Icons_Location->text();
    bool UseStartNotification=0;
    bool RunInTerminal=0;
    bool OnTop=0;
    bool BelowOthers=0;
    bool Minimized=0;
    bool Fullscreen=0;
    bool Sticky=0;
    bool Toggle=0;
    bool OneInstance=0;
    bool TurnOff=0;
    // QString Program_Atoggle="/usr/bin/atoggle" # Global variable
    bool AtoggleOutput = "";

    // if(ui->radioButton_map2monitor_1->isChecked()) Map2Monitor = 0;
    if(ui->checkBox_Use_Startup_Notification->isChecked()) UseStartNotification=1;
    if(ui->checkBox_Run_In_Terminal->isChecked()) RunInTerminal=1;



    if(ui->checkBox_OnTop->isChecked()) OnTop=1;
    if(ui->checkBox_BelowOthers->isChecked()) BelowOthers=1;
    if(ui->checkBox_Minimized->isChecked()) Minimized=1;
    if(ui->checkBox_fullscreen->isChecked()) Fullscreen=1;
    if(ui->checkBox_sticky->isChecked()) Sticky=1;
    if(ui->checkBox_toggle->isChecked()) Toggle=1;
    if(ui->checkBox_One_Instance->isChecked()) OneInstance=1;
    if(ui->checkBox_Turn_Off->isChecked()) TurnOff=1;

    // now create a file and
    // the atoggle stuff you need.
    if(ui->checkBox_OnTop->isChecked()){
        AtoggleOutput += "-O ";
    }





}
