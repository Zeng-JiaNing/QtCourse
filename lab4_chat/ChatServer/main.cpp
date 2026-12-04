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

    return a.exec();
}
