#include "mainwindow.h"
#include "database.h"
#include <QApplication>
#include <QFont>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    // 本机是 200% 显示缩放：不开这个的话 Qt5 只放大字体不放大布局，
    // 字会挤爆控件；打开后界面整体等比缩放
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication a(argc, argv);

    // 统一界面字体，中文字体用微软雅黑
    QFont font(QStringLiteral("Microsoft YaHei"), 10);
    a.setFont(font);

    // 数据库连不上就没法继续，先把原因说清楚再退出
    QString error;
    if (!DatabaseManager::instance().openDatabase(&error)) {
        QMessageBox::critical(nullptr, QStringLiteral("数据库连接失败"), error);
        return 1;
    }

    MainWindow w;
    w.show();
    return a.exec();
}
