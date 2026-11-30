#include "loginpage.h"
#include "ui_loginpage.h"

LoginPage::LoginPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::LoginPage)
{
    ui->setupUi(this);

    connect(ui->btnLogin, &QPushButton::clicked, this, &LoginPage::onLoginClicked);
    // 密码框里回车等同点登录；用户名框里回车跳到密码框
    connect(ui->editPassword, &QLineEdit::returnPressed, this, &LoginPage::onLoginClicked);
    connect(ui->editUser, &QLineEdit::returnPressed, this,
            [this] { ui->editPassword->setFocus(); });
    connect(ui->btnRegister, &QPushButton::clicked,
            this, &LoginPage::registerRequested);
}

LoginPage::~LoginPage()
{
    delete ui;
}

void LoginPage::clearInput()
{
    ui->editUser->clear();
    ui->editPassword->clear();
}

void LoginPage::clearPassword()
{
    ui->editPassword->clear();
}

void LoginPage::setUserNameField(const QString &name)
{
    ui->editUser->setText(name);
    ui->editPassword->clear();
    ui->editPassword->setFocus();
}

void LoginPage::focusUserName()
{
    ui->editUser->setFocus();
    ui->editUser->selectAll();
}

void LoginPage::focusPassword()
{
    ui->editPassword->setFocus();
    ui->editPassword->selectAll();
}

void LoginPage::onLoginClicked()
{
    emit loginRequested(ui->editUser->text().trimmed(),
                        ui->editPassword->text());
}
