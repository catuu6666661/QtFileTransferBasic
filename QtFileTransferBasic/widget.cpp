#include "widget.h"

#include <QAbstractSocket>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QStandardPaths>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QtGlobal>

static const quint32 MAGIC_NUMBER = 0x46543130; // "FT10"
static const quint16 PROTOCOL_VERSION = 1;
static const qint64 CHUNK_SIZE = 64 * 1024;
static const qint64 MAX_PENDING_BYTES = 512 * 1024;

Widget::Widget(QWidget *parent)
    : QWidget(parent),
      ipEdit(nullptr),
      portEdit(nullptr),
      fileEdit(nullptr),
      saveDirEdit(nullptr),
      startServerButton(nullptr),
      connectButton(nullptr),
      chooseFileButton(nullptr),
      sendButton(nullptr),
      chooseSaveDirButton(nullptr),
      statusLabel(nullptr),
      progressBar(nullptr),
      logEdit(nullptr),
      server(new QTcpServer(this)),
      socket(nullptr),
      sendTotalBytes(0),
      sendBytesQueued(0),
      sending(false),
      recvHeaderSize(-1),
      recvFileSize(-1),
      recvBytes(0)
{
    buildUi();

    connect(server, &QTcpServer::newConnection, this, &Widget::onNewConnection);
    resetReceiveState();
}

Widget::~Widget()
{
    if (sendFileObj.isOpen()) sendFileObj.close();
    if (recvFileObj.isOpen()) recvFileObj.close();
}

void Widget::buildUi()
{
    ipEdit = new QLineEdit(QStringLiteral("127.0.0.1"), this);
    portEdit = new QLineEdit(QStringLiteral("9000"), this);
    fileEdit = new QLineEdit(this);
    fileEdit->setReadOnly(true);

    QString defaultSaveDir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (defaultSaveDir.isEmpty()) defaultSaveDir = QDir::homePath();
    saveDirEdit = new QLineEdit(defaultSaveDir, this);
    saveDirEdit->setReadOnly(true);

    startServerButton = new QPushButton(QStringLiteral("开启接收"), this);
    connectButton = new QPushButton(QStringLiteral("连接对方"), this);
    chooseFileButton = new QPushButton(QStringLiteral("选择文件"), this);
    sendButton = new QPushButton(QStringLiteral("发送文件"), this);
    chooseSaveDirButton = new QPushButton(QStringLiteral("选择保存目录"), this);

    statusLabel = new QLabel(QStringLiteral("状态：未连接"), this);
    progressBar = new QProgressBar(this);
    progressBar->setRange(0, 100);
    progressBar->setValue(0);

    logEdit = new QTextEdit(this);
    logEdit->setReadOnly(true);

    QGridLayout *grid = new QGridLayout;
    grid->addWidget(new QLabel(QStringLiteral("对方IP："), this), 0, 0);
    grid->addWidget(ipEdit, 0, 1);
    grid->addWidget(new QLabel(QStringLiteral("端口："), this), 0, 2);
    grid->addWidget(portEdit, 0, 3);
    grid->addWidget(startServerButton, 0, 4);
    grid->addWidget(connectButton, 0, 5);

    grid->addWidget(new QLabel(QStringLiteral("发送文件："), this), 1, 0);
    grid->addWidget(fileEdit, 1, 1, 1, 4);
    grid->addWidget(chooseFileButton, 1, 5);

    grid->addWidget(new QLabel(QStringLiteral("保存目录："), this), 2, 0);
    grid->addWidget(saveDirEdit, 2, 1, 1, 4);
    grid->addWidget(chooseSaveDirButton, 2, 5);

    QHBoxLayout *sendLayout = new QHBoxLayout;
    sendLayout->addWidget(sendButton);
    sendLayout->addWidget(statusLabel, 1);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(grid);
    mainLayout->addLayout(sendLayout);
    mainLayout->addWidget(progressBar);
    mainLayout->addWidget(new QLabel(QStringLiteral("运行日志："), this));
    mainLayout->addWidget(logEdit, 1);
    setLayout(mainLayout);

    connect(startServerButton, &QPushButton::clicked, this, &Widget::startServer);
    connect(connectButton, &QPushButton::clicked, this, &Widget::connectToHost);
    connect(chooseFileButton, &QPushButton::clicked, this, &Widget::chooseFile);
    connect(chooseSaveDirButton, &QPushButton::clicked, this, &Widget::chooseSaveDir);
    connect(sendButton, &QPushButton::clicked, this, &Widget::sendFile);
}

void Widget::appendLog(const QString &text)
{
    const QString time = QDateTime::currentDateTime().toString("HH:mm:ss");
    logEdit->append(QStringLiteral("[%1] %2").arg(time, text));
}

void Widget::startServer()
{
    const quint16 port = portEdit->text().toUShort();
    if (port == 0) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("端口号不正确。"));
        return;
    }

    if (server->isListening()) {
        server->close();
    }

    if (!server->listen(QHostAddress::Any, port)) {
        QMessageBox::warning(this, QStringLiteral("启动失败"), server->errorString());
        return;
    }

    statusLabel->setText(QStringLiteral("状态：正在监听端口 %1").arg(port));
    appendLog(QStringLiteral("已开启接收，监听端口：%1").arg(port));
}

void Widget::connectToHost()
{
    const QString ip = ipEdit->text().trimmed();
    const quint16 port = portEdit->text().toUShort();
    if (ip.isEmpty() || port == 0) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请填写正确的IP和端口。"));
        return;
    }

    QTcpSocket *newSocket = new QTcpSocket(this);
    setSocket(newSocket);
    socket->connectToHost(ip, port);
    statusLabel->setText(QStringLiteral("状态：正在连接 %1:%2").arg(ip).arg(port));
    appendLog(QStringLiteral("正在连接：%1:%2").arg(ip).arg(port));
}

void Widget::setSocket(QTcpSocket *newSocket)
{
    if (socket) {
        socket->disconnect(this);
        socket->close();
        socket->deleteLater();
    }

    socket = newSocket;
    connect(socket, &QTcpSocket::connected, this, &Widget::onConnected);
    connect(socket, &QTcpSocket::disconnected, this, &Widget::onDisconnected);
    connect(socket, &QTcpSocket::readyRead, this, &Widget::onReadyRead);
    connect(socket, &QTcpSocket::bytesWritten, this, &Widget::onBytesWritten);

#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(socket, &QTcpSocket::errorOccurred, this, &Widget::onSocketError);
#else
    connect(socket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, &Widget::onSocketError);
#endif

    resetReceiveState();
}

void Widget::onNewConnection()
{
    QTcpSocket *client = server->nextPendingConnection();
    setSocket(client);
    const QString peer = socket->peerAddress().toString() + ":" + QString::number(socket->peerPort());
    statusLabel->setText(QStringLiteral("状态：已连接 %1").arg(peer));
    appendLog(QStringLiteral("收到连接：%1").arg(peer));
}

void Widget::onConnected()
{
    const QString peer = socket->peerAddress().toString() + ":" + QString::number(socket->peerPort());
    statusLabel->setText(QStringLiteral("状态：已连接 %1").arg(peer));
    appendLog(QStringLiteral("连接成功：%1").arg(peer));
}

void Widget::onDisconnected()
{
    statusLabel->setText(QStringLiteral("状态：连接已断开"));
    appendLog(QStringLiteral("连接已断开。"));
    sending = false;
    if (sendFileObj.isOpen()) sendFileObj.close();
}

void Widget::onSocketError(QAbstractSocket::SocketError)
{
    if (socket) {
        appendLog(QStringLiteral("网络错误：%1").arg(socket->errorString()));
    }
}

void Widget::chooseFile()
{
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择要发送的文件"));
    if (!path.isEmpty()) {
        fileEdit->setText(path);
        appendLog(QStringLiteral("已选择文件：%1").arg(path));
    }
}

void Widget::chooseSaveDir()
{
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("选择接收文件保存目录"), saveDirEdit->text());
    if (!dir.isEmpty()) {
        saveDirEdit->setText(dir);
        appendLog(QStringLiteral("接收目录设置为：%1").arg(dir));
    }
}

void Widget::sendFile()
{
    if (!socket || socket->state() != QAbstractSocket::ConnectedState) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请先连接对方，或让对方连接本机。"));
        return;
    }

    const QString path = fileEdit->text();
    if (path.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请先选择要发送的文件。"));
        return;
    }

    if (sendFileObj.isOpen()) sendFileObj.close();
    sendFileObj.setFileName(path);
    if (!sendFileObj.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, QStringLiteral("文件错误"), QStringLiteral("无法打开文件：%1").arg(path));
        return;
    }

    QFileInfo info(path);
    sendTotalBytes = sendFileObj.size();
    sendBytesQueued = 0;
    sending = true;
    progressBar->setValue(0);

    QByteArray header;
    QDataStream headerStream(&header, QIODevice::WriteOnly);
    headerStream.setVersion(QDataStream::Qt_5_9);
    headerStream << MAGIC_NUMBER << PROTOCOL_VERSION << quint64(sendTotalBytes) << info.fileName();

    QByteArray firstBlock;
    QDataStream firstStream(&firstBlock, QIODevice::WriteOnly);
    firstStream.setVersion(QDataStream::Qt_5_9);
    firstStream << quint32(header.size());
    firstBlock.append(header);

    socket->write(firstBlock);
    appendLog(QStringLiteral("开始发送文件：%1，大小：%2 字节").arg(info.fileName()).arg(sendTotalBytes));
    sendMoreData();
}

void Widget::sendMoreData()
{
    if (!sending || !socket || socket->state() != QAbstractSocket::ConnectedState) return;

    while (socket->bytesToWrite() < MAX_PENDING_BYTES && !sendFileObj.atEnd()) {
        QByteArray data = sendFileObj.read(CHUNK_SIZE);
        const qint64 written = socket->write(data);
        if (written < 0) {
            appendLog(QStringLiteral("发送失败：%1").arg(socket->errorString()));
            sending = false;
            sendFileObj.close();
            return;
        }
        if (written < data.size()) {
            sendFileObj.seek(sendFileObj.pos() - (data.size() - written));
        }
        sendBytesQueued += written;
        if (sendTotalBytes > 0) {
            progressBar->setValue(int(sendBytesQueued * 100 / sendTotalBytes));
        }
    }

    if (sendFileObj.atEnd()) {
        sendFileObj.close();
        sending = false;
        progressBar->setValue(100);
        appendLog(QStringLiteral("文件已发送：%1").arg(fileEdit->text()));
    }
}

void Widget::onBytesWritten(qint64)
{
    sendMoreData();
}

void Widget::resetReceiveState()
{
    recvBuffer.clear();
    recvHeaderSize = -1;
    recvFileSize = -1;
    recvBytes = 0;
    recvFileName.clear();
    if (recvFileObj.isOpen()) recvFileObj.close();
}

QString Widget::makeUniquePath(const QString &dir, const QString &fileName) const
{
    QDir d(dir);
    QString path = d.filePath(fileName);
    if (!QFile::exists(path)) return path;

    QFileInfo info(fileName);
    const QString base = info.completeBaseName();
    const QString suffix = info.suffix();
    const QString time = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString newName = base + "_" + time;
    if (!suffix.isEmpty()) newName += "." + suffix;
    return d.filePath(newName);
}

void Widget::onReadyRead()
{
    if (!socket) return;
    recvBuffer.append(socket->readAll());

    while (true) {
        if (recvHeaderSize < 0) {
            if (recvBuffer.size() < int(sizeof(quint32))) return;
            QByteArray sizeBlock = recvBuffer.left(sizeof(quint32));
            recvBuffer.remove(0, sizeof(quint32));

            QDataStream sizeStream(sizeBlock);
            sizeStream.setVersion(QDataStream::Qt_5_9);
            quint32 headerSizeValue = 0;
            sizeStream >> headerSizeValue;
            recvHeaderSize = headerSizeValue;
        }

        if (recvFileSize < 0) {
            if (recvBuffer.size() < recvHeaderSize) return;
            QByteArray header = recvBuffer.left(recvHeaderSize);
            recvBuffer.remove(0, recvHeaderSize);

            QDataStream headerStream(header);
            headerStream.setVersion(QDataStream::Qt_5_9);
            quint32 magic = 0;
            quint16 version = 0;
            quint64 fileSizeValue = 0;
            QString fileName;
            headerStream >> magic >> version >> fileSizeValue >> fileName;

            if (magic != MAGIC_NUMBER || version != PROTOCOL_VERSION || fileName.isEmpty()) {
                appendLog(QStringLiteral("接收失败：协议头不正确。"));
                resetReceiveState();
                return;
            }

            recvFileName = fileName;
            recvFileSize = qint64(fileSizeValue);
            recvBytes = 0;

            const QString outPath = makeUniquePath(saveDirEdit->text(), recvFileName);
            recvFileObj.setFileName(outPath);
            if (!recvFileObj.open(QIODevice::WriteOnly)) {
                appendLog(QStringLiteral("无法保存文件：%1").arg(outPath));
                resetReceiveState();
                return;
            }

            progressBar->setValue(0);
            appendLog(QStringLiteral("开始接收文件：%1，大小：%2 字节").arg(recvFileName).arg(recvFileSize));
        }

        if (recvFileSize >= 0) {
            const qint64 need = recvFileSize - recvBytes;
            const qint64 n = qMin<qint64>(recvBuffer.size(), need);
            if (n > 0) {
                recvFileObj.write(recvBuffer.constData(), n);
                recvBuffer.remove(0, int(n));
                recvBytes += n;
                if (recvFileSize > 0) {
                    progressBar->setValue(int(recvBytes * 100 / recvFileSize));
                }
            }

            if (recvBytes >= recvFileSize) {
                recvFileObj.close();
                progressBar->setValue(100);
                appendLog(QStringLiteral("接收完成，保存为：%1").arg(recvFileObj.fileName()));

                QByteArray left = recvBuffer;
                resetReceiveState();
                recvBuffer = left;
                if (recvBuffer.isEmpty()) return;
            } else {
                return;
            }
        }
    }
}
