#ifndef CHATCLIENTWINDOW_H
#define CHATCLIENTWINDOW_H

#include <QMainWindow>

namespace Ui {
class ChatClientWindow;
}

// 客户端主窗口：连接服务器、收发消息、显示在线用户
class ChatClientWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit ChatClientWindow(QWidget *parent = nullptr);
    ~ChatClientWindow();

private slots:
    void onConnectClicked();   // 连接/断开按钮
    void onSendClicked();      // 发送按钮（回车也触发）

private:
    void appendChat(const QString &line);  // 聊天区追加一行
    void setConnected(bool connected);     // 切换界面可用状态

    Ui::ChatClientWindow *ui;
};

#endif // CHATCLIENTWINDOW_H
