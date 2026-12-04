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

    // 真正的启动逻辑，按钮和命令行参数（调试用）都走这里
    bool startServer(quint16 port);

private slots:
    // 启动/停止按钮：同一个按钮在两种状态间切换
    void onStartStopClicked();
    // 有新客户端连进来
    void onNewConnection();

private:
    void stopServer();

    void addLog(const QString &text);   // 服务器日志（带时间戳）
    void updateOnlineCount();           // 刷新在线人数

    // 协议帧 = 4字节大端长度 + 正文。packFrame 给正文加长度头
    static QByteArray packFrame(const QByteArray &body);
    // 把正文广播给所有客户端
    void broadcast(const QByteArray &body);
    // 从一条连接里按帧取数据，凑不齐整帧就先留在缓冲里
    void readFrame(ClientSession *session);
    // 解析一个 JSON 帧（join / message），并做出响应
    void processMessage(ClientSession *session, const QByteArray &body);
    // 组装并发送当前在线用户列表（进/出都要同步给所有人）
    void broadcastUserlist();

    Ui::ChatServerWindow *ui;
    QTcpServer *m_server = nullptr;
    QList<ClientSession *> m_sessions;
};

#endif // CHATSERVERWINDOW_H
