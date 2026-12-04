#include "chatclientwindow.h"
#include "ui_chatclientwindow.h"

#include <QAbstractSocket>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpSocket>
#include <QtEndian>

ChatClientWindow::ChatClientWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::ChatClientWindow)
{
    ui->setupUi(this);

    m_socket = new QTcpSocket(this);

    connect(ui->btnConnect, &QPushButton::clicked,
            this, &ChatClientWindow::onConnectClicked);
    connect(ui->btnSend, &QPushButton::clicked,
            this, &ChatClientWindow::onSendClicked);
    // 输入框里回车等同点发送
    connect(ui->editInput, &QLineEdit::returnPressed,
            this, &ChatClientWindow::onSendClicked);

    connect(m_socket, &QTcpSocket::connected,
            this, &ChatClientWindow::onConnected);
    connect(m_socket, &QTcpSocket::readyRead,
            this, &ChatClientWindow::onReadyRead);
    // 连接错误分两类：对端正常关闭（自己断开/服务器关闭/服务器进程退出）
    // 只安静复位界面；其余才真是故障，要给出明确原因
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, [this](QAbstractSocket::SocketError err) {
        if (err == QAbstractSocket::RemoteHostClosedError) {
            m_userClosing = false;
            setConnected(false);
            if (!m_serverClosed)
                appendChat(QStringLiteral("[系统] 与服务器的连接已断开。"));
            m_serverClosed = false;
            return;
        }
        ui->labelConn->setText(QStringLiteral("状态：连接失败"));
        appendChat(QStringLiteral("[系统] 连接失败：%1").arg(m_socket->errorString()));
        setConnected(false);
    });

    setConnected(false);
}

ChatClientWindow::~ChatClientWindow()
{
    delete ui;
}

void ChatClientWindow::onConnectClicked()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        // 主动断开：标记一下，RemoteHostClosed 提示就不用再弹了
        m_userClosing = true;
        m_socket->disconnectFromHost();
        return;
    }

    const QString host = ui->editHost->text().trimmed();
    const quint16 port = quint16(ui->spinPort->value());
    const QString name = ui->editName->text().trimmed();

    if (host.isEmpty()) {
        appendChat(QStringLiteral("[系统] 请先填写服务器地址。"));
        return;
    }
    if (name.isEmpty()) {
        appendChat(QStringLiteral("[系统] 请先填写昵称，再连接。"));
        ui->editName->setFocus();
        return;
    }

    // 重连前清掉上一轮的半包，避免脏数据
    m_buf.clear();
    m_socket->abort();
    m_socket->connectToHost(host, port);
    ui->labelConn->setText(QStringLiteral("状态：正在连接 %1:%2 …").arg(host).arg(port));
}

void ChatClientWindow::onConnected()
{
    setConnected(true);
    appendChat(QStringLiteral("[系统] 已连接到服务器。"));
    // 连上第一件事：把昵称报给服务器（join），完成加入才有用户列表
    QJsonObject join {
        { QStringLiteral("type"), QStringLiteral("join") },
        { QStringLiteral("user"), ui->editName->text().trimmed() }
    };
    sendJson(join);
}

void ChatClientWindow::onSendClicked()
{
    // 发送前校验：没连接、消息为空都不发
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    const QString text = ui->editInput->text().trimmed();
    if (text.isEmpty())
        return;

    QJsonObject msg {
        { QStringLiteral("type"), QStringLiteral("message") },
        { QStringLiteral("text"), text }
    };
    sendJson(msg);
    ui->editInput->clear();
}

void ChatClientWindow::onReadyRead()
{
    m_buf += m_socket->readAll();
    readFrame();
}

void ChatClientWindow::sendJson(const QJsonObject &obj)
{
    // 帧 = 4字节大端长度 + JSON 正文
    const QByteArray body = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    QByteArray frame;
    frame.resize(4);
    qToBigEndian<quint32>(quint32(body.size()), frame.data());
    frame.append(body);
    m_socket->write(frame);
}

void ChatClientWindow::readFrame()
{
    while (true) {
        if (m_buf.size() < 4)
            return;
        const quint32 size = qFromBigEndian<quint32>(m_buf.constData());
        if (m_buf.size() < int(4 + size))
            return;

        const QByteArray body = m_buf.mid(4, int(size));
        m_buf.remove(0, int(4 + size));

        processMessage(body);
    }
}

// 服务器发来的 JSON 有三种：群聊(message)、系统消息(system)、用户列表(userlist)
void ChatClientWindow::processMessage(const QByteArray &body)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(body, &parseError);
    if (!doc.isObject()) {
        appendChat(QStringLiteral("[系统] 收到无法解析的数据，已忽略。"));
        return;
    }

    const QJsonObject obj = doc.object();
    const QString type = obj.value(QStringLiteral("type")).toString();

    if (type == QLatin1String("message")) {
        const QString user = obj.value(QStringLiteral("user")).toString();
        const QString text = obj.value(QStringLiteral("text")).toString();
        appendChat(QStringLiteral("%1：%2").arg(user, text));
        return;
    }

    if (type == QLatin1String("system")) {
        const QString text = obj.value(QStringLiteral("text")).toString();
        appendChat(QStringLiteral("[系统] %1").arg(text));
        return;
    }

    if (type == QLatin1String("userlist")) {
        ui->listUsers->clear();
        const QJsonArray users = obj.value(QStringLiteral("users")).toArray();
        for (const QJsonValue &value : users)
            ui->listUsers->addItem(value.toString());
        return;
    }

    if (type == QLatin1String("error")) {
        // 服务器拒绝（比如昵称被占用）：显示原因，断开重置界面
        const QString text = obj.value(QStringLiteral("text")).toString();
        appendChat(QStringLiteral("[系统] %1").arg(text));
        m_socket->abort();
        setConnected(false);
        return;
    }

    if (type == QLatin1String("serverstop")) {
        // 服务器主动关闭：提示后安静复位，后面 RemoteHostClosed 不再报错
        appendChat(QStringLiteral("[系统] 服务器已关闭，连接断开。"));
        m_serverClosed = true;
        setConnected(false);
        return;
    }
}

void ChatClientWindow::appendChat(const QString &line)
{
    ui->textChat->append(line);
}

void ChatClientWindow::setConnected(bool connected)
{
    // 已连接时锁定连接参数，只留输入和发送；未连接时反之
    ui->editHost->setEnabled(!connected);
    ui->spinPort->setEnabled(!connected);
    ui->editName->setEnabled(!connected);
    ui->btnSend->setEnabled(connected);
    ui->editInput->setEnabled(connected);
    ui->btnConnect->setText(connected ? QStringLiteral("断开") : QStringLiteral("连接"));
    if (connected)
        ui->labelConn->setText(QStringLiteral("状态：已连接"));
    else
        ui->listUsers->clear();
}
