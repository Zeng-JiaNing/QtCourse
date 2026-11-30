#ifndef DATABASE_H
#define DATABASE_H

#include <QString>

// 数据库访问统一入口（单例）：连接参数集中在这里，
// 程序启动时打开一次，整个运行期间共用同一个 Qt 默认连接
class DatabaseManager
{
public:
    static DatabaseManager &instance();

    // 打开数据库；失败时把原因写进 errorMessage，由调用方负责提示用户
    bool openDatabase(QString *errorMessage = nullptr);
    void closeDatabase();

    QString lastError() const { return m_lastError; }

private:
    DatabaseManager();
    ~DatabaseManager();
    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    bool m_open;
    QString m_lastError;
};

#endif // DATABASE_H
