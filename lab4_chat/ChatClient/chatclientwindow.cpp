#include "chatclientwindow.h"
#include "ui_chatclientwindow.h"

ChatClientWindow::ChatClientWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::ChatClientWindow)
{
    ui->setupUi(this);

    connect(ui->btnConnect, &QPushButton::clicked,
            this, &ChatClientWindow::onConnectClicked);
    connect(ui->btnSend, &QPushButton::clicked,
            this, &ChatClientWindow::onSendClicked);
    // 输入框里回车等同点发送
    connect(ui->editInput, &QLineEdit::returnPressed,
            this, &ChatClientWindow::onSendClicked);

    setConnected(false);
}

ChatClientWindow::~ChatClientWindow()
{
    delete ui;
}

void ChatClientWindow::onConnectClicked()
{
    // 槽函数原型：真正的连接逻辑在下一步实现
    appendChat(QStringLiteral("[系统] 点击了连接（通讯功能待实现）"));
}

void ChatClientWindow::onSendClicked()
{
    // 发送前校验：消息不能为空
    const QString text = ui->editInput->text().trimmed();
    if (text.isEmpty())
        return;
    appendChat(QStringLiteral("我：") + text);
    ui->editInput->clear();
}

void ChatClientWindow::appendChat(const QString &line)
{
    ui->textChat->append(line);
}

void ChatClientWindow::setConnected(bool connected)
{
    // 已连接时锁定连接参数，只留输入和发送；未连接时反之
    ui->editHost->setEnabled(!connected);
    ui->spinPort->setEnabled(!connected);
    ui->editName->setEnabled(!connected);
    ui->btnSend->setEnabled(connected);
    ui->editInput->setEnabled(connected);
    ui->btnConnect->setText(connected ? QStringLiteral("断开") : QStringLiteral("连接"));
    ui->labelConn->setText(connected ? QStringLiteral("状态：已连接")
                                     : QStringLiteral("状态：未连接"));
}
