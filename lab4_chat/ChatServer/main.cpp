#include "chatserverwindow.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);

    QApplication a(argc, argv);
    a.setFont(QFont(QStringLiteral("Microsoft YaHei"), 10));

    ChatServerWindow w;
    w.show();

    // 调试用：命令行带端口号就直接启动监听，如 ChatServer 8888
    if (argc >= 2) {
        bool ok = false;
        const quint16 port = QString::fromLocal8Bit(argv[1]).toUShort(&ok);
        if (ok)
            w.startServer(port);
    }

    return a.exec();
}
