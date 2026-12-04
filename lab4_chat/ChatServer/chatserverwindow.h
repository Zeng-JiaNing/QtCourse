#ifndef CHATSERVERWINDOW_H
#define CHATSERVERWINDOW_H

#include <QList>
#include <QMainWindow>

namespace Ui {
class ChatServerWindow;
}

class QTcpServer;
class QTcpSocket;

// 一个客户端连接对应一个 ClientSession：
// socket 是这条连接的收发通道，昵称在客户端完成加入后才有值
struct ClientSession
{
    QTcpSocket *socket = nullptr;
    QString name;
    QByteArray buf;        // 半包缓冲：上次没凑齐一帧的数据放在这里
};

// 服务器主窗口：负责监听端口、维护客户端连接、广播消息
class ChatServerWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit ChatServerWindow(QWidget *parent = nullptr);
    ~ChatServerWindow();

private slots:
    // 启动/停止按钮：同一个按钮在两种状态间切换
    void onStartStopClicked();
    // 有新客户端连进来
    void onNewConnection();

private:
    void addLog(const QString &text);   // 服务器日志（带时间戳）
    void updateOnlineCount();           // 刷新在线人数

    // 协议帧 = 4字节大端长度 + 正文。packFrame 给正文加长度头
    static QByteArray packFrame(const QByteArray &body);
    // 把正文广播给所有客户端（except 为空表示谁都收到）
    void broadcast(const QByteArray &body);
    // 从一条连接里按帧取数据，凑不齐整帧就先留在缓冲里
    void readFrame(ClientSession *session);

    Ui::ChatServerWindow *ui;
    QTcpServer *m_server = nullptr;
    QList<ClientSession *> m_sessions;
};

#endif // CHATSERVERWINDOW_H
