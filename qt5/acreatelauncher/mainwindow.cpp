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
    }
}

void MainWindow::on_checkBox_BelowOthers_clicked(bool checked)
{
    if(checked){
        ui->checkBox_OnTop->setChecked(false);
        ui->checkBox_Turn_Off->setChecked(false);
    }
}

void MainWindow::on_checkBox_Minimized_clicked(bool checked)
{
    if(checked){
        ui->checkBox_fullscreen->setChecked(false);
        ui->checkBox_Turn_Off->setChecked(false);
    }
}

void MainWindow::on_checkBox_fullscreen_clicked(bool checked)
{
    if(checked){
        ui->checkBox_Minimized->setChecked(false);
        ui->checkBox_Turn_Off->setChecked(false);
    }
}

void MainWindow::on_checkBox_sticky_clicked(bool checked)
{
    if(checked){
        ui->checkBox_Turn_Off->setChecked(false);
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
    // QString Program_Atoggle="/usr/bin/atoggle" # Global variable
    QString ProperName = ui->lineEdit_ProperName->text();
    QString Command = ui->lineEdit_Command->text();
    QString Comment = ui->lineEdit_Comment->text();
    QString WorkingDirectory = ui->lineEdit_Working_Directory->text();
    QString IconsLocation = ui->lineEdit_Icons_Location->text();
    QString Yad_title;
    QString title;
    QString NameOfFile;
    bool UseStartNotification=0;
    bool RunInTerminal=0;
    bool UseToggle=false;
    bool UseWindowPlacements=false;
    QString output;
    QString DesktopIconOutput;
    QString filepath;
    QString DesktopLocation;

    QString AtoggleOutput = Program_Atoggle + " ";

    // if(ui->radioButton_map2monitor_1->isChecked()) Map2Monitor = 0;
    if(ui->checkBox_Use_Startup_Notification->isChecked()) UseStartNotification=1;
    if(ui->checkBox_Run_In_Terminal->isChecked()) RunInTerminal=1;

    // now create a file and
    // the atoggle stuff you need.
    if(ui->checkBox_OnTop->isChecked()){
        AtoggleOutput += "-O ";
        UseWindowPlacements=true;
    }
    if(ui->checkBox_BelowOthers->isChecked()){
        AtoggleOutput += "-B ";
        UseWindowPlacements=true;
    }
    if(ui->checkBox_Minimized->isChecked()){
        AtoggleOutput += "-H ";
        UseWindowPlacements=true;
    }
    if(ui->checkBox_fullscreen->isChecked()){
        AtoggleOutput += "-F ";
        UseWindowPlacements=true;
    }
    if(ui->checkBox_sticky->isChecked()){
        AtoggleOutput += "-Y ";
        UseWindowPlacements=true;
    }
    if(ui->checkBox_toggle->isChecked()){ // this is normal and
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
    if (UseToggle || UseWindowPlacements){
        if(!UseToggle && UseWindowPlacements){
            AtoggleOutput+="-N ";
        }
        AtoggleOutput+="-p \"" + Command + "\" ";
        // OK now the yad section
        Yad_title = ui->lineEdit_yad_Title_Name->text();
        if (!Yad_title.isEmpty() && ui->checkBox_yad_interface->isChecked()) {
            AtoggleOutput += "-s \"" + Yad_title + "\"";
        }
    }else{
        AtoggleOutput = Command;
    }
    output="ProperName: " + ProperName + "\n";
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


    NameOfFile = ProperName + ".desktop";
    output+="Name of File: " + NameOfFile + "\n";

    qDebug() << "ProperName: " << ProperName;
    qDebug() << "Command: " << Command;
    qDebug() << "Comment: " << Comment;
    qDebug() << "WorkingDirectory: " << WorkingDirectory;
    qDebug() << "IconsLocation: " << IconsLocation;
    qDebug() << "UseStartNotification: " << UseStartNotification;
    qDebug() << "RunInTerminal: " << RunInTerminal;
    qDebug() << "AtoggleOutput is: " << AtoggleOutput;


    DesktopIconOutput+="[Desktop Entry]\nVersion=1.0\nType=Application\n";
    DesktopIconOutput+="Name=" + ProperName + "\n";
    DesktopIconOutput+="Comment=" + Comment + "\n";
    DesktopIconOutput+="Exec=" + AtoggleOutput + "\n";
    DesktopIconOutput+="Icon=" + IconsLocation + "\n";
    DesktopIconOutput+="Path=" + WorkingDirectory + "\n";
    if(RunInTerminal){
        DesktopIconOutput+="Terminal=true\n";
    }else{
        DesktopIconOutput+="Terminal=false\n";
    }

    if(UseStartNotification){
        DesktopIconOutput+="StartupNotify=true\n";
    }else{
        DesktopIconOutput+="StartupNotify=false\n";
    }
    title="Basic output";
    output+=DesktopIconOutput;
    output+="When you click OK the Desktop Icon will be created";
    QMessageBox::information(this, title, output);

    DesktopLocation="/home/asher/Desktop";
    filepath = DesktopLocation + "/" + NameOfFile;
    QFile file(filepath);
    if(!file.open(QFile::WriteOnly | QFile::Text)){
        QMessageBox::warning(this, "File did NOT Open", "The File: "+filepath+" did NOT open.");
        return;
    }
    QTextStream out(&file);
    //QString text = DesktopIconOutput->toPlainText(DesktopIconOutput);
    out << DesktopIconOutput;
    file.flush();
    file.close();
}
//    DesktopIconOutput = DesktopIconOutput + " &";
//    system(DesktopIconOutput.toLocal8Bit());

//system(AtoggleOutput.toLocal8Bit());

//void MainWindow::on_actionOpen_triggered()
//{
//    QString filename = QFileDialog::getOpenFileName(this, "Open the File");
//    QFile file(filename);
//    filepath = filename;
//    if(!file.open(QFile::ReadOnly | QFile::Text)){
//        QMessageBox::warning(this, "File NOT Open", "The File: "+filename+" did NOT open.");
//        return;
//    }
//    QTextStream in(&file);
//    QString text = in.readAll();
//    ui->textEdit->setText(text);
//    file.close();
//}

//void MainWindow::on_actionSave_triggered()
//{

//    QFile file(filepath);
//    if(!file.open(QFile::WriteOnly | QFile::Text)){
//        QMessageBox::warning(this, "File did NOT Open", "The File: "+filepath+" did NOT open.");
//        return;
//    }
//    QTextStream out(&file);
//    QString text = ui->textEdit->toPlainText();
//    out << text;
//    file.flush();
//    file.close();
//}


