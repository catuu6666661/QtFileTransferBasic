#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QTcpServer>
#include <QTcpSocket>
#include <QFile>

class QLineEdit;
class QPushButton;
class QTextEdit;
class QLabel;
class QProgressBar;

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);
    ~Widget();

private slots:
    void startServer();
    void connectToHost();
    void chooseFile();
    void chooseSaveDir();
    void sendFile();

    void onNewConnection();
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onBytesWritten(qint64 bytes);
    void onSocketError(QAbstractSocket::SocketError error);

private:
    void buildUi();
    void setSocket(QTcpSocket *newSocket);
    void appendLog(const QString &text);
    void resetReceiveState();
    QString makeUniquePath(const QString &dir, const QString &fileName) const;
    void sendMoreData();

private:
    QLineEdit *ipEdit;
    QLineEdit *portEdit;
    QLineEdit *fileEdit;
    QLineEdit *saveDirEdit;
    QPushButton *startServerButton;
    QPushButton *connectButton;
    QPushButton *chooseFileButton;
    QPushButton *sendButton;
    QPushButton *chooseSaveDirButton;
    QLabel *statusLabel;
    QProgressBar *progressBar;
    QTextEdit *logEdit;

    QTcpServer *server;
    QTcpSocket *socket;

    QFile sendFileObj;
    qint64 sendTotalBytes;
    qint64 sendBytesQueued;
    bool sending;

    QByteArray recvBuffer;
    qint64 recvHeaderSize;
    qint64 recvFileSize;
    qint64 recvBytes;
    QString recvFileName;
    QFile recvFileObj;
};

#endif // WIDGET_H
