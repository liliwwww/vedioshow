#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    int acc = 10, bcc = 20;
    qDebug("a = %d, b = %d", acc, bcc);  // 输出：a = 10, b = 20

    return a.exec();
}
