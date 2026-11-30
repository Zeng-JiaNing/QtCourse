#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include "patienteditpage.h"    // 为了 PatientRecord 结构体

namespace Ui {
class MainWindow;
}

class LoginPage;
class WelcomePage;
class PatientPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void handleLogin(const QString &username, const QString &password);
    void handleRegister();
    void handlePatientSave(const PatientRecord &record);
    void onBackClicked();

    void showLogin();
    void showWelcome();
    void showPatients();
    void showPatientAdd();
    void showPatientEdit();

private:
    // 统一切页：换页面 + 改顶栏标题；“返回”按钮只在需要时显示
    void setPage(QWidget *page, const QString &title, bool showBack);

    Ui::MainWindow *ui;

    LoginPage       *loginPage;
    WelcomePage     *welcomePage;
    PatientPage     *patientPage;
    PatientEditPage *patientEditPage;

    QString m_userFullName;     // 当前登录人的姓名，用于欢迎页显示
};

#endif // MAINWINDOW_H
