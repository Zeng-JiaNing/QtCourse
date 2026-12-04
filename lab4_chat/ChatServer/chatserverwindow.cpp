#include "chatserverwindow.h"
#include "ui_chatserverwindow.h"

#include <QDateTime>

ChatServerWindow::ChatServerWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::ChatServerWindow)
{
    ui->setupUi(this);

    connect(ui->btnStartStop, &QPushButton::clicked,
            this, &ChatServerWindow::onStartStopClicked);

    addLog(QStringLiteral("服务器程序就绪，等待启动。"));
    updateOnlineCount();
}

ChatServerWindow::~ChatServerWindow()
{
    delete ui;
}

void ChatServerWindow::onStartStopClicked()
{
    // 槽函数原型：真正的监听/停止逻辑在下一步实现
    addLog(QStringLiteral("点击了启动/停止（通讯功能待实现）。"));
}

void ChatServerWindow::addLog(const QString &text)
{
    const QString time = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    ui->listLog->addItem(QStringLiteral("[%1] %2").arg(time, text));
    ui->listLog->scrollToBottom();
}

void ChatServerWindow::updateOnlineCount()
{
    ui->labelOnline->setText(QStringLiteral("在线人数：0"));
}
