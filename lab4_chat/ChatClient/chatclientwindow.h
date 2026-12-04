#ifndef CHATCLIENTWINDOW_H
#define CHATCLIENTWINDOW_H

#include <QMainWindow>

namespace Ui {
class ChatClientWindow;
}

class QTcpSocket;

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
    void onConnected();        // 握手成功
    void onReadyRead();        // 服务器有数据到达

private:
    void appendChat(const QString &line);  // 聊天区追加一行
    void setConnected(bool connected);     // 切换界面可用状态
    // TCP 是流式协议：从缓冲里按帧取数据，凑不齐整帧就先留着
    void readFrame();
    // 解析服务器发来的一个 JSON 帧（message / system / userlist）
    void processMessage(const QByteArray &body);
    // 发送一个 JSON 帧（自动加长度头）
    void sendJson(const QJsonObject &obj);

    Ui::ChatClientWindow *ui;
    QTcpSocket *m_socket = nullptr;
    QByteArray m_buf;      // 半包缓冲
    bool m_userClosing = false;   // 自己点的断开，不算“连接断了”
    bool m_serverClosed = false;  // 收到了 serverstop，断开不用再提示
};

#endif // CHATCLIENTWINDOW_H
