#include "mainwindow.h"
#include <QApplication>
#include <QByteArray>

int main(int argc, char *argv[])
{
    qputenv("QT_MAC_WANTS_LAYER", "1");

    QApplication a(argc, argv);

    MainWindow w;
    w.resize(900, 600);
    w.show();

    return a.exec();
}
