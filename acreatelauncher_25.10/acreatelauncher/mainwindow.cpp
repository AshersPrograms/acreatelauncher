#include "mainwindow.h"
#include "./ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->groupBox_yad_test->setVisible(false);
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

void MainWindow::on_checkBox_yad_interface_clicked(bool checked)
{
    // groupBox_yad_test
    if(checked){
        ui->groupBox_yad_test->setVisible(true);
    }else{
        ui->groupBox_yad_test->setVisible(false);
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
    bool UseToggle=false;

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
        UseToggle = true;
    }
    if(ui->checkBox_One_Instance->isChecked()){
        AtoggleOutput += "-n ";
        UseToggle = true;
    }
    if(ui->checkBox_Turn_Off->isChecked()){
        AtoggleOutput += "-k ";
        UseToggle = true;
    }
//    QString Yad_Output;
    AtoggleOutput+="-p \"" + Command + "\"";

    // OK now the yad section
    QString Yad_title;
    Yad_title = ui->lineEdit_yad_Title_Name->text();
    if(Yad_title != NULL && ui->checkBox_yad_interface->isChecked()){
        if(UseToggle){
//            Yad_Output = "-S ";
            AtoggleOutput += "-S \"" + Yad_title + "\"";
        }else{
            AtoggleOutput += "-s \"" + Yad_title + "\"";
        }
    }

    //    AtoggleOutput = AtoggleOutput + " &";

    qDebug() << "ProperName: " << ProperName;
    qDebug() << "Command: " << Command;
    qDebug() << "Comment: " << Comment;
    qDebug() << "WorkingDirectory: " << WorkingDirectory;
    qDebug() << "IconsLocation: " << IconsLocation;
    qDebug() << "UseStartNotification: " << UseStartNotification;
    qDebug() << "RunInTerminal: " << RunInTerminal;
    qDebug() << "AtoggleOutput is: " << AtoggleOutput;

    //system(AtoggleOutput.toLocal8Bit());
    QString title="Basic output\n";
    QString output="ProperName: " + ProperName + "\n";
    output+="Command: " + Command + "\n";
    output+="Comment: " + Comment + "\n";
    output+="WorkingDirectory: " + WorkingDirectory + "\n";
    output+="IconsLocation: " + IconsLocation + "\n";
    if(UseStartNotification){
        output+="UseStartNotification: TRUE\n";
    }else{
        output+="UseStartNotification: FALSE\n";
    }
    if(RunInTerminal){
        output+="RunInTerminal: TRUE\n";
    }else{
        output+="RunInTerminal: FALSE\n";
    }
    output+="AtoggleOutput: " + AtoggleOutput + "\n";
    output+="\n";
    output+="\n";
    output+="NOW SHOWING A DESKTOP ENTRY:\n";
    output+="\n";



    QString output1;
    output1+="[Desktop Entry]\nVersion=1.0\nType=Application\n";
    output1+="Name=" + ProperName + "\n";
    output1+="Comment=" + Comment + "\n";


    output1+="Exec=" + AtoggleOutput + "\n";


    output1+="Icon=" + IconsLocation + "\n";
    output1+="Path=" + WorkingDirectory + "\n";
    if(RunInTerminal){
        output1+="Terminal=true\n";
    }else{
        output1+="Terminal=false\n";
    }

    if(UseStartNotification){
        output1+="StartupNotify=true\n";
    }else{
        output1+="StartupNotify=false\n";
    }


    output+=output1;
    QMessageBox::information(this, title, output);

//    output1 = output1 + " &";
//    system(output1.toLocal8Bit());





}




