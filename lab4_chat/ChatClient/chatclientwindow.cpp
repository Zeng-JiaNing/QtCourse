#include "chatclientwindow.h"
#include "ui_chatclientwindow.h"

#include <QAbstractSocket>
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
    // 连不上给明确提示（IP/端口错、服务器没开等）
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, [this](QAbstractSocket::SocketError) {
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
        // 主动断开
        m_socket->disconnectFromHost();
        return;
    }

    const QString host = ui->editHost->text().trimmed();
    const quint16 port = quint16(ui->spinPort->value());

    if (host.isEmpty()) {
        appendChat(QStringLiteral("[系统] 请先填写服务器地址。"));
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
}

void ChatClientWindow::onSendClicked()
{
    // 发送前校验：没连接、消息为空都不发
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    const QString text = ui->editInput->text().trimmed();
    if (text.isEmpty())
        return;

    // 帧 = 4字节大端长度 + 正文
    const QByteArray body = text.toUtf8();
    QByteArray frame;
    frame.resize(4);
    qToBigEndian<quint32>(quint32(body.size()), frame.data());
    frame.append(body);
    m_socket->write(frame);

    ui->editInput->clear();
}

void ChatClientWindow::onReadyRead()
{
    m_buf += m_socket->readAll();
    readFrame();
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

        // 本阶段先按纯文本显示；JSON 协议在后面替换这里
        appendChat(QString::fromUtf8(body));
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
