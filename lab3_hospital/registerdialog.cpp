#include "registerdialog.h"
#include "ui_registerdialog.h"

#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QUuid>

RegisterDialog::RegisterDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::RegisterDialog)
{
    ui->setupUi(this);

    connect(ui->btnOk, &QPushButton::clicked, this, &RegisterDialog::accept);
    connect(ui->btnCancel, &QPushButton::clicked, this, &RegisterDialog::reject);
}

RegisterDialog::~RegisterDialog()
{
    delete ui;
}

QString RegisterDialog::registeredUsername() const
{
    return ui->editUsername->text().trimmed();
}

void RegisterDialog::accept()
{
    const QString fullName = ui->editFullName->text().trimmed();
    const QString username = ui->editUsername->text().trimmed();
    const QString password = ui->editPassword->text();
    const QString password2 = ui->editPassword2->text();

    if (fullName.isEmpty() || username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("注册失败"),
                             QStringLiteral("姓名、用户名、密码都不能为空。"));
        return;
    }
    if (password.size() < 6) {
        QMessageBox::warning(this, QStringLiteral("注册失败"),
                             QStringLiteral("密码至少 6 位。"));
        return;
    }
    if (password != password2) {
        QMessageBox::warning(this, QStringLiteral("注册失败"),
                             QStringLiteral("两次输入的密码不一致。"));
        return;
    }

    // 用户名唯一性先查一遍，比等数据库唯一索引报错提示得更清楚
    QSqlQuery check;
    check.prepare(QStringLiteral(
                      "SELECT COUNT(*) FROM `User` WHERE USERNAME = ?"));
    check.addBindValue(username);
    if (!check.exec() || !check.next()) {
        QMessageBox::critical(this, QStringLiteral("注册失败"),
                              QStringLiteral("查询用户失败：") + check.lastError().text());
        return;
    }
    if (check.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("注册失败"),
                             QStringLiteral("用户名“%1”已被占用，请换一个。").arg(username));
        return;
    }

    // 主键用 UUID（去掉大括号正好 32 位，对应表里的 CHAR(32)）
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);

    QSqlQuery insert;
    insert.prepare(QStringLiteral(
                       "INSERT INTO `User` (ID, FULLNAME, USERNAME, PASSWORD) "
                       "VALUES (?, ?, ?, ?)"));
    insert.addBindValue(id);
    insert.addBindValue(fullName);
    insert.addBindValue(username);
    insert.addBindValue(password);
    if (!insert.exec()) {
        QMessageBox::critical(this, QStringLiteral("注册失败"),
                              QStringLiteral("写入数据库失败：") + insert.lastError().text());
        return;
    }

    QMessageBox::information(this, QStringLiteral("注册成功"),
                             QStringLiteral("账号 %1 注册成功，请使用新账号登录。").arg(username));
    QDialog::accept();
}
