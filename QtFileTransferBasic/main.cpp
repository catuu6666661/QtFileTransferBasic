#include <QApplication>
#include "widget.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    Widget w;
    w.setWindowTitle(QStringLiteral("Qt网络文件传输工具-基础版"));
    w.resize(720, 520);
    w.show();
    return app.exec();
}
