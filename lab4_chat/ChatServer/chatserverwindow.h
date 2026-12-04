#ifndef CHATSERVERWINDOW_H
#define CHATSERVERWINDOW_H

#include <QMainWindow>

namespace Ui {
class ChatServerWindow;
}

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

private:
    void addLog(const QString &text);   // 服务器日志（带时间戳）
    void updateOnlineCount();           // 刷新在线人数

    Ui::ChatServerWindow *ui;
};

#endif // CHATSERVERWINDOW_H
