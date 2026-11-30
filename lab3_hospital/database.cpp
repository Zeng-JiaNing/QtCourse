#include "database.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QStringList>

// 连接参数：本机 MySQL 8.0
static const char *DB_HOST = "127.0.0.1";
static const int   DB_PORT = 3306;
static const char *DB_NAME = "hospital";
static const char *DB_USER = "root";
static const char *DB_PASS = "zjn0225.";

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager manager;
    return manager;
}

DatabaseManager::DatabaseManager()
    : m_open(false)
{
}

DatabaseManager::~DatabaseManager()
{
    closeDatabase();
}

bool DatabaseManager::openDatabase(QString *errorMessage)
{
    m_lastError.clear();

    // 驱动都没装的话，后面 open() 只会返回一个含糊的 "Driver not loaded"
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QMYSQL"))) {
        m_lastError = QStringLiteral(
            "当前 Qt 环境没有安装 MySQL 驱动（QMYSQL）。\n\n"
            "请确认 qsqlmysql.dll 已放入 Qt 的 plugins/sqldrivers 目录，"
            "并且 libmysql.dll 在 Qt 的 bin 目录下。");
        if (errorMessage)
            *errorMessage = m_lastError;
        return false;
    }

    // 默认连接已经存在就复用，避免重复 addDatabase 报警告
    const QString connName = QLatin1String(QSqlDatabase::defaultConnection);
    QSqlDatabase db = QSqlDatabase::contains(connName)
            ? QSqlDatabase::database(connName)
            : QSqlDatabase::addDatabase(QStringLiteral("QMYSQL"));

    db.setHostName(QLatin1String(DB_HOST));
    db.setPort(DB_PORT);
    db.setDatabaseName(QLatin1String(DB_NAME));
    db.setUserName(QLatin1String(DB_USER));
    db.setPassword(QLatin1String(DB_PASS));
    db.setConnectOptions(QStringLiteral("MYSQL_SET_CHARSET_NAME=utf8mb4"));

    if (!db.open()) {
        m_lastError = QStringLiteral(
            "无法连接数据库 %1。\n\n错误信息：%2\n\n"
            "请检查：\n"
            "1. MySQL 服务是否已启动；\n"
            "2. 账号密码是否正确（database.cpp 顶部）；\n"
            "3. 数据库 hospital 是否已创建（执行 sql/schema.sql）。")
            .arg(QLatin1String(DB_NAME), db.lastError().text());
        if (errorMessage)
            *errorMessage = m_lastError;
        return false;
    }

    // 连上只说明账号密码对，还要确认表确实建过
    const QStringList tables = db.tables();
    if (!tables.contains(QStringLiteral("patient"), Qt::CaseInsensitive)) {
        m_lastError = QStringLiteral(
            "数据库 %1 已连接，但数据表不存在。\n\n"
            "请先在 MySQL 中执行工程目录下的 sql/schema.sql 建表。")
            .arg(QLatin1String(DB_NAME));
        if (errorMessage)
            *errorMessage = m_lastError;
        return false;
    }

    m_open = true;
    return true;
}

void DatabaseManager::closeDatabase()
{
    if (QSqlDatabase::contains(QLatin1String(QSqlDatabase::defaultConnection))) {
        {
            QSqlDatabase db = QSqlDatabase::database(
                        QLatin1String(QSqlDatabase::defaultConnection), false);
            if (db.isOpen())
                db.close();
        }
        QSqlDatabase::removeDatabase(QLatin1String(QSqlDatabase::defaultConnection));
    }
    m_open = false;
}
