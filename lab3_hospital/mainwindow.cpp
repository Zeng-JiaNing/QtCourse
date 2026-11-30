#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "loginpage.h"
#include "welcomepage.h"
#include "patientpage.h"
#include "patienteditpage.h"
#include "registerdialog.h"

#include <QDate>
#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

// 按出生日期算周岁：今年生日还没到就减一岁
static int calculateAge(const QDate &dob)
{
    if (!dob.isValid())
        return 0;

    const QDate today = QDate::currentDate();
    int age = today.year() - dob.year();
    if (today.month() < dob.month()
            || (today.month() == dob.month() && today.day() < dob.day()))
        --age;
    return qMax(0, age);
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , loginPage(new LoginPage(this))
    , welcomePage(new WelcomePage(this))
    , patientPage(new PatientPage(this))
    , patientEditPage(new PatientEditPage(this))
{
    ui->setupUi(this);

    // 四个页面全部放进堆叠容器，一次只显示一个
    ui->stackedWidget->addWidget(loginPage);
    ui->stackedWidget->addWidget(welcomePage);
    ui->stackedWidget->addWidget(patientPage);
    ui->stackedWidget->addWidget(patientEditPage);

    // 登录页
    connect(loginPage, &LoginPage::loginRequested, this, &MainWindow::handleLogin);
    connect(loginPage, &LoginPage::registerRequested, this, &MainWindow::handleRegister);

    // 欢迎页 → 患者管理
    connect(welcomePage, &WelcomePage::patientManagerRequested,
            this, &MainWindow::showPatients);

    // 患者管理 → 添加/修改
    connect(patientPage, &PatientPage::addRequested, this, &MainWindow::showPatientAdd);
    connect(patientPage, &PatientPage::editRequested, this, &MainWindow::showPatientEdit);

    // 编辑页保存/取消
    connect(patientEditPage, &PatientEditPage::saveRequested,
            this, &MainWindow::handlePatientSave);
    connect(patientEditPage, &PatientEditPage::cancelRequested,
            this, &MainWindow::showPatients);

    // 顶栏返回键
    connect(ui->btnBack, &QToolButton::clicked, this, &MainWindow::onBackClicked);

    showLogin();
}

MainWindow::~MainWindow()
{
    delete ui;
}

// 统一切页
void MainWindow::setPage(QWidget *page, const QString &title, bool showBack)
{
    ui->stackedWidget->setCurrentWidget(page);
    ui->titleLabel->setText(title);
    ui->btnBack->setVisible(showBack);
}

// 登录校验：直接用参数化查询，用户名和密码一起丢给数据库比对；
// 返回一行说明对上了，一行都没有就是账号或密码错
void MainWindow::handleLogin(const QString &username, const QString &password)
{
    // 缺哪项提示哪项，提示完把焦点放回对应输入框，改起来不用再点鼠标
    if (username.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("登录失败"),
                             QStringLiteral("请输入用户名。"));
        loginPage->focusUserName();
        return;
    }
    if (password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("登录失败"),
                             QStringLiteral("请输入密码。"));
        loginPage->focusPassword();
        return;
    }

    QSqlQuery query;
    query.prepare(QStringLiteral(
                      "SELECT FULLNAME FROM `User` WHERE USERNAME = ? AND PASSWORD = ?"));
    query.addBindValue(username);
    query.addBindValue(password);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("登录失败"),
                              QStringLiteral("查询用户表出错：") + query.lastError().text());
        return;
    }

    if (!query.next()) {
        QMessageBox::warning(this, QStringLiteral("登录失败"),
                             QStringLiteral("用户名或密码错误，请重试。"));
        loginPage->clearPassword();
        loginPage->focusPassword();
        return;
    }

    m_userFullName = query.value(0).toString();
    showWelcome();
}

void MainWindow::handleRegister()
{
    RegisterDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        // 注册完把用户名带回登录页，省得再敲一遍
        loginPage->setUserNameField(dlg.registeredUsername());
    }
}

// 添加/修改统一在这里落库：
// 先查身份证号是否被别的记录占用，再按有没有 ID 决定 INSERT 还是 UPDATE
void MainWindow::handlePatientSave(const PatientRecord &record)
{
    QSqlQuery duplicate;
    duplicate.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM Patient WHERE ID_CARD = ? AND ID <> ?"));
    duplicate.addBindValue(record.idCard);
    duplicate.addBindValue(record.id);
    if (!duplicate.exec() || !duplicate.next()) {
        QMessageBox::critical(this, QStringLiteral("保存失败"),
                              QStringLiteral("检查身份证号时出错：") +
                              duplicate.lastError().text());
        return;
    }
    if (duplicate.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("保存失败"),
                             QStringLiteral("身份证号 %1 已经被其他患者使用。")
                             .arg(record.idCard));
        return;
    }

    const int age = calculateAge(record.dob);
    QSqlQuery save;

    if (record.id.isEmpty()) {
        const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        save.prepare(QStringLiteral(
            "INSERT INTO Patient "
            "(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"));
        save.addBindValue(id);
    } else {
        save.prepare(QStringLiteral(
            "UPDATE Patient SET ID_CARD = ?, NAME = ?, SEX = ?, DOB = ?, "
            "HEIGHT = ?, WEIGHT = ?, MOBILEPHONE = ?, AGE = ? WHERE ID = ?"));
    }

    save.addBindValue(record.idCard);
    save.addBindValue(record.name);
    save.addBindValue(record.sex);
    save.addBindValue(record.dob);
    save.addBindValue(record.height);
    save.addBindValue(record.weight);
    save.addBindValue(record.phone);
    save.addBindValue(age);
    if (!record.id.isEmpty())
        save.addBindValue(record.id);

    if (!save.exec()) {
        QMessageBox::critical(this, QStringLiteral("保存失败"),
                              QStringLiteral("写入数据库失败：") + save.lastError().text());
        return;
    }

    QMessageBox::information(this, QStringLiteral("保存成功"),
                             QStringLiteral("患者“%1”的信息已保存。").arg(record.name));
    showPatients();
}

void MainWindow::showLogin()
{
    loginPage->clearInput();
    setPage(loginPage, QStringLiteral("登录"), false);
}

void MainWindow::showWelcome()
{
    welcomePage->setUserName(m_userFullName);
    setPage(welcomePage, QStringLiteral("欢迎"), true);
}

void MainWindow::showPatients()
{
    // 每次进患者管理都重新查一遍库，保证显示的是最新数据
    patientPage->refresh();
    setPage(patientPage, QStringLiteral("患者管理"), true);
}

void MainWindow::showPatientAdd()
{
    patientEditPage->prepareAdd();
    setPage(patientEditPage, QStringLiteral("新增患者"), true);
}

void MainWindow::showPatientEdit()
{
    if (!patientPage->hasSelection()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请先在表格中选中要修改的患者。"));
        return;
    }
    if (!patientEditPage->prepareEdit(patientPage->currentPatientId()))
        return;
    setPage(patientEditPage, QStringLiteral("编辑患者信息"), true);
}

// 返回键按“当前在哪一页”决定回哪：欢迎页是退出登录，子页面回上一层
void MainWindow::onBackClicked()
{
    QWidget *current = ui->stackedWidget->currentWidget();
    if (current == welcomePage)
        showLogin();
    else if (current == patientPage)
        showWelcome();
    else if (current == patientEditPage)
        showPatients();
}
