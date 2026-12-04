#include "chatserverwindow.h"
#include "ui_chatserverwindow.h"

#include <QDateTime>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QtEndian>

ChatServerWindow::ChatServerWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::ChatServerWindow)
{
    ui->setupUi(this);

    m_server = new QTcpServer(this);

    connect(ui->btnStartStop, &QPushButton::clicked,
            this, &ChatServerWindow::onStartStopClicked);
    connect(m_server, &QTcpServer::newConnection,
            this, &ChatServerWindow::onNewConnection);

    addLog(QStringLiteral("服务器程序就绪，等待启动。"));
    updateOnlineCount();
}

ChatServerWindow::~ChatServerWindow()
{
    // 退出前把所有客户端连接关掉：abort 会立刻触发 disconnected，
    // 统一走下面的清理逻辑，不在这里手动 delete，避免悬空指针
    const QList<ClientSession *> sessions = m_sessions;
    for (ClientSession *session : sessions)
        session->socket->abort();
    delete ui;
}

void ChatServerWindow::onStartStopClicked()
{
    if (m_server->isListening())
        stopServer();
    else
        startServer(quint16(ui->spinPort->value()));
}

bool ChatServerWindow::startServer(quint16 port)
{
    // 监听失败给明确原因（比如端口被占用）
    if (!m_server->listen(QHostAddress::Any, port)) {
        addLog(QStringLiteral("启动失败：%1")
               .arg(m_server->errorString()));
        return false;
    }
    addLog(QStringLiteral("服务器启动，监听端口 %1。").arg(port));

    ui->btnStartStop->setText(QStringLiteral("停止服务器"));
    ui->labelStatus->setText(
        QStringLiteral("状态：监听中（端口 %1）").arg(port));
    ui->spinPort->setEnabled(false);
    return true;
}

void ChatServerWindow::stopServer()
{
    // 先告诉大家服务器要关了，再断开所有人
    const QJsonObject bye {
        { QStringLiteral("type"), QStringLiteral("serverstop") }
    };
    broadcast(QJsonDocument(bye).toJson(QJsonDocument::Compact));

    m_server->close();
    // abort 触发 disconnected，清理（含离开广播）都由统一的槽完成
    const QList<ClientSession *> sessions = m_sessions;
    for (ClientSession *session : sessions)
        session->socket->abort();
    updateOnlineCount();

    ui->btnStartStop->setText(QStringLiteral("启动服务器"));
    ui->labelStatus->setText(QStringLiteral("状态：未启动"));
    ui->spinPort->setEnabled(true);
    addLog(QStringLiteral("服务器已停止。"));
}

void ChatServerWindow::onNewConnection()
{
    // 可能一次通知里有多个连接，循环取干净
    while (m_server->hasPendingConnections()) {
        QTcpSocket *socket = m_server->nextPendingConnection();
        ClientSession *session = new ClientSession;
        session->socket = socket;
        m_sessions.append(session);

        connect(socket, &QTcpSocket::readyRead, this, [this, session] {
            readFrame(session);
        });
        // 客户端断开（主动退出、异常掉线、服务器停止）都统一走这里清理，
        // 任何一种情况都不会让服务器崩溃，也不会留下死连接
        connect(socket, &QTcpSocket::disconnected, socket, [this, session] {
            m_sessions.removeOne(session);
            if (!session->name.isEmpty()) {
                addLog(QStringLiteral("「%1」离开了聊天室。").arg(session->name));
                const QJsonObject sys {
                    { QStringLiteral("type"), QStringLiteral("system") },
                    { QStringLiteral("text"),
                      QStringLiteral("「%1」离开了聊天室").arg(session->name) }
                };
                broadcast(QJsonDocument(sys).toJson(QJsonDocument::Compact));
                broadcastUserlist();
            } else {
                addLog(QStringLiteral("一个未加入的客户端断开连接。"));
            }
            updateOnlineCount();
            session->socket->deleteLater();
            delete session;
        });

        updateOnlineCount();
        addLog(QStringLiteral("新客户端接入（%1:%2），当前 %3 个。")
               .arg(socket->peerAddress().toString())
               .arg(socket->peerPort())
               .arg(m_sessions.size()));
    }
}

QByteArray ChatServerWindow::packFrame(const QByteArray &body)
{
    // 帧结构：4字节大端长度 + 正文
    QByteArray frame;
    frame.resize(4);
    qToBigEndian<quint32>(quint32(body.size()), frame.data());
    frame.append(body);
    return frame;
}

void ChatServerWindow::broadcast(const QByteArray &body)
{
    const QByteArray frame = packFrame(body);
    for (ClientSession *session : m_sessions)
        session->socket->write(frame);
}

void ChatServerWindow::readFrame(ClientSession *session)
{
    // TCP 是流式协议，一次到达的字节数不确定：先把能拿到的全收进缓冲，
    // 再循环拆帧；凑不齐整帧（半包）就留着等下一次 readyRead
    session->buf += session->socket->readAll();

    while (true) {
        if (session->buf.size() < 4)
            return;
        const quint32 size = qFromBigEndian<quint32>(session->buf.constData());
        if (session->buf.size() < int(4 + size))
            return;

        const QByteArray body = session->buf.mid(4, int(size));
        session->buf.remove(0, int(4 + size));

        processMessage(session, body);
    }
}

// 客户端发来的 JSON 只有两种：加入(join) 和 群聊(message)
// {"type":"join","user":"昵称"}
// {"type":"message","text":"内容"}
void ChatServerWindow::processMessage(ClientSession *session, const QByteArray &body)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(body, &parseError);
    if (!doc.isObject()) {
        addLog(QStringLiteral("收到无法解析的数据（JSON 错误：%1），已忽略。")
               .arg(parseError.errorString()));
        return;
    }

    const QJsonObject obj = doc.object();
    const QString type = obj.value(QStringLiteral("type")).toString();

    if (type == QLatin1String("join")) {
        // 已经加入过就不再处理，避免重复广播
        if (!session->name.isEmpty())
            return;
        const QString name = obj.value(QStringLiteral("user")).toString().trimmed();
        if (name.isEmpty()) {
            addLog(QStringLiteral("一个客户端的昵称为空，已忽略。"));
            return;
        }
        // 昵称占用检查：重名会让用户列表和消息归属混乱，直接拒绝
        for (ClientSession *other : m_sessions) {
            if (other != session && other->name == name) {
                addLog(QStringLiteral("昵称“%1”已被占用，拒绝接入。").arg(name));
                const QJsonObject err {
                    { QStringLiteral("type"), QStringLiteral("error") },
                    { QStringLiteral("text"),
                      QStringLiteral("昵称「%1」已被占用，请换一个昵称再连接。").arg(name) }
                };
                session->socket->write(
                    packFrame(QJsonDocument(err).toJson(QJsonDocument::Compact)));
                // 给对方一点时间收到提示，再由超时/关闭统一清理
                session->socket->flush();
                session->socket->disconnectFromHost();
                return;
            }
        }
        session->name = name;
        addLog(QStringLiteral("「%1」加入聊天室。").arg(name));
        broadcastUserlist();
        const QJsonObject sys {
            { QStringLiteral("type"), QStringLiteral("system") },
            { QStringLiteral("text"), QStringLiteral("「%1」进入了聊天室").arg(name) }
        };
        broadcast(QJsonDocument(sys).toJson(QJsonDocument::Compact));
        return;
    }

    if (type == QLatin1String("message")) {
        // 还没完成加入就发言的，直接忽略，防止匿名消息
        if (session->name.isEmpty())
            return;
        const QString text = obj.value(QStringLiteral("text")).toString();
        if (text.isEmpty())
            return;
        const QString user = session->name;
        addLog(QStringLiteral("「%1」：%2").arg(user, text));
        // 广播时把发言者带上，客户端才知道这行是谁说的；
        // 内容用 QJsonObject 组装，用户输入引号也不会弄坏 JSON
        const QJsonObject reply {
            { QStringLiteral("type"), QStringLiteral("message") },
            { QStringLiteral("user"), user },
            { QStringLiteral("text"), text }
        };
        broadcast(QJsonDocument(reply).toJson(QJsonDocument::Compact));
        return;
    }

    addLog(QStringLiteral("收到未知的消息类型“%1”，已忽略。").arg(type));
}

// 把当前的昵称列表拼成 userlist JSON 发给所有客户端，
// 进人、退人都靠这一句同步，保证各家列表一致
void ChatServerWindow::broadcastUserlist()
{
    QStringList names;
    for (ClientSession *session : m_sessions) {
        // 还没发 join 的连接没有昵称，不进列表
        if (!session->name.isEmpty())
            names << session->name;
    }

    const QJsonObject obj {
        { QStringLiteral("type"), QStringLiteral("userlist") },
        { QStringLiteral("users"), QJsonArray::fromStringList(names) }
    };
    broadcast(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

void ChatServerWindow::addLog(const QString &text)
{
    const QString time = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    ui->listLog->addItem(QStringLiteral("[%1] %2").arg(time, text));
    ui->listLog->scrollToBottom();
}

void ChatServerWindow::updateOnlineCount()
{
    ui->labelOnline->setText(
        QStringLiteral("在线人数：%1").arg(m_sessions.size()));
}
